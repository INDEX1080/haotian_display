#include <stdint.h>
#include <stddef.h>

extern int _printk(const char *fmt, ...);
extern int register_kprobe(void *kp);
extern void unregister_kprobe(void *kp);
extern void mutex_lock(void *lock);
extern void mutex_unlock(void *lock);
extern void *__kmalloc(size_t size, unsigned int flags);
extern void *kmemdup(const void *src, size_t len, unsigned int gfp);
extern void *memcpy(void *dst, const void *src, size_t n);

#define GFP_KERNEL      0xcc0U
#define GFP_KERNEL_ZERO 0xdc0U

#define DSI_MODE_SIZE       0xd8UL
#define DSI_PRIV_INFO_SIZE  0x14f0UL

/* Verified offsets on Xiaomi 15 Pro (haotian) OS4.0.x / SM8750 msm_drm.ko */
#define OFF_DF_PRIMARY_DISP 0x30UL

#define OFF_DISP_DRM_DEV    0x08UL
#define OFF_DISP_LOCK       0x48UL
#define OFF_DISP_CTRL_CNT   0xa0UL
#define OFF_DISP_CTRL0_PHY  0xc0UL
#define OFF_DISP_PANEL      0x108UL
#define OFF_DISP_MODES      0x318UL
#define OFF_DISP_CFG_BITCLK 0x3e0UL

/* struct msm_dsi_phy & struct dsi_phy_cfg offsets (SM8750 DSI PHY v7.2) */
#define OFF_PHY_LOCK        0x20UL
#define OFF_PHY_OPS_ENABLE  0xa0UL
#define OFF_PHY_OPS_COMMIT  0xf8UL
#define OFF_PHY_CFG_BITCLK  0x2c8UL /* &phy->cfg (0x190) + 0x138 */
#define OFF_PHY_CFG_VREG0   0x2e8UL /* &phy->cfg (0x190) + 0x158 */
#define OFF_PHY_CFG_VREG1   0x2f0UL /* &phy->cfg (0x190) + 0x160 */
#define OFF_CFG_BITCLK      0x138UL
#define DSI_PHY_V72_1P5G_HZ 1500000000ULL

#define OFF_DRM_DEV_PRIV    0x38UL
#define OFF_DRM_MC_MUTEX    0x1b0UL
#define OFF_DRM_MC_MAX_W    0x3a8UL
#define OFF_DRM_MC_MAX_H    0x3acUL

#define OFF_PRIV_NUM_CONNS  0x10b8UL
#define OFF_PRIV_CONNS      0x10c0UL

#define OFF_CONN_DEV        0x00UL
#define OFF_CONN_MODES_HEAD 0xb0UL
#define OFF_CONN_TYPE       0x9d0UL
#define OFF_CONN_DISPLAY    0x9e8UL
#define OFF_CONN_OPS_GET_MI 0xaa8UL
#define OFF_CONN_PROP_INFO  0xbe8UL
#define OFF_CONN_MI_BLOB    0xfb8UL

#define DRM_MODE_CONN_DSI   16U
#define MI_MODE_INFO_PROP   10U
#define SDE_MODE_INFO_SIZE  0x3a0UL
#define SDE_KMS_INFO_SIZE   0x400cUL
#define SDE_KMS_INFO_LEN    0x4000UL

#define OFF_PANEL_CUR_MODE  0x5a0UL
#define OFF_PANEL_NUM_TIM   0x5a8UL
#define OFF_PANEL_NUM_MODES 0x5acUL

/* struct dsi_display_mode (0xd8 bytes) */
#define OFF_MODE_H_ACTIVE   0x00UL
#define OFF_MODE_H_FP       0x04UL
#define OFF_MODE_H_BP       0x08UL
#define OFF_MODE_H_PW       0x0cUL
#define OFF_MODE_V_ACTIVE   0x18UL
#define OFF_MODE_V_FP       0x1cUL
#define OFF_MODE_V_BP       0x20UL
#define OFF_MODE_V_PW       0x24UL
#define OFF_MODE_FPS        0x2cUL
#define OFF_MODE_CLK        0x30UL
#define OFF_MODE_MIN_CLK    0x38UL
#define OFF_MODE_MDP_TT     0x40UL
#define OFF_MODE_DSI_TT     0x44UL
#define OFF_MODE_MI_DDIC    0xa0UL
#define OFF_MODE_MI_TIMING  0xa4UL
#define OFF_MODE_MI_SF_FPS  0xa8UL
#define OFF_MODE_MI_MIN_FPS 0xacUL
#define OFF_MODE_PIX_KHZ    0xb0UL
#define OFF_MODE_IDX        0xc8UL
#define OFF_MODE_PRIV       0xd0UL

/* struct dsi_display_mode_priv_info (0x14f0 bytes) */
#define OFF_PRIV_PHY_VAL    0xf48UL
#define OFF_PRIV_PHY_LEN    0xf50UL
#define OFF_PRIV_MDP_TT     0xf60UL
#define OFF_PRIV_MDP_MIN_TT 0xf64UL
#define OFF_PRIV_MDP_MAX_TT 0xf68UL
#define OFF_PRIV_DSI_TT     0xf6cUL
#define OFF_PRIV_CLK        0xf78UL
#define OFF_PRIV_MIN_CLK    0xf80UL

/* Panel-adaptive transfer margin: 7% of frame duration, minimum 350us TE turnaround headroom */
#define TT_MARGIN_PERMILLE  70U
#define TT_MIN_MARGIN_US    350U

