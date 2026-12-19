/*
 * haotian_ko_patcher — Multi-kernel ABI auto-adapter for Xiaomi 15 Pro (haotian)
 * Author: GitHub:MoChara
 *
 * Adapts haotian_disp_oc.ko in-place to the running kernel by extracting:
 *   1. vermagic release (uname -r) + flags from system_dlkm / msm_drm.ko
 *   2. __versions MODVERSIONS CRCs from system_dlkm / vendor_dlkm .ko files
 *   3. struct module (__this_module) size, name offset, init/exit rela offsets
 *   4. KCFI type-ID preambles for init_module / cleanup_module from msm_drm.ko
 *   5. Verifying required msm_drm.ko display symbols exist before allowing load
 */

#include <dirent.h>
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <unistd.h>

#define MAX_MOD_SYMS 32
#define HAOTIAN_CFG_MAGIC 0x484F4331U /* "HOC1" */

struct haotian_oc_cfg {
    uint32_t magic;
    uint32_t version;
    uint32_t porch_scale;
    uint32_t transfer_time_scale;
    uint32_t recalc_min_dsi_clk;
    uint32_t phy_timing_scale;
};

struct ver_entry {
    char name[56];
    uint64_t crc;
    int found;
    char source[160];
};

struct ref_info {
    int has_flags;
    char vermagic_flags[128];
    int has_layout;
    uint64_t mod_size;
    uint64_t name_off;
    uint64_t init_off;
    uint64_t exit_off;
    int has_init_kcfi;
    uint32_t init_kcfi;
    int has_exit_kcfi;
    uint32_t exit_kcfi;
    int has_phy_en_kcfi;
    uint32_t phy_en_kcfi;
    int has_phy_cm_kcfi;
    uint32_t phy_cm_kcfi;
    int has_resync_kcfi;
    uint32_t resync_kcfi;
    int has_phy_cfg_kcfi;
    uint32_t phy_cfg_kcfi;
};

static uint8_t *read_file_all(const char *path, size_t *out_sz) {
    *out_sz = 0;
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return NULL;
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < (off_t)sizeof(Elf64_Ehdr) || st.st_size > 64 * 1024 * 1024) {
        close(fd);
        return NULL;
    }
    size_t sz = (size_t)st.st_size;
    uint8_t *buf = malloc(sz);
    if (!buf) {
        close(fd);
        return NULL;
    }
    size_t got = 0;
    while (got < sz) {
        ssize_t n = read(fd, buf + got, sz - got);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) continue;
            free(buf);
            close(fd);
            return NULL;
        }
        got += (size_t)n;
    }
    close(fd);
    *out_sz = sz;
    return buf;
}

