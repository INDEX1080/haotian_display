/*
 * haotian_ltpo_tierd — Zero-polling, kernel-event-driven per-tier LTPO & Touch Rate daemon
 * Author: GitHub:MoChara
 *
 * Uses /dev/mi_display/disp_feature (MI_DISP_IOCTL_REGISTER_EVENT: FPS & Power)
 * + inotify on Settings XMLs & state dir with poll(timeout = -1):
 *   - 0.00% CPU & 0 wakeups/sec at steady state (no timer polling, no periodic forks)
 *   - <0.2ms kernel interrupt latency (beats HyperOS 110ms idle timer on Scene/1035 too)
 *   - Lightweight SF 31117 (updateDisplayLockFps) preserves Qualcomm DPU Idle PC
 *   - Direct /dev/xiaomi-touch ioctl (mode=1011) links touch report rate to display Hz:
 *       auto  : <=144Hz -> 240Hz, 165Hz -> 300Hz (default)
 *       240   : always 240Hz
 *       300   : always 300Hz
 *       stock : leave untouched
 *   - LTPO modes:
 *       tier  : LTPO OFF on all OC tiers (132/144/165Hz); native LTPO on 60/90/120Hz
 *       hb    : LTPO OFF only on HB >1.5Gbps tiers (144/165Hz); native LTPO on 132/120/90/60Hz
 *       off   : Global LTPO OFF
 *       on    : Global native LTPO ON
 */

#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define SETTINGS_DIR        "/data/system/users/0"
#define SETTINGS_SYS_FILE   "settings_system.xml"
#define SETTINGS_SEC_FILE   "settings_secure.xml"
#define DRM_MODES_PATH      "/sys/class/drm/card0-DSI-1/modes"
#define DYN_FPS_PATH        "/sys/class/mi_display/disp-DSI-0/dynamic_fps"
#define BRIGHTNESS_PATH     "/sys/class/mi_display/disp-DSI-0/brightness_clone"
#define MI_DISP_DEV         "/dev/mi_display/disp_feature"
#define XIAOMI_TOUCH_DEV    "/dev/xiaomi-touch"

/* Verified from Xiaomi 15 Pro msm_drm.ko (.rodata+0x8a260 & +0x91510) */
#define MI_DISP_IOCTL_REGISTER_EVENT 0x400c4407UL
#define MI_DISP_PRIMARY              0
#define MI_DISP_EVENT_POWER          0U
#define MI_DISP_EVENT_FPS            4U

/* Verified from Xiaomi 15 Pro xiaomi_touch.ko & synaptics_tcm2.ko */
#define XTOUCH_IOCTL_SELECT_ID       0x5403UL
#define XTOUCH_IOCTL_COMMON_DATA     0xc4085400UL
#define XTOUCH_CMD_SET_CUR_VALUE     0U
#define XTOUCH_MODE_REPORT_RATE      1011U

struct disp_event_req {
    uint32_t flag;
    int32_t  disp_id;
    uint32_t type;
};

struct disp_event_hdr {
    int32_t  disp_id;
    uint32_t type;
    uint32_t length;
};

struct xiaomi_touch_common_data {
    int8_t   touch_id;
    uint8_t  cmd;
    uint16_t mode;
    uint16_t data_len;
    uint16_t pad;
    int32_t  data_buf[256];
};

static volatile sig_atomic_t g_stop = 0;
static volatile sig_atomic_t g_resync = 0;

static char g_state_dir[256];
static char g_log_path[300];
static char g_active_path[300];
static char g_mode_path[300];
static char g_touch_mode_path[300];
static char g_touch_active_path[300];

static int g_fd_dyn_fps = -1;
static int g_fd_bright = -1;
static int g_fd_disp = -1;
static int g_fd_touch = -1;

static void on_sigterm(int sig) {
    (void)sig;
    g_stop = 1;
}

static void on_sigusr1(int sig) {
    (void)sig;
    g_resync = 1;
}

static void log_msg(const char *msg) {
    FILE *fp = fopen(g_log_path, "a");
    if (!fp) return;
    time_t now = time(NULL);
    struct tm tm_now;
    localtime_r(&now, &tm_now);
    char ts[32];
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", &tm_now);
    fprintf(fp, "[%s] %s\n", ts, msg);
    fclose(fp);
}