#define NUM_OC_TARGETS      3U
#define HAOTIAN_CFG_MAGIC   0x484F4331U /* "HOC1" */

struct haotian_oc_cfg {
    uint32_t magic;
    uint32_t version;
    uint32_t porch_scale;          /* 1 = scale H/V porches (~99.7% VBI), 0 = stock porches */
    uint32_t transfer_time_scale;  /* 1 = 7%/350us panel-adaptive mdp_tt, 0 = stock 7300us */
    uint32_t recalc_min_dsi_clk;   /* 1 = scale min_dsi_clk & recalc dsi_tt, 0 = inherit */
    uint32_t phy_timing_scale;     /* 1 = scale factory DT 14B phy_timing_val, 0 = stock */
};

/* Patchable in-place inside .data by haotian_ko_patcher from state/oc_tuning.conf
 * (zero extra kernel symbols / zero module_param CRC dependencies). */
__attribute__((used))
volatile struct haotian_oc_cfg haotian_oc_cfg = {
    HAOTIAN_CFG_MAGIC,
    1U,
    1U,
    1U,
    1U,
    1U,
};

typedef unsigned long (*kallsyms_lookup_name_t)(const char *name);
typedef void *(*mi_get_disp_feature_t)(void);
typedef int (*dsi_display_get_modes_t)(void *display, void **modes);
typedef int (*sde_connector_fill_modes_t)(void *conn, uint32_t max_w, uint32_t max_h);
typedef int (*sde_connector_get_mode_info_t)(void *conn, void *drm_mode, void *sub_mode, void *mode_info);
typedef void (*sde_kms_info_reset_t)(void *info);
typedef void (*sde_kms_info_add_keystr_t)(void *info, const char *key, const char *val);
typedef void (*sde_kms_info_add_keyint_t)(void *info, const char *key, int64_t val);
typedef int (*msm_property_set_blob_t)(void *prop_info, void *blob_ptr, void *data, size_t len, uint32_t prop_idx);
typedef void *(*vzalloc_t)(unsigned long size);
typedef void (*vfree_t)(const void *addr);

typedef void (*dsi_phy_enable_fn_t)(void *hw, void *cfg);
typedef void (*dsi_phy_commit_fn_t)(void *hw, void *timing);

extern void haotian_phy_enable_tramp(void *hw, void *cfg);
extern void haotian_phy_commit_tramp(void *hw, void *timing);

/* v1.8.3 Static Mode-Table + SM8750 DSI PHY v7.2 1.500G Real-Time Calibration Sync:
 * - Preserves ALL 11 native modes (24/30/40/60/90/120Hz + all LTPO auto/idle/test) untouched at
 *   stock 1286.0M Hz (no shared/unified clock mismatch).
 * - Appends 3 OC tiers (144 / 165 / 185Hz -> 14 total modes, updating both num_timing_nodes
 *   and num_display_modes), cloned cleanly from 120Hz normal (keeping ddic_mode=0, ddic_min_fps=120,
 *   and baseline cell-index):
 *     1. Exact 1:1 linear clock scaling: clk = src_clk * tgt_fps / src_fps
 *     2. Configurable proportional H/V porch scaling (porch_scale, default 1, ~99.7% VBI)
 *     3. Configurable panel-adaptive transfer window (transfer_time_scale, default 1, 7%/350us)
 *        & linear min_dsi_clk + recalculated dsi_tt (recalc_min_dsi_clk, default 1)
 *     4. Configurable factory DT D-PHY timing scaling (phy_timing_scale, default 1)
 * - Fixes Qualcomm SM8750 msm_drm stale phy->cfg.bit_clk_rate bug across the 1.500 Gbps threshold:
 *   hooks only phy->hw.ops.enable & phy->hw.ops.commit_phy_timing (zero PHY power-cycling / zero
 *   clock override) so phy->cfg.bit_clk_rate and GLBL_RESCODE/VREG regs (0x0ec/0x0f4/0x0f8/0x10c)
 *   stay 100% matched to the live DSI bit clock on every >1.5G <-> <=1.5G transition & idle-wake. */
static const uint32_t oc_target_fps[NUM_OC_TARGETS] = {
    144U,
    165U,
    185U,
};

/* Saved state for clean lossless rollback on rmmod */
static kallsyms_lookup_name_t g_kln;
static unsigned char *g_display;
static unsigned char *g_panel;
static unsigned char *g_old_modes;
static unsigned char *g_new_modes;
static uint32_t g_old_count;
static uint32_t g_old_tim_count;
static int g_patched;

static unsigned char *g_phy0;
static dsi_phy_enable_fn_t g_orig_phy_enable;
static dsi_phy_commit_fn_t g_orig_phy_commit;
static int g_phy_hooked;

void haotian_phy_enable_hook(void *hw, void *cfg) {
    if (g_display && cfg) {
        uint64_t live_clk = *(volatile uint64_t *)(g_display + OFF_DISP_CFG_BITCLK);
        if (live_clk >= 100000000ULL && live_clk <= 5000000000ULL) {
            *(uint64_t *)((unsigned char *)cfg + OFF_CFG_BITCLK) = live_clk;
        }
    }
    if (g_orig_phy_enable)
        g_orig_phy_enable(hw, cfg);
}