static int valid_elf64_ko(const uint8_t *buf, size_t sz) {
    if (sz < sizeof(Elf64_Ehdr)) return 0;
    const Elf64_Ehdr *eh = (const Elf64_Ehdr *)buf;
    if (memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return 0;
    if (eh->e_ident[EI_CLASS] != ELFCLASS64 || eh->e_ident[EI_DATA] != ELFDATA2LSB) return 0;
    if (eh->e_machine != EM_AARCH64) return 0;
    if (eh->e_shoff == 0 || eh->e_shnum == 0 || eh->e_shentsize < sizeof(Elf64_Shdr)) return 0;
    if (eh->e_shoff + (uint64_t)eh->e_shnum * eh->e_shentsize > sz) return 0;
    if (eh->e_shstrndx >= eh->e_shnum) return 0;
    return 1;
}

static const Elf64_Shdr *get_shdr(const uint8_t *buf, uint16_t idx) {
    const Elf64_Ehdr *eh = (const Elf64_Ehdr *)buf;
    return (const Elf64_Shdr *)(buf + eh->e_shoff + (uint64_t)idx * eh->e_shentsize);
}

static Elf64_Shdr *get_shdr_mut(uint8_t *buf, uint16_t idx) {
    const Elf64_Ehdr *eh = (const Elf64_Ehdr *)buf;
    return (Elf64_Shdr *)(buf + eh->e_shoff + (uint64_t)idx * eh->e_shentsize);
}

static const Elf64_Shdr *find_section(const uint8_t *buf, size_t sz, const char *want_name, uint16_t *out_idx) {
    const Elf64_Ehdr *eh = (const Elf64_Ehdr *)buf;
    const Elf64_Shdr *shstr = get_shdr(buf, eh->e_shstrndx);
    if (shstr->sh_offset + shstr->sh_size > sz) return NULL;
    const char *strtab = (const char *)(buf + shstr->sh_offset);

    for (uint16_t i = 0; i < eh->e_shnum; i++) {
        const Elf64_Shdr *sh = get_shdr(buf, i);
        if (sh->sh_name >= shstr->sh_size) continue;
        size_t max_len = (size_t)(shstr->sh_size - sh->sh_name);
        const char *name = strtab + sh->sh_name;
        if (strnlen(name, max_len) < max_len && strcmp(name, want_name) == 0) {
            if (sh->sh_type != SHT_NOBITS && sh->sh_offset + sh->sh_size > sz) return NULL;
            if (out_idx) *out_idx = i;
            return sh;
        }
    }
    return NULL;
}

static int extract_vermagic_flags(const uint8_t *buf, size_t sz, char *out_flags, size_t out_sz) {
    const Elf64_Shdr *sh = find_section(buf, sz, ".modinfo", NULL);
    if (!sh || sh->sh_size == 0) return 0;
    const char *p = (const char *)(buf + sh->sh_offset);
    const char *end = p + sh->sh_size;
    while (p < end) {
        while (p < end && *p == '\0') p++;
        if (p >= end) break;
        size_t len = strnlen(p, (size_t)(end - p));
        if (len > 9 && strncmp(p, "vermagic=", 9) == 0) {
            const char *sp = memchr(p + 9, ' ', len - 9);
            if (sp && sp + 1 < p + len) {
                size_t flen = (size_t)((p + len) - (sp + 1));
                if (flen < out_sz) {
                    memcpy(out_flags, sp + 1, flen);
                    out_flags[flen] = '\0';
                    return 1;
                }
            }
        }
        p += len + 1;
    }
    return 0;
}

static void harvest_versions_from_ko(const char *path, struct ver_entry *ents, int n_ents, int *n_found,
                                     struct ref_info *ref, int prefer_flags) {
    size_t sz = 0;
    uint8_t *buf = read_file_all(path, &sz);
    if (!buf) return;
    if (!valid_elf64_ko(buf, sz)) {
        free(buf);
        return;
    }

    if (prefer_flags && !ref->has_flags) {
        if (extract_vermagic_flags(buf, sz, ref->vermagic_flags, sizeof(ref->vermagic_flags))) {
            ref->has_flags = 1;
        }
    }

    const Elf64_Shdr *sh = find_section(buf, sz, "__versions", NULL);
    if (sh && sh->sh_size >= 64) {
        const uint8_t *p = buf + sh->sh_offset;
        size_t count = (size_t)(sh->sh_size / 64);
        for (size_t i = 0; i < count; i++) {
            uint64_t crc = 0;
            memcpy(&crc, p + i * 64, 8);
            const char *sname = (const char *)(p + i * 64 + 8);
            for (int j = 0; j < n_ents; j++) {
                if (ents[j].found) continue;
                if (strncmp(sname, ents[j].name, 55) == 0) {
                    ents[j].crc = crc;
                    ents[j].found = 1;
                    snprintf(ents[j].source, sizeof(ents[j].source), "%s", path);
                    (*n_found)++;
                }
            }
        }
    }

    free(buf);
}

static void scan_ko_dir(const char *dir_path, int depth, struct ver_entry *ents, int n_ents,
                        int *n_found, struct ref_info *ref, int prefer_flags) {
    if (depth > 5 || *n_found >= n_ents) return;
    DIR *d = opendir(dir_path);
    if (!d) return;

    struct dirent *de;
    char child[512];
    while ((de = readdir(d)) != NULL && *n_found < n_ents) {
        if (de->d_name[0] == '.' &&
            (de->d_name[1] == '\0' || (de->d_name[1] == '.' && de->d_name[2] == '\0')))
            continue;
        int n = snprintf(child, sizeof(child), "%s/%s", dir_path, de->d_name);
        if (n <= 0 || (size_t)n >= sizeof(child)) continue;

        struct stat st;
        if (lstat(child, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            scan_ko_dir(child, depth + 1, ents, n_ents, n_found, ref, prefer_flags);
        } else if (S_ISREG(st.st_mode)) {
            size_t len = strlen(de->d_name);
            if (len > 3 && strcmp(de->d_name + len - 3, ".ko") == 0) {
                harvest_versions_from_ko(child, ents, n_ents, n_found, ref, prefer_flags);
            }
        }
    }
    closedir(d);
}

static int inspect_msm_drm(const char *path, struct ref_info *ref) {
    size_t sz = 0;
    uint8_t *buf = read_file_all(path, &sz);
    if (!buf) {
        fprintf(stderr, "[patcher] ERROR: cannot open %s\n", path);
        return -1;
    }
    if (!valid_elf64_ko(buf, sz)) {
        fprintf(stderr, "[patcher] ERROR: invalid ELF64 aarch64 module %s\n", path);
        free(buf);
        return -1;
    }

    if (!ref->has_flags) {
        if (extract_vermagic_flags(buf, sz, ref->vermagic_flags, sizeof(ref->vermagic_flags))) {
            ref->has_flags = 1;
        }
    }

    const Elf64_Shdr *sh_sym = find_section(buf, sz, ".symtab", NULL);
    const Elf64_Shdr *sh_tm = find_section(buf, sz, ".gnu.linkonce.this_module", NULL);
    const Elf64_Shdr *sh_rtm = find_section(buf, sz, ".rela.gnu.linkonce.this_module", NULL);
    if (!sh_sym || !sh_tm || !sh_rtm || sh_sym->sh_entsize < sizeof(Elf64_Sym)) {
        fprintf(stderr, "[patcher] ERROR: msm_drm.ko missing required ELF sections\n");
        free(buf);
        return -1;
    }

    const Elf64_Ehdr *eh = (const Elf64_Ehdr *)buf;
    if (sh_sym->sh_link >= eh->e_shnum) {
        free(buf);
        return -1;
    }
    const Elf64_Shdr *sh_str = get_shdr(buf, (uint16_t)sh_sym->sh_link);
    if (sh_str->sh_offset + sh_str->sh_size > sz) {
        free(buf);
        return -1;
    }
    const char *strtab = (const char *)(buf + sh_str->sh_offset);
    size_t nsyms = (size_t)(sh_sym->sh_size / sh_sym->sh_entsize);

    /* Verify key Xiaomi/QCOM display symbols exist in msm_drm.ko */
    static const char *req_syms[] = {
        "mi_get_disp_feature",
        "dsi_display_get_modes",
        "sde_connector_fill_modes",
        "sde_connector_get_mode_info",
        "msm_property_set_blob",
    };
    int req_found[5] = {0, 0, 0, 0, 0};
    for (size_t i = 0; i < nsyms; i++) {
        const Elf64_Sym *s = (const Elf64_Sym *)(buf + sh_sym->sh_offset + i * sh_sym->sh_entsize);
        if (s->st_name >= sh_str->sh_size) continue;
        const char *name = strtab + s->st_name;
        for (int k = 0; k < 5; k++) {
            if (!req_found[k] && strcmp(name, req_syms[k]) == 0) req_found[k] = 1;
        }
        if (!ref->has_phy_en_kcfi) {
            if (strcmp(name, "__kcfi_typeid_dsi_phy_hw_v7_2_enable") == 0 ||
                strcmp(name, "__kcfi_typeid_dsi_phy_hw_v5_0_enable") == 0 ||
                strcmp(name, "__kcfi_typeid_dsi_phy_hw_v4_0_enable") == 0) {
                uint32_t kcfi = (uint32_t)(s->st_value & 0xffffffffULL);
                if (kcfi != 0) {
                    ref->phy_en_kcfi = kcfi;
                    ref->has_phy_en_kcfi = 1;
                }
            } else if ((strcmp(name, "dsi_phy_hw_v7_2_enable") == 0 ||
                        strcmp(name, "dsi_phy_hw_v5_0_enable") == 0 ||
                        strcmp(name, "dsi_phy_hw_v4_0_enable") == 0) &&
                       s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
                const Elf64_Shdr *tsh = get_shdr(buf, s->st_shndx);
                if (tsh->sh_offset + s->st_value <= sz) {
                    uint32_t kcfi = 0;
                    memcpy(&kcfi, buf + tsh->sh_offset + s->st_value - 4, 4);
                    if (kcfi != 0 && kcfi != 0xd503201fU) {
                        ref->phy_en_kcfi = kcfi;
                        ref->has_phy_en_kcfi = 1;
                    }
                }
            }
        }
        if (!ref->has_phy_cm_kcfi) {
            if (strcmp(name, "__kcfi_typeid_dsi_phy_hw_v7_2_commit_phy_timing") == 0 ||
                strcmp(name, "__kcfi_typeid_dsi_phy_hw_v5_0_commit_phy_timing") == 0 ||
                strcmp(name, "__kcfi_typeid_dsi_phy_hw_v4_0_commit_phy_timing") == 0) {
                uint32_t kcfi = (uint32_t)(s->st_value & 0xffffffffULL);
                if (kcfi != 0) {
                    ref->phy_cm_kcfi = kcfi;
                    ref->has_phy_cm_kcfi = 1;
                }
            } else if ((strcmp(name, "dsi_phy_hw_v7_2_commit_phy_timing") == 0 ||
                        strcmp(name, "dsi_phy_hw_v5_0_commit_phy_timing") == 0 ||
                        strcmp(name, "dsi_phy_hw_v4_0_commit_phy_timing") == 0) &&
                       s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
                const Elf64_Shdr *tsh = get_shdr(buf, s->st_shndx);
                if (tsh->sh_offset + s->st_value <= sz) {
                    uint32_t kcfi = 0;
                    memcpy(&kcfi, buf + tsh->sh_offset + s->st_value - 4, 4);
                    if (kcfi != 0 && kcfi != 0xd503201fU) {
                        ref->phy_cm_kcfi = kcfi;
                        ref->has_phy_cm_kcfi = 1;
                    }
                }
            }
        }
        if (!ref->has_resync_kcfi) {
            if (strcmp(name, "__kcfi_typeid_dsi_phy_hw_v7_2_toggle_resync_fifo") == 0 ||
                strcmp(name, "__kcfi_typeid_dsi_phy_hw_v5_0_toggle_resync_fifo") == 0 ||
                strcmp(name, "__kcfi_typeid_dsi_phy_hw_v4_0_toggle_resync_fifo") == 0) {
                uint32_t kcfi = (uint32_t)(s->st_value & 0xffffffffULL);
                if (kcfi != 0) {
                    ref->resync_kcfi = kcfi;
                    ref->has_resync_kcfi = 1;
                }
            } else if ((strcmp(name, "dsi_phy_hw_v7_2_toggle_resync_fifo") == 0 ||
                        strcmp(name, "dsi_phy_hw_v5_0_toggle_resync_fifo") == 0 ||
                        strcmp(name, "dsi_phy_hw_v4_0_toggle_resync_fifo") == 0) &&
                       s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
                const Elf64_Shdr *tsh = get_shdr(buf, s->st_shndx);
                if (tsh->sh_offset + s->st_value <= sz) {
                    uint32_t kcfi = 0;
                    memcpy(&kcfi, buf + tsh->sh_offset + s->st_value - 4, 4);
                    if (kcfi != 0 && kcfi != 0xd503201fU) {
                        ref->resync_kcfi = kcfi;
                        ref->has_resync_kcfi = 1;
                    }
                }
            }
        }
        if (!ref->has_phy_cfg_kcfi) {
            if (strcmp(name, "__kcfi_typeid_dsi_display_mgr_phy_configure") == 0) {
                uint32_t kcfi = (uint32_t)(s->st_value & 0xffffffffULL);
                if (kcfi != 0) {
                    ref->phy_cfg_kcfi = kcfi;
                    ref->has_phy_cfg_kcfi = 1;
                }
            } else if (strcmp(name, "dsi_display_mgr_phy_configure") == 0 &&
                       s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
                const Elf64_Shdr *tsh = get_shdr(buf, s->st_shndx);
                if (tsh->sh_offset + s->st_value <= sz) {
                    uint32_t kcfi = 0;
                    memcpy(&kcfi, buf + tsh->sh_offset + s->st_value - 4, 4);
                    if (kcfi != 0 && kcfi != 0xd503201fU) {
                        ref->phy_cfg_kcfi = kcfi;
                        ref->has_phy_cfg_kcfi = 1;
                    }
                }
            }
        }
    }
    for (int k = 0; k < 5; k++) {
        if (!req_found[k]) {
            fprintf(stderr, "[patcher] ERROR: msm_drm.ko missing required symbol '%s' (incompatible ROM/driver)\n", req_syms[k]);
            free(buf);
            return -1;
        }
    }

    /* Extract struct module size & name offset */
    ref->mod_size = sh_tm->sh_size;
    ref->name_off = 0x18;
    const uint8_t *tm_data = buf + sh_tm->sh_offset;
    for (uint64_t off = 0; off + 8 <= sh_tm->sh_size; off++) {
        if (memcmp(tm_data + off, "msm_drm\0", 8) == 0) {
            ref->name_off = off;
            break;
        }
    }

    /* Extract init_module / cleanup_module relocation offsets and KCFI type-IDs */
    int got_init = 0, got_exit = 0;
    size_t nrelas = (size_t)(sh_rtm->sh_size / (sh_rtm->sh_entsize ? sh_rtm->sh_entsize : sizeof(Elf64_Rela)));
    size_t rent = sh_rtm->sh_entsize ? sh_rtm->sh_entsize : sizeof(Elf64_Rela);
    for (size_t i = 0; i < nrelas; i++) {
        const Elf64_Rela *r = (const Elf64_Rela *)(buf + sh_rtm->sh_offset + i * rent);
        uint32_t sidx = (uint32_t)ELF64_R_SYM(r->r_info);
        if (sidx >= nsyms) continue;
        const Elf64_Sym *s = (const Elf64_Sym *)(buf + sh_sym->sh_offset + (size_t)sidx * sh_sym->sh_entsize);
        if (s->st_name >= sh_str->sh_size) continue;
        const char *sname = strtab + s->st_name;

        uint32_t kcfi = 0;
        int has_kcfi = 0;
        if (s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
            const Elf64_Shdr *tsh = get_shdr(buf, s->st_shndx);
            if (tsh->sh_offset + s->st_value <= sz) {
                memcpy(&kcfi, buf + tsh->sh_offset + s->st_value - 4, 4);
                if (kcfi != 0 && kcfi != 0xd503201fU) has_kcfi = 1;
            }
        }

        if (strcmp(sname, "init_module") == 0) {
            ref->init_off = r->r_offset;
            got_init = 1;
            if (has_kcfi) {
                ref->init_kcfi = kcfi;
                ref->has_init_kcfi = 1;
            }
        } else if (strcmp(sname, "cleanup_module") == 0) {
            ref->exit_off = r->r_offset;
            got_exit = 1;
            if (has_kcfi) {
                ref->exit_kcfi = kcfi;
                ref->has_exit_kcfi = 1;
            }
        }
    }

    if (got_init && got_exit) {
        ref->has_layout = 1;
    }

    free(buf);
    return 0;
}

static int load_tuning_cfg(const char *cfg_path, struct haotian_oc_cfg *cfg) {
    cfg->magic = HAOTIAN_CFG_MAGIC;
    cfg->version = 1U;
    cfg->porch_scale = 1U;
    cfg->transfer_time_scale = 1U;
    cfg->recalc_min_dsi_clk = 1U;
    cfg->phy_timing_scale = 1U;

    if (!cfg_path || cfg_path[0] == '\0')
        return 0;

    FILE *fp = fopen(cfg_path, "r");
    if (!fp)
        return 0;

    char line[256];
    while (fgets(line, sizeof(line), fp) != NULL) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\0' || *p == '\n' || *p == '\r' || *p == '#')
            continue;
        char *eq = strchr(p, '=');
        if (!eq)
            continue;
        *eq = '\0';
        char *k_end = eq;
        while (k_end > p && (k_end[-1] == ' ' || k_end[-1] == '\t')) k_end--;
        *k_end = '\0';

        char *v = eq + 1;
        while (*v == ' ' || *v == '\t') v++;
        char *v_end = v + strlen(v);
        while (v_end > v && (v_end[-1] == '\n' || v_end[-1] == '\r' || v_end[-1] == ' ' || v_end[-1] == '\t'))
            v_end--;
        *v_end = '\0';
        if (*v == '\0')
            continue;

        uint32_t bv = (atoi(v) != 0) ? 1U : 0U;
        if (strcmp(p, "porch_scale") == 0)
            cfg->porch_scale = bv;
        else if (strcmp(p, "transfer_time_scale") == 0)
            cfg->transfer_time_scale = bv;
        else if (strcmp(p, "recalc_min_dsi_clk") == 0)
            cfg->recalc_min_dsi_clk = bv;
        else if (strcmp(p, "phy_timing_scale") == 0)
            cfg->phy_timing_scale = bv;
    }

    fclose(fp);
    return 1;
}

static int patch_tuning_cfg(uint8_t *ko, size_t ko_sz, const struct haotian_oc_cfg *cfg) {
    uint16_t data_idx = 0;
    const Elf64_Shdr *sh_data = find_section(ko, ko_sz, ".data", &data_idx);
    if (!sh_data || sh_data->sh_size < sizeof(struct haotian_oc_cfg))
        return 0;

    const Elf64_Ehdr *eh = (const Elf64_Ehdr *)ko;
    const Elf64_Shdr *sh_sym = find_section(ko, ko_sz, ".symtab", NULL);
    if (sh_sym && sh_sym->sh_entsize >= sizeof(Elf64_Sym) && sh_sym->sh_link < eh->e_shnum) {
        const Elf64_Shdr *sh_str = get_shdr(ko, (uint16_t)sh_sym->sh_link);
        if (sh_str->sh_offset + sh_str->sh_size <= ko_sz) {
            const char *strtab = (const char *)(ko + sh_str->sh_offset);
            size_t nsyms = (size_t)(sh_sym->sh_size / sh_sym->sh_entsize);
            for (size_t i = 0; i < nsyms; i++) {
                const Elf64_Sym *s = (const Elf64_Sym *)(ko + sh_sym->sh_offset + i * sh_sym->sh_entsize);
                if (s->st_name >= sh_str->sh_size) continue;
                if (s->st_shndx != data_idx) continue;
                if (strcmp(strtab + s->st_name, "haotian_oc_cfg") == 0 &&
                    s->st_value + sizeof(struct haotian_oc_cfg) <= sh_data->sh_size) {
                    struct haotian_oc_cfg cur;
                    memcpy(&cur, ko + sh_data->sh_offset + s->st_value, sizeof(cur));
                    if (cur.magic == HAOTIAN_CFG_MAGIC && cur.version == 1U) {
                        memcpy(ko + sh_data->sh_offset + s->st_value, cfg, sizeof(*cfg));
                        return 1;
                    }
                }
            }
        }
    }

    for (size_t off = 0; off + sizeof(struct haotian_oc_cfg) <= sh_data->sh_size; off += 4) {
        struct haotian_oc_cfg cur;
        memcpy(&cur, ko + sh_data->sh_offset + off, sizeof(cur));
        if (cur.magic == HAOTIAN_CFG_MAGIC && cur.version == 1U) {
            memcpy(ko + sh_data->sh_offset + off, cfg, sizeof(*cfg));
            return 2;
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <input.ko> <output.ko> [tuning.conf]\n", argv[0]);
        return 2;
    }

    const char *in_path = argv[1];
    const char *out_path = argv[2];
    const char *cfg_path = (argc >= 4) ? argv[3] : NULL;

    struct utsname uts;
    if (uname(&uts) != 0) {
        fprintf(stderr, "[patcher] ERROR: uname() failed: %s\n", strerror(errno));
        return 1;
    }

    size_t ko_sz = 0;
    uint8_t *ko = read_file_all(in_path, &ko_sz);
    if (!ko || !valid_elf64_ko(ko, ko_sz)) {
        fprintf(stderr, "[patcher] ERROR: invalid input module %s\n", in_path);
        free(ko);
        return 1;
    }

    /* 1. Inspect target device's msm_drm.ko */
    struct ref_info ref;
    memset(&ref, 0, sizeof(ref));
    const char *msm_paths[] = {
        "/vendor_dlkm/lib/modules/msm_drm.ko",
        "/vendor/lib/modules/msm_drm.ko",
    };
    const char *msm_path = NULL;
    for (int i = 0; i < 2; i++) {
        if (access(msm_paths[i], R_OK) == 0) {
            msm_path = msm_paths[i];
            break;
        }
    }
    if (!msm_path || inspect_msm_drm(msm_path, &ref) != 0) {
        free(ko);
        return 1;
    }

    /* 2. Read target symbol list from input.ko __versions */
    struct ver_entry ents[MAX_MOD_SYMS];
    int n_ents = 0;
    const Elf64_Shdr *sh_ver = find_section(ko, ko_sz, "__versions", NULL);
    if (sh_ver && sh_ver->sh_size >= 64) {
        size_t cnt = (size_t)(sh_ver->sh_size / 64);
        if (cnt > MAX_MOD_SYMS) cnt = MAX_MOD_SYMS;
        for (size_t i = 0; i < cnt; i++) {
            const uint8_t *e = ko + sh_ver->sh_offset + i * 64;
            memset(&ents[n_ents], 0, sizeof(ents[n_ents]));
            memcpy(&ents[n_ents].crc, e, 8);
            memcpy(ents[n_ents].name, e + 8, 55);
            ents[n_ents].name[55] = '\0';
            if (ents[n_ents].name[0] != '\0') n_ents++;
        }
    }

    /* 3. Harvest live CRCs (exact uname -r system_dlkm first, then system_dlkm, vendor_dlkm, vendor) */
    int n_found = 0;
    char exact_sys_dir[320];
    snprintf(exact_sys_dir, sizeof(exact_sys_dir), "/system_dlkm/lib/modules/%s", uts.release);
    /* Prefer vermagic flags from exact running kernel's system_dlkm if available */
    ref.has_flags = 0;
    scan_ko_dir(exact_sys_dir, 0, ents, n_ents, &n_found, &ref, 1);
    if (!ref.has_flags) {
        /* Fallback to msm_drm.ko flags */
        size_t msz = 0;
        uint8_t *mbuf = read_file_all(msm_path, &msz);
        if (mbuf) {
            if (extract_vermagic_flags(mbuf, msz, ref.vermagic_flags, sizeof(ref.vermagic_flags)))
                ref.has_flags = 1;
            free(mbuf);
        }
    }
    if (!ref.has_flags) {
        snprintf(ref.vermagic_flags, sizeof(ref.vermagic_flags), "SMP preempt mod_unload modversions aarch64");
        ref.has_flags = 1;
    }

    harvest_versions_from_ko(msm_path, ents, n_ents, &n_found, &ref, 0);
    scan_ko_dir("/system_dlkm/lib/modules", 0, ents, n_ents, &n_found, &ref, 0);
    scan_ko_dir("/vendor_dlkm/lib/modules", 0, ents, n_ents, &n_found, &ref, 0);
    scan_ko_dir("/vendor/lib/modules", 0, ents, n_ents, &n_found, &ref, 0);

    /* 4. Patch vermagic in .modinfo */
    const Elf64_Shdr *sh_mi = find_section(ko, ko_sz, ".modinfo", NULL);
    if (!sh_mi || sh_mi->sh_size < 16) {
        fprintf(stderr, "[patcher] ERROR: input.ko missing .modinfo\n");
        free(ko);
        return 1;
    }
    uint8_t *mi_start = ko + sh_mi->sh_offset;
    uint8_t *mi_end = mi_start + sh_mi->sh_size;
    uint8_t *vm_pos = NULL;
    for (uint8_t *p = mi_start; p + 9 < mi_end; p++) {
        if ((p == mi_start || *(p - 1) == '\0') && memcmp(p, "vermagic=", 9) == 0) {
            vm_pos = p;
            break;
        }
    }
    if (!vm_pos) {
        fprintf(stderr, "[patcher] ERROR: vermagic= not found in input.ko .modinfo\n");
        free(ko);
        return 1;
    }
    size_t vm_cap = (size_t)(mi_end - vm_pos);
    char new_vm[256];
    int vlen = snprintf(new_vm, sizeof(new_vm), "vermagic=%s %s", uts.release, ref.vermagic_flags);
    if (vlen <= 0 || (size_t)vlen >= vm_cap) {
        fprintf(stderr, "[patcher] ERROR: vermagic too long (%d >= %zu)\n", vlen, vm_cap);
        free(ko);
        return 1;
    }
    memset(vm_pos, 0, vm_cap);
    memcpy(vm_pos, new_vm, (size_t)vlen + 1);

    /* 5. Patch __versions CRCs */
    if (sh_ver && n_ents > 0) {
        for (int i = 0; i < n_ents; i++) {
            if (ents[i].found) {
                memcpy(ko + sh_ver->sh_offset + (size_t)i * 64, &ents[i].crc, 8);
            }
        }
    }

    /* 6. Patch __this_module size, name offset, init/exit rela offsets, and KCFI preambles */
    uint16_t tm_idx = 0;
    const Elf64_Shdr *sh_tm_c = find_section(ko, ko_sz, ".gnu.linkonce.this_module", &tm_idx);
    const Elf64_Shdr *sh_rtm_c = find_section(ko, ko_sz, ".rela.gnu.linkonce.this_module", NULL);
    const Elf64_Shdr *sh_sym_c = find_section(ko, ko_sz, ".symtab", NULL);
    if (ref.has_layout && sh_tm_c && sh_rtm_c && sh_sym_c && sh_sym_c->sh_entsize >= sizeof(Elf64_Sym)) {
        if (ref.mod_size == 0 || ref.mod_size > sh_tm_c->sh_size ||
            ref.init_off + 8 > ref.mod_size || ref.exit_off + 8 > ref.mod_size ||
            ref.name_off + 16 > ref.mod_size) {
            fprintf(stderr, "[patcher] ERROR: incompatible struct module layout (size=0x%llx init=0x%llx exit=0x%llx)\n",
                    (unsigned long long)ref.mod_size, (unsigned long long)ref.init_off, (unsigned long long)ref.exit_off);
            free(ko);
            return 1;
        }

        Elf64_Shdr *sh_tm = get_shdr_mut(ko, tm_idx);
        memset(ko + sh_tm->sh_offset, 0, (size_t)sh_tm->sh_size);
        memcpy(ko + sh_tm->sh_offset + ref.name_off, "haotian_disp_oc", 16);
        sh_tm->sh_size = ref.mod_size;

        const Elf64_Ehdr *eh = (const Elf64_Ehdr *)ko;
        const Elf64_Shdr *sh_str = get_shdr(ko, (uint16_t)sh_sym_c->sh_link);
        const char *strtab = (const char *)(ko + sh_str->sh_offset);
        size_t nsyms = (size_t)(sh_sym_c->sh_size / sh_sym_c->sh_entsize);

        /* Patch __this_module st_size and KCFI preambles for init_module / cleanup_module */
        for (size_t i = 0; i < nsyms; i++) {
            Elf64_Sym *s = (Elf64_Sym *)(ko + sh_sym_c->sh_offset + i * sh_sym_c->sh_entsize);
            if (s->st_name >= sh_str->sh_size) continue;
            const char *sname = strtab + s->st_name;
            if (strcmp(sname, "__this_module") == 0) {
                s->st_size = ref.mod_size;
            } else if (strcmp(sname, "init_module") == 0 && ref.has_init_kcfi &&
                       s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
                const Elf64_Shdr *tsh = get_shdr(ko, s->st_shndx);
                memcpy(ko + tsh->sh_offset + s->st_value - 4, &ref.init_kcfi, 4);
            } else if (strcmp(sname, "cleanup_module") == 0 && ref.has_exit_kcfi &&
                       s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
                const Elf64_Shdr *tsh = get_shdr(ko, s->st_shndx);
                memcpy(ko + tsh->sh_offset + s->st_value - 4, &ref.exit_kcfi, 4);
            } else if (strcmp(sname, "haotian_phy_enable_tramp") == 0 && ref.has_phy_en_kcfi &&
                       s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
                const Elf64_Shdr *tsh = get_shdr(ko, s->st_shndx);
                memcpy(ko + tsh->sh_offset + s->st_value - 4, &ref.phy_en_kcfi, 4);
            } else if (strcmp(sname, "haotian_phy_commit_tramp") == 0 && ref.has_phy_cm_kcfi &&
                       s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
                const Elf64_Shdr *tsh = get_shdr(ko, s->st_shndx);
                memcpy(ko + tsh->sh_offset + s->st_value - 4, &ref.phy_cm_kcfi, 4);
            } else if (strcmp(sname, "haotian_phy_resync_tramp") == 0 && ref.has_resync_kcfi &&
                       s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
                const Elf64_Shdr *tsh = get_shdr(ko, s->st_shndx);
                memcpy(ko + tsh->sh_offset + s->st_value - 4, &ref.resync_kcfi, 4);
            } else if (strcmp(sname, "haotian_phy_configure_tramp") == 0 && ref.has_phy_cfg_kcfi &&
                       s->st_shndx > 0 && s->st_shndx < eh->e_shnum && s->st_value >= 4) {
                const Elf64_Shdr *tsh = get_shdr(ko, s->st_shndx);
                memcpy(ko + tsh->sh_offset + s->st_value - 4, &ref.phy_cfg_kcfi, 4);
            }
        }

        /* Patch .rela.gnu.linkonce.this_module r_offset for init_module & cleanup_module */
        size_t rent = sh_rtm_c->sh_entsize ? sh_rtm_c->sh_entsize : sizeof(Elf64_Rela);
        size_t nrelas = (size_t)(sh_rtm_c->sh_size / rent);
        for (size_t i = 0; i < nrelas; i++) {
            Elf64_Rela *r = (Elf64_Rela *)(ko + sh_rtm_c->sh_offset + i * rent);
            uint32_t sidx = (uint32_t)ELF64_R_SYM(r->r_info);
            if (sidx >= nsyms) continue;
            const Elf64_Sym *s = (const Elf64_Sym *)(ko + sh_sym_c->sh_offset + (size_t)sidx * sh_sym_c->sh_entsize);
            if (s->st_name >= sh_str->sh_size) continue;
            const char *sname = strtab + s->st_name;
            if (strcmp(sname, "init_module") == 0) {
                r->r_offset = ref.init_off;
            } else if (strcmp(sname, "cleanup_module") == 0) {
                r->r_offset = ref.exit_off;
            }
        }
    }

    /* 6b. Patch configurable OC tuning struct in .data (zero extra kernel symbols) */
    struct haotian_oc_cfg tcfg;
    int cfg_loaded = load_tuning_cfg(cfg_path, &tcfg);
    int cfg_patched = patch_tuning_cfg(ko, ko_sz, &tcfg);

    /* 7. Atomic write to output.ko */
    char tmp_path[512];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", out_path);
    int fd = open(tmp_path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0) {
        fprintf(stderr, "[patcher] ERROR: cannot create %s: %s\n", tmp_path, strerror(errno));
        free(ko);
        return 1;
    }
    size_t written = 0;
    while (written < ko_sz) {
        ssize_t n = write(fd, ko + written, ko_sz - written);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) continue;
            close(fd);
            unlink(tmp_path);
            free(ko);
            return 1;
        }
        written += (size_t)n;
    }
    close(fd);
    if (rename(tmp_path, out_path) != 0) {
        fprintf(stderr, "[patcher] ERROR: rename failed: %s\n", strerror(errno));
        unlink(tmp_path);
        free(ko);
        return 1;
    }

    printf("[patcher] OK: %s\n", new_vm);
    printf("[patcher] struct module: size=0x%llx name=0x%llx init=0x%llx exit=0x%llx\n",
           (unsigned long long)ref.mod_size, (unsigned long long)ref.name_off,
           (unsigned long long)ref.init_off, (unsigned long long)ref.exit_off);
    printf("[patcher] KCFI: init=0x%08x(%s) exit=0x%08x(%s) phy_en=0x%08x(%s) phy_cm=0x%08x(%s) resync=0x%08x(%s) phy_cfg=0x%08x(%s)\n",
           ref.init_kcfi, ref.has_init_kcfi ? "live" : "default",
           ref.exit_kcfi, ref.has_exit_kcfi ? "live" : "default",
           ref.phy_en_kcfi, ref.has_phy_en_kcfi ? "live" : "default",
           ref.phy_cm_kcfi, ref.has_phy_cm_kcfi ? "live" : "default",
           ref.resync_kcfi, ref.has_resync_kcfi ? "live" : "default",
           ref.phy_cfg_kcfi, ref.has_phy_cfg_kcfi ? "live" : "default");
    printf("[patcher] tuning: porch=%u tt=%u minclk=%u phy=%u (%s/%s)\n",
           tcfg.porch_scale, tcfg.transfer_time_scale,
           tcfg.recalc_min_dsi_clk, tcfg.phy_timing_scale,
           cfg_loaded ? "conf" : "default",
           cfg_patched == 1 ? "symtab" : (cfg_patched == 2 ? "scan" : "missing"));
    printf("[patcher] CRCs matched: %d/%d\n", n_found, n_ents);
    for (int i = 0; i < n_ents; i++) {
        printf("  %-18s 0x%08llx [%s]\n", ents[i].name, (unsigned long long)ents[i].crc,
               ents[i].found ? "live" : "fallback");
    }

    free(ko);
    return 0;
}