static void write_file_str(const char *path, const char *val) {
    FILE *fp = fopen(path, "w");
    if (!fp) return;
    fprintf(fp, "%s\n", val);
    fclose(fp);
}

static int read_sysfs_int(int *fd_ptr, const char *path) {
    if (*fd_ptr < 0) {
        *fd_ptr = open(path, O_RDONLY | O_CLOEXEC);
        if (*fd_ptr < 0) return -1;
    }
    char buf[32];
    ssize_t n = pread(*fd_ptr, buf, sizeof(buf) - 1, 0);
    if (n <= 0) {
        close(*fd_ptr);
        *fd_ptr = -1;
        return -1;
    }
    buf[n] = '\0';
    return atoi(buf);
}

static int run_cmd_capture(const char *cmd, char *out, size_t out_sz) {
    if (out && out_sz > 0) out[0] = '\0';
    FILE *fp = popen(cmd, "r");
    if (!fp) return -1;
    size_t total = 0;
    if (out && out_sz > 1) {
        while (total < out_sz - 1) {
            size_t n = fread(out + total, 1, out_sz - 1 - total, fp);
            if (n == 0) break;
            total += n;
        }
        out[total] = '\0';
    }
    int st = pclose(fp);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

static void trim_ws(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' || s[len - 1] == ' ' || s[len - 1] == '\t'))
        s[--len] = '\0';
}

static int read_setting_int(const char *ns, const char *key) {
    char cmd[192], buf[128];
    snprintf(cmd, sizeof(cmd), "/system/bin/settings get %s %s 2>/dev/null", ns, key);
    if (run_cmd_capture(cmd, buf, sizeof(buf)) != 0) return -1;
    trim_ws(buf);
    if (buf[0] == '\0' || strcmp(buf, "null") == 0 || strcasecmp(buf, "infinity") == 0)
        return -1;
    char *end = NULL;
    double v = strtod(buf, &end);
    if (end == buf || v < 0.0 || v > 500.0) return -1;
    return (int)(v + 0.5);
}

static int is_fps_supported(int target_fps) {
    if (target_fps <= 0 || target_fps > 500) return 0;
    FILE *fp = fopen(DRM_MODES_PATH, "r");
    if (!fp) return 0;
    char suffix[32];
    snprintf(suffix, sizeof(suffix), "x%dcmd", target_fps);
    size_t slen = strlen(suffix);
    char line[128];
    int found = 0;
    while (fgets(line, sizeof(line), fp)) {
        trim_ws(line);
        size_t len = strlen(line);
        if (len >= slen && strcmp(line + len - slen, suffix) == 0) {
            found = 1;
            break;
        }
    }
    fclose(fp);
    return found;
}

static void read_file_mode(const char *path, const char *def_val, char *out, size_t sz) {
    strncpy(out, def_val, sz - 1);
    out[sz - 1] = '\0';
    FILE *fp = fopen(path, "r");
    if (!fp) return;
    if (fgets(out, (int)sz, fp)) {
        trim_ws(out);
        if (out[0] == '\0') strncpy(out, def_val, sz - 1);
    }
    fclose(fp);
}

static int oc_threshold_for_mode(const char *mode) {
    if (strcmp(mode, "hb") == 0) return 132;
    return 120;
}

/* Direct kernel ioctl to set Synaptics TCM2 touch report rate (240Hz / 300Hz) with zero fork */
static int touch_set_report_rate(int rate_hz) {
    if (rate_hz <= 0) return 0;
    if (g_fd_touch < 0) {
        g_fd_touch = open(XIAOMI_TOUCH_DEV, O_RDWR | O_CLOEXEC);
        if (g_fd_touch < 0) return -1;
        if (ioctl(g_fd_touch, XTOUCH_IOCTL_SELECT_ID, (unsigned long)0) != 0) {
            close(g_fd_touch);
            g_fd_touch = -1;
            return -1;
        }
    }
    struct xiaomi_touch_common_data d;
    memset(&d, 0, sizeof(d));
    d.touch_id = 0;
    d.cmd = XTOUCH_CMD_SET_CUR_VALUE;
    d.mode = XTOUCH_MODE_REPORT_RATE;
    d.data_len = 1;
    d.data_buf[0] = rate_hz;

    if (ioctl(g_fd_touch, XTOUCH_IOCTL_COMMON_DATA, &d) != 0) {
        close(g_fd_touch);
        g_fd_touch = -1;
        return -1;
    }
    return 0;
}

static int current_touch_rate = -1; /* -1 = uninit, 0 = stock, 240/300 = applied Hz */

static void sync_touch_rate(int display_fps, int force_apply) {
    char tmode[32];
    read_file_mode(g_touch_mode_path, "auto", tmode, sizeof(tmode));

    int want_rate = 0;
    if (strcmp(tmode, "stock") == 0) {
        want_rate = 0;
    } else if (strcmp(tmode, "240") == 0) {
        want_rate = 240;
    } else if (strcmp(tmode, "300") == 0) {
        want_rate = 300;
    } else {
        /* Default "auto": <=144Hz -> 240Hz, >=165Hz -> 300Hz */
        want_rate = (display_fps >= 165) ? 300 : 240;
    }

    if (want_rate == 0) {
        if (current_touch_rate != 0 || force_apply) {
            current_touch_rate = 0;
            write_file_str(g_touch_active_path, "stock");
            log_msg("touch: mode=stock (untouched)");
        }
        return;
    }

    if (force_apply || want_rate != current_touch_rate) {
        if (touch_set_report_rate(want_rate) == 0) {
            current_touch_rate = want_rate;
            char abuf[32], msg[128];
            snprintf(abuf, sizeof(abuf), "%dHz", want_rate);
            snprintf(msg, sizeof(msg), "touch: mode=%s disp=%dHz -> report_rate=%dHz",
                     tmode, display_fps, want_rate);
            write_file_str(g_touch_active_path, abuf);
            log_msg(msg);
        }
    }
}

static int64_t now_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
    return (int64_t)ts.tv_sec * 1000LL + (int64_t)(ts.tv_nsec / 1000000L);
}