void haotian_phy_commit_hook(void *hw, void *timing) {
    if (g_orig_phy_commit)
        g_orig_phy_commit(hw, timing);

    if (g_display && g_phy0 && hw) {
        uint64_t live_clk = *(volatile uint64_t *)(g_display + OFF_DISP_CFG_BITCLK);
        if (live_clk >= 100000000ULL && live_clk <= 5000000000ULL) {
            *(uint64_t *)(g_phy0 + OFF_PHY_CFG_BITCLK) = live_clk;
            unsigned char *base = *(unsigned char **)hw;
            if (base && *(volatile uint32_t *)(base + 0x100) == 0x55U) {
                uint32_t vreg0 = (uint32_t)*(uint64_t *)(g_phy0 + OFF_PHY_CFG_VREG0);
                uint32_t vreg1 = (uint32_t)*(uint64_t *)(g_phy0 + OFF_PHY_CFG_VREG1);
                uint32_t r_ec  = 0x88U;
                uint32_t r_10c = 0x00U;
                uint32_t r_f4  = (live_clk > DSI_PHY_V72_1P5G_HZ) ? 0x03U : 0x3cU;
                uint32_t r_f8  = (live_clk > DSI_PHY_V72_1P5G_HZ) ? 0x3cU : 0x38U;
                if (vreg0 != 0U && live_clk <= DSI_PHY_V72_1P5G_HZ) {
                    r_ec  = vreg0;
                    r_10c = (vreg1 != 0U) ? 0x07U : 0x01U;
                }
                *(volatile uint32_t *)(base + 0x10c) = r_10c;
                *(volatile uint32_t *)(base + 0x0ec) = r_ec;
                *(volatile uint32_t *)(base + 0x0f4) = r_f4;
                *(volatile uint32_t *)(base + 0x0f8) = r_f8;
                __asm__ volatile("dsb sy" ::: "memory");
            }
        }
    }
}

__attribute__((noinline))
static int install_phy_v72_sync_hooks(kallsyms_lookup_name_t kln, unsigned char *display) {
    if (!kln || !display)
        return 0;

    uint32_t ctrl_cnt = *(uint32_t *)(display + OFF_DISP_CTRL_CNT);
    if (ctrl_cnt < 1U || ctrl_cnt > 2U)
        return 0;

    unsigned char *phy0 = *(unsigned char **)(display + OFF_DISP_CTRL0_PHY);
    if (!phy0)
        return 0;

    void *expect_en = (void *)kln("dsi_phy_hw_v7_2_enable");
    void *expect_cm = (void *)kln("dsi_phy_hw_v7_2_commit_phy_timing");
    if (!expect_en || !expect_cm) {
        _printk("\x01" "4[haotian_disp_oc] phy_v7_2 sync skipped: symbols not found\n");
        return 0;
    }

    void *phy_lock = (void *)(phy0 + OFF_PHY_LOCK);
    mutex_lock(phy_lock);

    dsi_phy_enable_fn_t cur_en = *(dsi_phy_enable_fn_t *)(phy0 + OFF_PHY_OPS_ENABLE);
    dsi_phy_commit_fn_t cur_cm = *(dsi_phy_commit_fn_t *)(phy0 + OFF_PHY_OPS_COMMIT);
    if ((void *)cur_en != expect_en || (void *)cur_cm != expect_cm) {
        mutex_unlock(phy_lock);
        _printk("\x01" "4[haotian_disp_oc] phy_v7_2 sync skipped: ops mismatch en=%px cm=%px\n",
                (void *)cur_en, (void *)cur_cm);
        return 0;
    }

    g_phy0 = phy0;
    g_orig_phy_enable = cur_en;
    g_orig_phy_commit = cur_cm;
    uint64_t live_clk = *(volatile uint64_t *)(display + OFF_DISP_CFG_BITCLK);
    if (live_clk >= 100000000ULL && live_clk <= 5000000000ULL) {
        *(uint64_t *)(phy0 + OFF_PHY_CFG_BITCLK) = live_clk;
    }
    __asm__ volatile("dsb sy" ::: "memory");

    *(dsi_phy_enable_fn_t *)(phy0 + OFF_PHY_OPS_ENABLE) = haotian_phy_enable_tramp;
    *(dsi_phy_commit_fn_t *)(phy0 + OFF_PHY_OPS_COMMIT) = haotian_phy_commit_tramp;
    __asm__ volatile("dsb sy" ::: "memory");
    g_phy_hooked = 1;

    mutex_unlock(phy_lock);
    _printk("\x01" "6[haotian_disp_oc] phy_v7_2 1.5G sync active (phy0=%px live_clk=%llu)\n",
            phy0, (unsigned long long)live_clk);
    return 1;
}

__attribute__((noinline))
static void uninstall_phy_v72_sync_hooks(void) {
    if (!g_phy_hooked || !g_phy0 || !g_orig_phy_enable || !g_orig_phy_commit)
        return;

    void *phy_lock = (void *)(g_phy0 + OFF_PHY_LOCK);
    mutex_lock(phy_lock);
    if (*(dsi_phy_enable_fn_t *)(g_phy0 + OFF_PHY_OPS_ENABLE) == haotian_phy_enable_tramp)
        *(dsi_phy_enable_fn_t *)(g_phy0 + OFF_PHY_OPS_ENABLE) = g_orig_phy_enable;
    if (*(dsi_phy_commit_fn_t *)(g_phy0 + OFF_PHY_OPS_COMMIT) == haotian_phy_commit_tramp)
        *(dsi_phy_commit_fn_t *)(g_phy0 + OFF_PHY_OPS_COMMIT) = g_orig_phy_commit;
    __asm__ volatile("dsb sy" ::: "memory");
    g_phy_hooked = 0;
    mutex_unlock(phy_lock);
    _printk("\x01" "6[haotian_disp_oc] phy_v7_2 1.5G sync unhooked\n");
}

static unsigned long resolve_kln(void) {
    unsigned char kp[256];
    for (int i = 0; i < 256; i++) kp[i] = 0;

    *(const char **)(kp + 0x30) = "kallsyms_lookup_name";
    if (register_kprobe(kp) < 0)
        return 0;

    unsigned long addr = *(unsigned long *)(kp + 0x28);
    unregister_kprobe(kp);
    return addr;
}

static uint32_t scale_porch_u32(uint32_t val, uint32_t src_fps, uint32_t tgt_fps) {
    if (val == 0U || src_fps == 0U)
        return val;
    uint32_t scaled = (uint32_t)(((uint64_t)val * (uint64_t)tgt_fps + ((uint64_t)src_fps / 2ULL)) /
                                 (uint64_t)src_fps);
    return (scaled == 0U) ? 1U : scaled;
}

static int scale_factory_phy_timings(unsigned char *base_priv, unsigned char *new_priv,
                                     uint64_t src_clk, uint64_t tgt_clk,
                                     uint8_t out_preview[14]) {
    const uint32_t *src_val = *(const uint32_t **)(base_priv + OFF_PRIV_PHY_VAL);
    uint32_t len = *(uint32_t *)(base_priv + OFF_PRIV_PHY_LEN);
    if (!src_val || len != 14U || src_clk == 0ULL || tgt_clk <= src_clk)
        return 0;

    uint32_t *dst_val = (uint32_t *)__kmalloc((size_t)len * sizeof(uint32_t), GFP_KERNEL);
    if (!dst_val)
        return 0;

    for (uint32_t j = 0; j < 14U; j++) {
        uint32_t orig = src_val[j];
        uint32_t v = orig;
        /* SM8750 D-PHY v4/v7.2: scale timing indices 1..8 and 12..13, keep 0 and 9..11 untouched */
        if (((j >= 1U && j <= 8U) || j == 12U || j == 13U) && orig > 0U) {
            uint64_t s = ((uint64_t)orig * tgt_clk + (src_clk / 2ULL)) / src_clk;
            if (s < (uint64_t)orig) s = (uint64_t)orig;
            if (s > 255ULL) s = 255ULL;
            v = (uint32_t)s;
        }
        dst_val[j] = v;
        out_preview[j] = (uint8_t)(v & 0xffU);
    }

    *(uint32_t **)(new_priv + OFF_PRIV_PHY_VAL) = dst_val;
    *(uint32_t *)(new_priv + OFF_PRIV_PHY_LEN) = len;
    return 1;
}

/* Re-probe connector modes and rebuild both mode_info (via sde_connector_fill_modes)
 * and Xiaomi's mi_mode_info blob so HWC/SurfaceFlinger sees exact 1:1 ddic_mode metadata.
 * Caller MUST NOT hold display->display_lock when calling this function! */