static int read_peak_setting(void) {
    int peak = read_setting_int("secure", "miui_refresh_rate");
    if (peak <= 0) peak = read_setting_int("secure", "user_refresh_rate");
    if (peak <= 0) peak = read_setting_int("system", "user_refresh_rate");
    if (peak <= 0) peak = read_setting_int("system", "peak_refresh_rate");
    return peak;
}

static void sf_read_policy_info(int *out_min_fps, int *out_max_fps,
                                int *out_default_mode_id, int *out_mode132_id,
                                int *out_mode120_id) {
    if (out_min_fps) *out_min_fps = -1;
    if (out_max_fps) *out_max_fps = -1;
    if (out_default_mode_id) *out_default_mode_id = -1;
    if (out_mode132_id) *out_mode132_id = -1;
    if (out_mode120_id) *out_mode120_id = -1;

    FILE *fp = popen("/system/bin/dumpsys SurfaceFlinger 2>/dev/null", "r");
    if (!fp) return;
    char line[512];
    char active_res[48] = "";
    while (fgets(line, sizeof(line), fp)) {
        if (active_res[0] == '\0') {
            char *am = strstr(line, "activeMode=");
            if (am) {
                char *rs = strstr(am, "resolution=");
                if (rs) {
                    rs += 11;
                    size_t i = 0;
                    while (rs[i] && rs[i] != ',' && rs[i] != ' ' && i < sizeof(active_res) - 1) {
                        active_res[i] = rs[i];
                        i++;
                    }
                    active_res[i] = '\0';
                }
            }
        }
        if (strstr(line, "{normal}") && (active_res[0] == '\0' || strstr(line, active_res))) {
            if (out_mode132_id && *out_mode132_id < 0 && strstr(line, "vsyncRate=132.00 Hz")) {
                char *idp = strstr(line, "{id=");
                if (idp) *out_mode132_id = atoi(idp + 4);
            } else if (out_mode120_id && *out_mode120_id < 0 && strstr(line, "vsyncRate=120.00 Hz")) {
                char *idp = strstr(line, "{id=");
                if (idp) *out_mode120_id = atoi(idp + 4);
            }
        }
        char *p = strstr(line, "displayManagerPolicy=");
        if (!p) continue;
        char *dm = strstr(p, "defaultModeId=");
        if (dm && out_default_mode_id) {
            *out_default_mode_id = atoi(dm + 14);
        }
        char *rp = strstr(p, "render=[");
        if (rp) {
            double rmin = -1.0, rmax = -1.0;
            if (sscanf(rp + 8, "%lf Hz, %lf Hz", &rmin, &rmax) == 2) {
                if (out_min_fps && rmin >= 0.0 && rmin <= 500.0) *out_min_fps = (int)(rmin + 0.5);
                if (out_max_fps && rmax >= 0.0 && rmax <= 500.0) *out_max_fps = (int)(rmax + 0.5);
            }
        }
        break;
    }
    pclose(fp);
}