__attribute__((noinline))
static void refresh_connector_blobs(kallsyms_lookup_name_t kln, unsigned char *display) {
    if (!kln || !display)
        return;

    sde_connector_fill_modes_t fn_fill = (sde_connector_fill_modes_t)kln("sde_connector_fill_modes");
    sde_connector_get_mode_info_t fn_get_mi = (sde_connector_get_mode_info_t)kln("sde_connector_get_mode_info");
    sde_kms_info_reset_t fn_reset = (sde_kms_info_reset_t)kln("sde_kms_info_reset");
    sde_kms_info_add_keystr_t fn_add_str = (sde_kms_info_add_keystr_t)kln("sde_kms_info_add_keystr");
    sde_kms_info_add_keyint_t fn_add_int = (sde_kms_info_add_keyint_t)kln("sde_kms_info_add_keyint");
    msm_property_set_blob_t fn_set_blob = (msm_property_set_blob_t)kln("msm_property_set_blob");
    vzalloc_t fn_vzalloc = (vzalloc_t)kln("vzalloc");
    vfree_t fn_vfree = (vfree_t)kln("vfree");

    if (!fn_fill || !fn_get_mi || !fn_reset || !fn_add_str || !fn_add_int ||
        !fn_set_blob || !fn_vzalloc || !fn_vfree) {
        _printk("\x01" "4[haotian_disp_oc] blob refresh skipped: missing symbols\n");
        return;
    }

    unsigned char *drm_dev = *(unsigned char **)(display + OFF_DISP_DRM_DEV);
    if (!drm_dev) {
        _printk("\x01" "6[haotian_disp_oc] drm_dev not bound yet, skipping blob refresh\n");
        return;
    }

    unsigned char *priv = *(unsigned char **)(drm_dev + OFF_DRM_DEV_PRIV);
    if (!priv)
        return;

    uint32_t num_conns = *(uint32_t *)(priv + OFF_PRIV_NUM_CONNS);
    if (num_conns > 16U)
        num_conns = 16U;

    unsigned char *c_conn = NULL;
    for (uint32_t i = 0; i < num_conns; i++) {
        unsigned char *cand = *(unsigned char **)(priv + OFF_PRIV_CONNS + (size_t)i * 8U);
        if (cand &&
            *(unsigned char **)(cand + OFF_CONN_DEV) == drm_dev &&
            *(unsigned char **)(cand + OFF_CONN_DISPLAY) == display) {
            c_conn = cand;
            break;
        }
    }

    if (!c_conn) {
        _printk("\x01" "6[haotian_disp_oc] primary DSI connector not registered yet (num=%u)\n", num_conns);
        return;
    }

    void *mc_lock = (void *)(drm_dev + OFF_DRM_MC_MUTEX);
    mutex_lock(mc_lock);

    uint32_t max_w = *(uint32_t *)(drm_dev + OFF_DRM_MC_MAX_W);
    uint32_t max_h = *(uint32_t *)(drm_dev + OFF_DRM_MC_MAX_H);
    int n_probed = fn_fill(c_conn, max_w, max_h);

    if (*(uint32_t *)(c_conn + OFF_CONN_TYPE) != DRM_MODE_CONN_DSI ||
        !*(void **)(c_conn + OFF_CONN_OPS_GET_MI)) {
        mutex_unlock(mc_lock);
        _printk("\x01" "4[haotian_disp_oc] connector not DSI or missing ops (probed=%d)\n", n_probed);
        return;
    }

    unsigned char *info = (unsigned char *)fn_vzalloc(SDE_KMS_INFO_SIZE);
    if (!info) {
        mutex_unlock(mc_lock);
        _printk("\x01" "3[haotian_disp_oc] vzalloc failed for mi_mode_info\n");
        return;
    }

    fn_reset(info);

    unsigned char *head = c_conn + OFF_CONN_MODES_HEAD;
    unsigned char *entry = *(unsigned char **)head;
    uint32_t idx = 0;
    while (entry && entry != head && idx < 32U) {
        unsigned char *drm_mode = entry - 0x40;
        const char *mode_name = (const char *)(entry + 0x10);
        unsigned char mode_info[SDE_MODE_INFO_SIZE];
        for (size_t z = 0; z < SDE_MODE_INFO_SIZE; z++)
            mode_info[z] = 0;

        int mrc = fn_get_mi(c_conn, drm_mode, NULL, mode_info);
        if (mrc == 0) {
            uint32_t ddic_mode = *(uint32_t *)(mode_info + 0x388);
            uint32_t timing_fps = *(uint32_t *)(mode_info + 0x38c);
            uint32_t sf_fps = *(uint32_t *)(mode_info + 0x390);
            uint32_t ddic_min_fps = *(uint32_t *)(mode_info + 0x394);

            fn_add_str(info, "mode_name", mode_name);
            fn_add_int(info, "timing_refresh_rate", (int64_t)timing_fps);
            fn_add_int(info, "ddic_mode", (int64_t)ddic_mode);
            fn_add_int(info, "sf_refresh_rate", (int64_t)sf_fps);
            fn_add_int(info, "ddic_min_refresh_rate", (int64_t)ddic_min_fps);

            _printk("\x01" "6[haotian_disp_oc] mi_mode[%u]: %s timing=%u ddic=%u sf=%u min=%u\n",
                    idx, mode_name, timing_fps, ddic_mode, sf_fps, ddic_min_fps);
        } else {
            _printk("\x01" "4[haotian_disp_oc] get_mode_info failed for %s: %d\n", mode_name, mrc);
        }

        entry = *(unsigned char **)entry;
        idx++;
    }

    uint32_t blob_len = *(uint32_t *)(info + SDE_KMS_INFO_LEN) + 1U;
    int brc = fn_set_blob(c_conn + OFF_CONN_PROP_INFO, c_conn + OFF_CONN_MI_BLOB,
                          info, (size_t)blob_len, MI_MODE_INFO_PROP);
    fn_vfree(info);
    mutex_unlock(mc_lock);

    _printk("\x01" "6[haotian_disp_oc] connector refreshed: probed=%d mi_modes=%u blob_len=%u rc=%d\n",
            n_probed, idx, blob_len, brc);
}

int haotian_oc_init(void) {
    kallsyms_lookup_name_t kln = (kallsyms_lookup_name_t)resolve_kln();
    if (!kln) {
        _printk("\x01" "3[haotian_disp_oc] failed to resolve kallsyms_lookup_name\n");
        return -1;
    }
    g_kln = kln;

    mi_get_disp_feature_t fn_get_df = (mi_get_disp_feature_t)kln("mi_get_disp_feature");
    dsi_display_get_modes_t fn_get_modes = (dsi_display_get_modes_t)kln("dsi_display_get_modes");
    if (!fn_get_df || !fn_get_modes) {
        _printk("\x01" "3[haotian_disp_oc] missing msm_drm symbols df=%px gm=%px\n",
                (void *)fn_get_df, (void *)fn_get_modes);
        return -1;
    }

    unsigned char *df = (unsigned char *)fn_get_df();
    if (!df) {
        _printk("\x01" "3[haotian_disp_oc] mi_get_disp_feature returned NULL\n");
        return -1;
    }

    unsigned char *display = *(unsigned char **)(df + OFF_DF_PRIMARY_DISP);
    if (!display) {
        _printk("\x01" "3[haotian_disp_oc] primary display is NULL\n");
        return -1;
    }

    unsigned char *panel = *(unsigned char **)(display + OFF_DISP_PANEL);
    if (!panel) {
        _printk("\x01" "3[haotian_disp_oc] panel is NULL\n");
        return -1;
    }

    /* Ensure stock modes are parsed from DT if HWC hasn't called get_modes yet */
    if (!*(unsigned char **)(display + OFF_DISP_MODES)) {
        void *tmp_modes = NULL;
        int grc = fn_get_modes(display, &tmp_modes);
        if (grc != 0 || !tmp_modes) {
            _printk("\x01" "3[haotian_disp_oc] dsi_display_get_modes failed: %d\n", grc);
            return -1;
        }
    }

    void *disp_lock = (void *)(display + OFF_DISP_LOCK);
    mutex_lock(disp_lock);

    unsigned char *old_modes = *(unsigned char **)(display + OFF_DISP_MODES);
    uint32_t old_tim_count = *(uint32_t *)(panel + OFF_PANEL_NUM_TIM);
    uint32_t old_count = *(uint32_t *)(panel + OFF_PANEL_NUM_MODES);

    if (!old_modes || old_count == 0U || old_count > 24U) {
        _printk("\x01" "3[haotian_disp_oc] invalid modes=%px count=%u\n", old_modes, old_count);
        mutex_unlock(disp_lock);
        return -1;
    }

    /* Locate baseline 1440x3200@120Hz normal mode and guard against duplicate injection */
    unsigned char *base_120 = NULL;
    for (uint32_t i = 0; i < old_count; i++) {
        unsigned char *m = old_modes + (size_t)i * DSI_MODE_SIZE;
        uint32_t w = *(uint32_t *)(m + OFF_MODE_H_ACTIVE);
        uint32_t h = *(uint32_t *)(m + OFF_MODE_V_ACTIVE);
        uint32_t fps = *(uint32_t *)(m + OFF_MODE_FPS);
        uint32_t ddic = *(uint32_t *)(m + OFF_MODE_MI_DDIC);
        uint64_t clk = *(uint64_t *)(m + OFF_MODE_CLK);

        if (fps > 120U) {
            _printk("\x01" "6[haotian_disp_oc] OC mode %uHz already present, skipping\n", fps);
            mutex_unlock(disp_lock);
            return 0;
        }
        if (w == 1440U && h == 3200U && fps == 120U && ddic == 0U && clk == 1286000000ULL && !base_120) {
            base_120 = m;
        }
    }

    if (!base_120) {
        _printk("\x01" "3[haotian_disp_oc] baseline 1440x3200@120Hz normal (1286M) not found\n");
        mutex_unlock(disp_lock);
        return -1;
    }

    unsigned char *base_priv = *(unsigned char **)(base_120 + OFF_MODE_PRIV);
    if (!base_priv) {
        _printk("\x01" "3[haotian_disp_oc] baseline 120Hz priv_info is NULL\n");
        mutex_unlock(disp_lock);
        return -1;
    }

    uint32_t src_fps = *(uint32_t *)(base_120 + OFF_MODE_FPS);
    uint64_t src_clk = *(uint64_t *)(base_120 + OFF_MODE_CLK);
    uint64_t src_min_clk = *(uint64_t *)(base_priv + OFF_PRIV_MIN_CLK);
    if (src_min_clk == 0ULL)
        src_min_clk = *(uint64_t *)(base_120 + OFF_MODE_MIN_CLK);
    uint32_t src_mdp_tt = *(uint32_t *)(base_priv + OFF_PRIV_MDP_TT);
    if (src_mdp_tt == 0U)
        src_mdp_tt = *(uint32_t *)(base_120 + OFF_MODE_MDP_TT);
    uint32_t src_dsi_tt = *(uint32_t *)(base_priv + OFF_PRIV_DSI_TT);
    if (src_dsi_tt == 0U)
        src_dsi_tt = *(uint32_t *)(base_120 + OFF_MODE_DSI_TT);
    uint32_t src_pix_khz = *(uint32_t *)(base_120 + OFF_MODE_PIX_KHZ);

    uint32_t src_hfp = *(uint32_t *)(base_120 + OFF_MODE_H_FP);
    uint32_t src_hbp = *(uint32_t *)(base_120 + OFF_MODE_H_BP);
    uint32_t src_hpw = *(uint32_t *)(base_120 + OFF_MODE_H_PW);
    uint32_t src_vfp = *(uint32_t *)(base_120 + OFF_MODE_V_FP);
    uint32_t src_vbp = *(uint32_t *)(base_120 + OFF_MODE_V_BP);
    uint32_t src_vpw = *(uint32_t *)(base_120 + OFF_MODE_V_PW);

    /* Append all OC tiers while keeping all native modes (including 24/30/40Hz) untouched */
    uint32_t new_count = old_count + NUM_OC_TARGETS;
    unsigned char *new_modes = (unsigned char *)__kmalloc((size_t)new_count * DSI_MODE_SIZE, GFP_KERNEL_ZERO);
    if (!new_modes) {
        _printk("\x01" "3[haotian_disp_oc] failed to alloc new_modes (%u)\n", new_count);
        mutex_unlock(disp_lock);
        return -12;
    }

    memcpy(new_modes, old_modes, (size_t)old_count * DSI_MODE_SIZE);

    /* Read patchable tuning flags (fallback to all-1 if magic mismatch) */
    uint32_t cfg_porch  = 1U;
    uint32_t cfg_tt     = 1U;
    uint32_t cfg_minclk = 1U;
    uint32_t cfg_phy    = 1U;
    if (haotian_oc_cfg.magic == HAOTIAN_CFG_MAGIC && haotian_oc_cfg.version == 1U) {
        cfg_porch  = haotian_oc_cfg.porch_scale ? 1U : 0U;
        cfg_tt     = haotian_oc_cfg.transfer_time_scale ? 1U : 0U;
        cfg_minclk = haotian_oc_cfg.recalc_min_dsi_clk ? 1U : 0U;
        cfg_phy    = haotian_oc_cfg.phy_timing_scale ? 1U : 0U;
    }

    for (uint32_t k = 0; k < NUM_OC_TARGETS; k++) {
        uint32_t slot = old_count + k;
        uint32_t tgt_fps = oc_target_fps[k];
        unsigned char *dst = new_modes + (size_t)slot * DSI_MODE_SIZE;

        memcpy(dst, base_120, DSI_MODE_SIZE);

        unsigned char *new_priv = (unsigned char *)kmemdup(base_priv, DSI_PRIV_INFO_SIZE, GFP_KERNEL);
        if (!new_priv) {
            _printk("\x01" "3[haotian_disp_oc] failed to dup priv_info for %uHz\n", tgt_fps);
            mutex_unlock(disp_lock);
            return -12;
        }

        /* 1. Exact 1:1 linear DSI link clock scaling from baseline 120Hz */
        uint64_t tgt_clk = (src_clk * (uint64_t)tgt_fps) / (uint64_t)src_fps;

        /* 2. Proportional H/V porch scaling (preserves ~99.7% VBI duration for TE turnaround) */
        uint32_t hfp = cfg_porch ? scale_porch_u32(src_hfp, src_fps, tgt_fps) : src_hfp;
        uint32_t hbp = cfg_porch ? scale_porch_u32(src_hbp, src_fps, tgt_fps) : src_hbp;
        uint32_t hpw = cfg_porch ? scale_porch_u32(src_hpw, src_fps, tgt_fps) : src_hpw;
        uint32_t vfp = cfg_porch ? scale_porch_u32(src_vfp, src_fps, tgt_fps) : src_vfp;
        uint32_t vbp = cfg_porch ? scale_porch_u32(src_vbp, src_fps, tgt_fps) : src_vbp;
        uint32_t vpw = cfg_porch ? scale_porch_u32(src_vpw, src_fps, tgt_fps) : src_vpw;

        *(uint32_t *)(dst + OFF_MODE_H_FP) = hfp;
        *(uint32_t *)(dst + OFF_MODE_H_BP) = hbp;
        *(uint32_t *)(dst + OFF_MODE_H_PW) = hpw;
        *(uint32_t *)(dst + OFF_MODE_V_FP) = vfp;
        *(uint32_t *)(dst + OFF_MODE_V_BP) = vbp;
        *(uint32_t *)(dst + OFF_MODE_V_PW) = vpw;

        /* 3. Panel-adaptive transfer time (7% margin, min 350us), min_dsi_clk, dsi_tt, pixel_clk */
        uint32_t frame_us = 1000000U / tgt_fps;
        uint32_t mdp_tt = src_mdp_tt;
        if (cfg_tt) {
            uint32_t margin_us = (frame_us * TT_MARGIN_PERMILLE + 500U) / 1000U;
            if (margin_us < TT_MIN_MARGIN_US)
                margin_us = TT_MIN_MARGIN_US;
            mdp_tt = (frame_us > margin_us) ? (frame_us - margin_us) : ((frame_us * 85U) / 100U);
            if (src_mdp_tt > 0U && mdp_tt > src_mdp_tt)
                mdp_tt = src_mdp_tt;
        }

        uint64_t min_dsi_clk = src_min_clk;
        if (cfg_minclk && src_min_clk > 0ULL) {
            min_dsi_clk = (src_min_clk * (uint64_t)tgt_fps) / (uint64_t)src_fps;
        }

        uint32_t dsi_tt = src_dsi_tt;
        if (cfg_minclk && min_dsi_clk > 0ULL && tgt_clk > 0ULL) {
            dsi_tt = (uint32_t)(((uint64_t)frame_us * min_dsi_clk) / tgt_clk);
        } else if (cfg_tt && src_dsi_tt > 0U) {
            dsi_tt = (uint32_t)(((uint64_t)src_dsi_tt * (uint64_t)src_fps) / (uint64_t)tgt_fps);
        }
        if (cfg_tt && (dsi_tt == 0U || dsi_tt > mdp_tt))
            dsi_tt = mdp_tt;

        uint32_t pix_khz = (src_pix_khz > 0U)
            ? (uint32_t)(((uint64_t)src_pix_khz * tgt_clk) / src_clk)
            : 0U;

        /* Update mode record: keep inherited ddic_mode=0, ddic_min_fps=120, and baseline mode_idx */
        *(unsigned char **)(dst + OFF_MODE_PRIV) = new_priv;
        *(uint32_t *)(dst + OFF_MODE_FPS) = tgt_fps;
        *(uint64_t *)(dst + OFF_MODE_CLK) = tgt_clk;
        *(uint64_t *)(dst + OFF_MODE_MIN_CLK) = min_dsi_clk;
        *(uint32_t *)(dst + OFF_MODE_MDP_TT) = mdp_tt;
        *(uint32_t *)(dst + OFF_MODE_DSI_TT) = dsi_tt;
        *(uint32_t *)(dst + OFF_MODE_MI_DDIC) = 0U;
        *(uint32_t *)(dst + OFF_MODE_MI_TIMING) = tgt_fps;
        *(uint32_t *)(dst + OFF_MODE_MI_SF_FPS) = tgt_fps;
        if (pix_khz > 0U)
            *(uint32_t *)(dst + OFF_MODE_PIX_KHZ) = pix_khz;

        /* Mirror consistently into priv_info (clamp optional min/max bounds if non-zero) */
        *(uint64_t *)(new_priv + OFF_PRIV_CLK) = tgt_clk;
        *(uint64_t *)(new_priv + OFF_PRIV_MIN_CLK) = min_dsi_clk;
        *(uint32_t *)(new_priv + OFF_PRIV_MDP_TT) = mdp_tt;
        *(uint32_t *)(new_priv + OFF_PRIV_DSI_TT) = dsi_tt;
        if (cfg_tt) {
            uint32_t p_min = *(uint32_t *)(new_priv + OFF_PRIV_MDP_MIN_TT);
            uint32_t p_max = *(uint32_t *)(new_priv + OFF_PRIV_MDP_MAX_TT);
            if (p_min > 0U) {
                uint32_t s_min = (uint32_t)(((uint64_t)p_min * (uint64_t)src_fps) / (uint64_t)tgt_fps);
                *(uint32_t *)(new_priv + OFF_PRIV_MDP_MIN_TT) = (s_min <= mdp_tt) ? s_min : mdp_tt;
            }
            if (p_max > 0U) {
                uint32_t s_max = (uint32_t)(((uint64_t)p_max * (uint64_t)src_fps) / (uint64_t)tgt_fps);
                *(uint32_t *)(new_priv + OFF_PRIV_MDP_MAX_TT) = (s_max <= frame_us) ? s_max : frame_us;
            }
        }

        /* 4. Proportional scaling of Xiaomi's factory DT 14-byte D-PHY timing table */
        uint8_t phy_p[14];
        for (uint32_t z = 0; z < 14U; z++) phy_p[z] = 0U;
        int phy_ok = 0;
        if (cfg_phy) {
            phy_ok = scale_factory_phy_timings(base_priv, new_priv, src_clk, tgt_clk, phy_p);
        } else {
            const uint32_t *src_val = *(const uint32_t **)(base_priv + OFF_PRIV_PHY_VAL);
            uint32_t plen = *(uint32_t *)(base_priv + OFF_PRIV_PHY_LEN);
            if (src_val && plen == 14U) {
                for (uint32_t z = 0; z < 14U; z++) phy_p[z] = (uint8_t)(src_val[z] & 0xffU);
            }
        }

        _printk("\x01" "6[haotian_disp_oc] append[%u]: 1440x3200@%uHz clk=%llu min_clk=%llu tt=(%u,%u) pix=%u H=(%u,%u,%u) V=(%u,%u,%u) ddic_min=%u phy=%s(%02x,%02x..%02x,%02x)\n",
                slot, tgt_fps,
                (unsigned long long)tgt_clk, (unsigned long long)min_dsi_clk,
                mdp_tt, dsi_tt, pix_khz,
                hfp, hbp, hpw, vfp, vbp, vpw,
                *(uint32_t *)(dst + OFF_MODE_MI_MIN_FPS),
                phy_ok ? "scaled" : "base",
                phy_p[1], phy_p[2], phy_p[12], phy_p[13]);
    }

    /* Remap panel->cur_mode cleanly to the same index in new_modes */
    unsigned char *cur_mode = *(unsigned char **)(panel + OFF_PANEL_CUR_MODE);
    if (cur_mode >= old_modes && cur_mode < old_modes + (size_t)old_count * DSI_MODE_SIZE) {
        size_t off = (size_t)(cur_mode - old_modes);
        if ((off % DSI_MODE_SIZE) == 0) {
            *(unsigned char **)(panel + OFF_PANEL_CUR_MODE) = new_modes + off;
        }
    }

    /* Publish expanded mode table (update both num_timing_nodes and num_display_modes) */
    *(unsigned char **)(display + OFF_DISP_MODES) = new_modes;
    *(uint32_t *)(panel + OFF_PANEL_NUM_TIM) = new_count;
    *(uint32_t *)(panel + OFF_PANEL_NUM_MODES) = new_count;

    g_display = display;
    g_panel = panel;
    g_old_modes = old_modes;
    g_new_modes = new_modes;
    g_old_count = old_count;
    g_old_tim_count = old_tim_count;
    g_patched = 1;

    mutex_unlock(disp_lock);

    int phy_sync = install_phy_v72_sync_hooks(kln, display);
    refresh_connector_blobs(kln, display);
    _printk("\x01" "6[haotian_disp_oc] activated v1.8.3: %u->%u modes (144/165/185Hz) cfg=(porch=%u tt=%u minclk=%u phy=%u) phy_1p5g_sync=%d\n",
            old_count, new_count, cfg_porch, cfg_tt, cfg_minclk, cfg_phy, phy_sync);
    return 0;
}