static void sf_set_lock_fps(int lock_fps) {
    char cmd[128], buf[64];
    snprintf(cmd, sizeof(cmd), "/system/bin/service call SurfaceFlinger 31117 i32 %d >/dev/null 2>&1",
             lock_fps);
    run_cmd_capture(cmd, buf, sizeof(buf));
}

static void sf_set_game_flag(int enable) {
    char cmd[128], buf[64];
    snprintf(cmd, sizeof(cmd), "/system/bin/service call SurfaceFlinger 31108 i32 %d >/dev/null 2>&1",
             enable ? 1 : 0);
    run_cmd_capture(cmd, buf, sizeof(buf));
}

static void sf_set_mode_1035(int mode_id) {
    if (mode_id < 0) return;
    char cmd[128], buf[64];
    snprintf(cmd, sizeof(cmd), "/system/bin/service call SurfaceFlinger 1035 i32 %d >/dev/null 2>&1",
             mode_id);
    run_cmd_capture(cmd, buf, sizeof(buf));
}

static int open_mi_disp_events(void) {
    int fd = open(MI_DISP_DEV, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return -1;

    struct disp_event_req req;
    req.flag = 0;
    req.disp_id = MI_DISP_PRIMARY;
    req.type = MI_DISP_EVENT_FPS;
    if (ioctl(fd, MI_DISP_IOCTL_REGISTER_EVENT, &req) != 0) {
        close(fd);
        return -1;
    }

    req.type = MI_DISP_EVENT_POWER;
    (void)ioctl(fd, MI_DISP_IOCTL_REGISTER_EVENT, &req);
    return fd;
}

static void drain_disp_events(int *out_last_fps, int *out_got_power) {
    if (out_last_fps) *out_last_fps = -1;
    if (out_got_power) *out_got_power = 0;
    if (g_fd_disp < 0) return;

    uint8_t buf[256];
    for (;;) {
        ssize_t n = read(g_fd_disp, buf, sizeof(buf));
        if (n < (ssize_t)sizeof(struct disp_event_hdr)) break;
        struct disp_event_hdr hdr;
        memcpy(&hdr, buf, sizeof(hdr));
        if (hdr.disp_id != MI_DISP_PRIMARY) continue;
        if (hdr.type == MI_DISP_EVENT_FPS && n >= (ssize_t)(sizeof(hdr) + 4)) {
            uint32_t fps = 0;
            memcpy(&fps, buf + sizeof(hdr), 4);
            if (out_last_fps && fps > 0 && fps <= 500) {
                *out_last_fps = (int)fps;
            }
        } else if (hdr.type == MI_DISP_EVENT_POWER) {
            if (out_got_power) *out_got_power = 1;
        }
    }
}

static int current_sf_lock = -1;    /* -1 = uninit, 0 = unlocked, >0 = 31117 locked fps */
static int current_game_flag = 0;
static int visited_above_132 = 0;
static int64_t at_132_since_ms = 0;

static void handle_post_unlock(int pol_min, int pol_max, int pol_mode_id,
                               int mode132_id, int mode120_id,
                               const char *mode, int oc_thresh, int *io_want_lock) {
    usleep(60000);
    int post_fps = -1;
    drain_disp_events(&post_fps, NULL);
    int cur_fps = read_sysfs_int(&g_fd_dyn_fps, DYN_FPS_PATH);
    int after_min = -1, after_max = -1, after_mode = -1, after_m132 = -1, after_m120 = -1;
    sf_read_policy_info(&after_min, &after_max, &after_mode, &after_m132, &after_m120);
    if (mode132_id < 0) mode132_id = after_m132;
    if (mode120_id < 0) mode120_id = after_m120;

    int new_smart = read_setting_int("system", "is_smart_fps");
    int new_peak = read_peak_setting();

    /* Case 1: User genuinely switched Settings into an OC tier during unlock/resync */
    if (new_smart != 1 && new_peak > oc_thresh && cur_fps > oc_thresh &&
        is_fps_supported(cur_fps) && strcmp(mode, "on") != 0) {
        sf_set_lock_fps(cur_fps);
        *io_want_lock = cur_fps;
        if (cur_fps > 132) {
            visited_above_132 = 1;
            at_132_since_ms = 0;
        } else if (cur_fps == 132) {
            at_132_since_ms = now_ms();
        }
        sync_touch_rate(cur_fps, 0);
        usleep(30000);
        drain_disp_events(NULL, NULL);
        return;
    }

    /* Case 2: SF 31117(0) restored stale mUnsetFps (> oc_thresh) from a prior Scene/1035 OC lock */
    if ((after_max > oc_thresh || cur_fps > oc_thresh) &&
        pol_max > 0 && pol_max <= oc_thresh && pol_mode_id >= 0) {
        /* If 31117(0) snapped back into HB (>132Hz) while target is <=120Hz, bridge safely via 132Hz -> 120Hz */
        if (pol_max <= 120 && (cur_fps > 132 || after_max > 132) &&
            mode132_id >= 0 && mode132_id != pol_mode_id) {
            sf_set_mode_1035(mode132_id);
            usleep(250000);
        }
        /* For <120Hz (60/90Hz), settle at 120@normal (1286M, 6d 00) before switching DDIC divider */
        if (pol_max < 120 && mode120_id >= 0 && mode120_id != pol_mode_id) {
            sf_set_mode_1035(mode120_id);
            usleep(200000);
        }
        sf_set_mode_1035(pol_mode_id);
        visited_above_132 = 0;
        at_132_since_ms = (pol_max == 132) ? now_ms() : 0;
        sync_touch_rate(pol_max, 0);
        usleep(40000);
        drain_disp_events(NULL, NULL);
        return;
    }

    /* Case 3: Scene explicitly requested 60/90Hz while Settings restored 120Hz */
    if (pol_min > 0 && pol_min == pol_max && pol_max < 120 &&
        pol_mode_id >= 0 && after_max != pol_max) {
        sf_set_mode_1035(pol_mode_id);
        usleep(40000);
        drain_disp_events(NULL, NULL);
    }
}

static void sync_policy(int force_apply) {
    char mode[32];
    read_file_mode(g_mode_path, "tier", mode, sizeof(mode));
    int oc_thresh = oc_threshold_for_mode(mode);

    int smart = read_setting_int("system", "is_smart_fps");
    int peak = read_peak_setting();

    int dyn_fps = read_sysfs_int(&g_fd_dyn_fps, DYN_FPS_PATH);
    int pol_min = -1, pol_max = -1, pol_mode_id = -1, mode132_id = -1, mode120_id = -1;
    sf_read_policy_info(&pol_min, &pol_max, &pol_mode_id, &mode132_id, &mode120_id);

    int target_fps = 0;
    if (smart != 1 && peak > oc_thresh && is_fps_supported(peak)) {
        target_fps = peak;
    } else if (pol_max > oc_thresh && is_fps_supported(pol_max)) {
        target_fps = pol_max;
    } else if (dyn_fps > oc_thresh && is_fps_supported(dyn_fps)) {
        target_fps = dyn_fps;
    } else if (pol_max > 0 && pol_max <= oc_thresh) {
        target_fps = pol_max;
    } else {
        target_fps = (smart == 1) ? 120 : peak;
    }

    if (target_fps > 132 || dyn_fps > 132) {
        visited_above_132 = 1;
        at_132_since_ms = 0;
    } else if (target_fps == 132 || dyn_fps == 132) {
        if (at_132_since_ms == 0) at_132_since_ms = now_ms();
    }

    int want_lock = 0;
    int want_game = 0;

    if (strcmp(mode, "on") == 0) {
        want_lock = 0;
        want_game = 0;
    } else if (strcmp(mode, "off") == 0) {
        if (target_fps > 0 && is_fps_supported(target_fps)) {
            want_lock = target_fps;
            want_game = 0;
        } else {
            want_lock = 0;
            want_game = 1;
        }
    } else {
        if (target_fps > oc_thresh && is_fps_supported(target_fps)) {
            want_lock = target_fps;
            want_game = 0;
        } else {
            want_lock = 0;
            want_game = 0;
        }
    }

    /* Always synchronize touch report rate to effective target_fps */
    int eff_for_touch = (want_lock > 0) ? want_lock : ((target_fps > 0) ? target_fps : dyn_fps);
    if (read_sysfs_int(&g_fd_bright, BRIGHTNESS_PATH) > 0) {
        sync_touch_rate(eff_for_touch, force_apply);
    }

    if (current_sf_lock == -1 && want_lock == 0 && want_game == 0 && !force_apply) {
        current_sf_lock = 0;
        current_game_flag = 0;
        write_file_str(g_active_path, "native_ltpo_on");
        char msg[192];
        snprintf(msg, sizeof(msg), "init: mode=%s smart=%d peak=%d pol=%d dyn=%d -> native LTPO untouched",
                 mode, smart, peak, pol_max, dyn_fps);
        log_msg(msg);
        return;
    }

    if (visited_above_132 && target_fps == 120 &&
        at_132_since_ms > 0 && (now_ms() - at_132_since_ms) >= 250) {
        /* Panel already settled at 132Hz (LB) for >=250ms; no redundant bounce needed for 120Hz */
        visited_above_132 = 0;
        at_132_since_ms = 0;
    }

    int need_hb_resync = (visited_above_132 && target_fps > 0 && target_fps <= 120 && is_fps_supported(132));
    int state_changed = (want_lock != current_sf_lock || want_game != current_game_flag);

    if (force_apply || need_hb_resync || state_changed) {
        if (need_hb_resync) {
            if (current_game_flag) {
                sf_set_game_flag(0);
                current_game_flag = 0;
            }
            sf_set_lock_fps(132);
            usleep(250000);
            /* When landing on <120Hz (60/90Hz), settle at 120@normal (1286M, 6d 00) first so the
             * DSI clock change (1414.6M->1286M) is completely separated from DDIC divider change (6d 00->6d 01). */
            if (target_fps < 120 && is_fps_supported(120)) {
                sf_set_lock_fps(120);
                usleep(200000);
            }
            sf_set_lock_fps(want_lock);
            if (want_game) {
                sf_set_game_flag(1);
                current_game_flag = 1;
            }
            visited_above_132 = 0;
            at_132_since_ms = 0;
            if (want_lock == 0) {
                handle_post_unlock(pol_min, pol_max, pol_mode_id, mode132_id, mode120_id, mode, oc_thresh, &want_lock);
            } else {
                usleep(30000);
                drain_disp_events(NULL, NULL);
            }
        } else {
            if (want_game != current_game_flag || (force_apply && want_game)) {
                sf_set_game_flag(want_game);
                current_game_flag = want_game;
            }
            if (want_lock > 0 && (want_lock != current_sf_lock || force_apply)) {
                sf_set_lock_fps(want_lock);
                usleep(30000);
                drain_disp_events(NULL, NULL);
            } else if (want_lock == 0 && current_sf_lock > 0) {
                /* Even from 132Hz, separate 1414.6M->1286M from 60/90Hz DDIC divider change */
                if (current_sf_lock >= 132 && target_fps > 0 && target_fps < 120 && is_fps_supported(120)) {
                    sf_set_lock_fps(120);
                    usleep(200000);
                }
                sf_set_lock_fps(0);
                handle_post_unlock(pol_min, pol_max, pol_mode_id, mode132_id, mode120_id, mode, oc_thresh, &want_lock);
            }
        }

        current_sf_lock = want_lock;

        char active_buf[64], msg[256];
        if (want_lock > 0) {
            snprintf(active_buf, sizeof(active_buf), "oc_ltpo_off_%dHz", want_lock);
            snprintf(msg, sizeof(msg), "apply: mode=%s smart=%d peak=%d pol=%d dyn=%d -> LTPO OFF (31117=%d, eco)%s",
                     mode, smart, peak, pol_max, dyn_fps, want_lock, need_hb_resync ? " [132Hz resync]" : "");
        } else if (want_game) {
            snprintf(active_buf, sizeof(active_buf), "global_ltpo_off");
            snprintf(msg, sizeof(msg), "apply: mode=%s smart=%d peak=%d pol=%d dyn=%d -> global LTPO OFF%s",
                     mode, smart, peak, pol_max, dyn_fps, need_hb_resync ? " [132Hz resync]" : "");
        } else {
            snprintf(active_buf, sizeof(active_buf), "native_ltpo_on");
            snprintf(msg, sizeof(msg), "apply: mode=%s smart=%d peak=%d pol=%d dyn=%d -> native LTPO ON%s",
                     mode, smart, peak, pol_max, dyn_fps, need_hb_resync ? " [132Hz resync]" : "");
        }
        write_file_str(g_active_path, active_buf);
        log_msg(msg);
    }
}

int main(int argc, char **argv) {
    const char *state_dir = (argc > 1) ? argv[1] : "/data/adb/modules/haotian_display_oc/state";
    snprintf(g_state_dir, sizeof(g_state_dir), "%s", state_dir);
    snprintf(g_log_path, sizeof(g_log_path), "%s/ltpo.log", g_state_dir);
    snprintf(g_active_path, sizeof(g_active_path), "%s/ltpo_active", g_state_dir);
    snprintf(g_mode_path, sizeof(g_mode_path), "%s/ltpo_mode", g_state_dir);
    snprintf(g_touch_mode_path, sizeof(g_touch_mode_path), "%s/touch_mode", g_state_dir);
    snprintf(g_touch_active_path, sizeof(g_touch_active_path), "%s/touch_active", g_state_dir);

    mkdir(g_state_dir, 0755);

    if (argc > 2 && strcmp(argv[2], "--once") == 0) {
        sync_policy(0);
        return 0;
    }

    signal(SIGTERM, on_sigterm);
    signal(SIGINT, on_sigterm);
    signal(SIGUSR1, on_sigusr1);

    sf_set_game_flag(0);
    current_game_flag = 0;

    int ifd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    int wd_set = -1;
    int wd_state = -1;
    if (ifd >= 0) {
        wd_set = inotify_add_watch(ifd, SETTINGS_DIR, IN_MOVED_TO | IN_CLOSE_WRITE);
        wd_state = inotify_add_watch(ifd, g_state_dir, IN_MOVED_TO | IN_CLOSE_WRITE);
    }

    g_fd_disp = open_mi_disp_events();

    {
        char init_msg[128];
        snprintf(init_msg, sizeof(init_msg), "haotian_ltpo_tierd v1.5 started (mi_disp_events=%s)",
                 g_fd_disp >= 0 ? "ON,0-poll" : "fallback");
        log_msg(init_msg);
    }
    sync_policy(0);
    drain_disp_events(NULL, NULL);

    char evbuf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
    while (!g_stop) {
        struct pollfd pfds[2];
        int nfds = 0;
        int idx_inotify = -1;
        int idx_disp = -1;

        if (ifd >= 0) {
            idx_inotify = nfds;
            pfds[nfds].fd = ifd;
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            nfds++;
        }
        if (g_fd_disp >= 0) {
            idx_disp = nfds;
            pfds[nfds].fd = g_fd_disp;
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            nfds++;
        }

        int timeout_ms = (g_fd_disp >= 0) ? -1 : 250;
        int ret = (nfds > 0) ? poll(pfds, (nfds_t)nfds, timeout_ms) : (sleep(1), 0);

        if (g_stop) break;

        int need_sync = 0;
        int force = 0;
        int debounce = 0;

        if (g_resync) {
            g_resync = 0;
            need_sync = 1;
            force = 1;
        }

        if (ret > 0 && idx_inotify >= 0 && (pfds[idx_inotify].revents & POLLIN)) {
            for (;;) {
                ssize_t len = read(ifd, evbuf, sizeof(evbuf));
                if (len <= 0) break;
                for (char *ptr = evbuf; ptr < evbuf + len; ) {
                    struct inotify_event *ev = (struct inotify_event *)ptr;
                    if (ev->len > 0) {
                        if (ev->wd == wd_set &&
                            (strcmp(ev->name, SETTINGS_SEC_FILE) == 0 ||
                             strcmp(ev->name, SETTINGS_SYS_FILE) == 0)) {
                            need_sync = 1;
                            debounce = 1;
                        } else if (ev->wd == wd_state &&
                                   (strcmp(ev->name, "ltpo_mode") == 0 ||
                                    strcmp(ev->name, "touch_mode") == 0)) {
                            need_sync = 1;
                            force = 1;
                        }
                    }
                    ptr += sizeof(struct inotify_event) + ev->len;
                }
            }
        }

        if (ret > 0 && idx_disp >= 0 && (pfds[idx_disp].revents & POLLIN)) {
            int ev_fps = -1;
            int got_power = 0;
            drain_disp_events(&ev_fps, &got_power);

            int bright = read_sysfs_int(&g_fd_bright, BRIGHTNESS_PATH);
            if (bright > 0) {
                if (ev_fps > 0) {
                    char mode[32];
                    read_file_mode(g_mode_path, "tier", mode, sizeof(mode));
                    int oc_thresh = oc_threshold_for_mode(mode);

                    if (ev_fps > 132) {
                        visited_above_132 = 1;
                        at_132_since_ms = 0;
                    } else if (ev_fps == 132) {
                        if (at_132_since_ms == 0) at_132_since_ms = now_ms();
                    }

                    /* Lock SF 31117 immediately BEFORE touch ioctl to beat HyperOS 110ms idleTimer */
                    if (strcmp(mode, "on") != 0 && ev_fps > oc_thresh && is_fps_supported(ev_fps)) {
                        if (current_sf_lock != ev_fps) {
                            sf_set_lock_fps(ev_fps);
                            current_sf_lock = ev_fps;
                            usleep(30000);
                            drain_disp_events(NULL, NULL);
                            char active_buf[64], msg[160];
                            snprintf(active_buf, sizeof(active_buf), "oc_ltpo_off_%dHz", ev_fps);
                            snprintf(msg, sizeof(msg), "event-fps: %dHz -> LTPO OFF (31117=%d, eco)", ev_fps, ev_fps);
                            write_file_str(g_active_path, active_buf);
                            log_msg(msg);
                        }
                        sync_touch_rate(ev_fps, 0);
                    } else {
                        sync_touch_rate(ev_fps, 0);
                        if (ev_fps <= oc_thresh && (current_sf_lock > 0 || visited_above_132)) {
                            need_sync = 1;
                        }
                    }
                } else if (got_power) {
                    /* Screen woke up: wait briefly for touch IC PWR_ON resume, then re-apply touch rate & lock */
                    usleep(150000);
                    int cur_fps = read_sysfs_int(&g_fd_dyn_fps, DYN_FPS_PATH);
                    sync_touch_rate((cur_fps > 0) ? cur_fps : ((current_sf_lock > 0) ? current_sf_lock : 120), 1);
                    if (current_sf_lock > 0) {
                        need_sync = 1;
                        force = 1;
                    }
                }
            }
        } else if (ret == 0 && g_fd_disp < 0) {
            int bright = read_sysfs_int(&g_fd_bright, BRIGHTNESS_PATH);
            if (bright > 0) {
                int dyn_fps = read_sysfs_int(&g_fd_dyn_fps, DYN_FPS_PATH);
                if (dyn_fps > 0) sync_touch_rate(dyn_fps, 0);
                if ((dyn_fps > 120 && current_sf_lock != dyn_fps) ||
                    (dyn_fps > 0 && dyn_fps <= 120 && current_sf_lock > 0)) {
                    need_sync = 1;
                }
            }
        }

        if (need_sync) {
            if (debounce) usleep(50000);
            if (!g_stop) sync_policy(force);
        }
    }

    if (current_sf_lock > 0) sf_set_lock_fps(0);
    if (current_game_flag) sf_set_game_flag(0);
    if (current_sf_lock > 0 || current_game_flag) {
        write_file_str(g_active_path, "native_ltpo_on");
        log_msg("haotian_ltpo_tierd stopped -> restored native LTPO");
    } else {
        log_msg("haotian_ltpo_tierd stopped");
    }

    if (g_fd_touch >= 0) close(g_fd_touch);
    if (g_fd_disp >= 0) close(g_fd_disp);
    if (g_fd_dyn_fps >= 0) close(g_fd_dyn_fps);
    if (g_fd_bright >= 0) close(g_fd_bright);
    if (ifd >= 0) close(ifd);
    return 0;
}