void haotian_oc_exit(void) {
    uninstall_phy_v72_sync_hooks();

    if (!g_patched || !g_display || !g_panel || !g_old_modes) {
        _printk("\x01" "6[haotian_disp_oc] exit (nothing to restore)\n");
        return;
    }

    int restored = 0;
    void *disp_lock = (void *)(g_display + OFF_DISP_LOCK);
    mutex_lock(disp_lock);

    if (*(unsigned char **)(g_display + OFF_DISP_MODES) == g_new_modes) {
        unsigned char *cur_mode = *(unsigned char **)(g_panel + OFF_PANEL_CUR_MODE);
        if (cur_mode >= g_new_modes && cur_mode < g_new_modes + (size_t)g_old_count * DSI_MODE_SIZE) {
            size_t off = (size_t)(cur_mode - g_new_modes);
            if ((off % DSI_MODE_SIZE) == 0) {
                *(unsigned char **)(g_panel + OFF_PANEL_CUR_MODE) = g_old_modes + off;
            }
        }
        *(unsigned char **)(g_display + OFF_DISP_MODES) = g_old_modes;
        *(uint32_t *)(g_panel + OFF_PANEL_NUM_TIM) = g_old_tim_count;
        *(uint32_t *)(g_panel + OFF_PANEL_NUM_MODES) = g_old_count;
        restored = 1;
        _printk("\x01" "6[haotian_disp_oc] restored original %u modes (tim=%u)\n",
                g_old_count, g_old_tim_count);
    }

    g_patched = 0;
    mutex_unlock(disp_lock);

    if (restored)
        refresh_connector_blobs(g_kln, g_display);
}
