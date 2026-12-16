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

/* Verified offsets on Xiaomi 15 Pro (haotian) OS4.0.3.0 / msm_drm.ko */
#define OFF_DF_PRIMARY_DISP 0x30UL

#define OFF_DISP_DRM_DEV    0x08UL
#define OFF_DISP_LOCK       0x48UL
#define OFF_DISP_CTRL_CNT   0xa0UL
#define OFF_DISP_CTRL0      0xa8UL
#define OFF_DISP_PHY0       0xc0UL
#define OFF_DISP_PANEL        0x108UL
#define OFF_DISP_MODES        0x318UL
#define OFF_DISP_DYN_CLK_PEND 0x340UL
#define OFF_DISP_ULPS_EN      0x4aaUL
#define OFF_DISP_CLAMP_EN     0x4abUL
#define OFF_DISP_PHY_IDLE_OFF 0x4acUL
#define OFF_DISP_CLK_HANDLE   0x510UL

#define OFF_CLK_HANDLE_MNGR   0x50UL
#define OFF_CLK_MNGR_MUTEX    0x20UL
#define OFF_CLK_MNGR_PHY_CFG  0x170UL
#define OFF_CLK_MNGR_PRIV     0x1a8UL

#define OFF_PHY_LOCK         0x20UL
#define OFF_PHY_HW           0x58UL
#define OFF_PHY_OPS_ENABLE   0xa0UL
#define OFF_PHY_OPS_CALC     0xc0UL
#define OFF_PHY_OPS_RESYNC   0xe0UL
#define OFF_PHY_OPS_COMMIT   0xf8UL
#define OFF_PHY_OPS_ULPS_REQ 0x110UL
#define OFF_PHY_CFG          0x190UL
#define OFF_PHY_CFG_CLK      0x138UL
#define OFF_PHY_CFG_RES158   0x158UL
#define OFF_PHY_CFG_RES160   0x160UL
#define OFF_PHY_CFG_TIMING   0x220UL
#define OFF_PHY_TIMING_VALID 0x268UL

#define OFF_HOST_DATA_LANES  0x08UL
#define OFF_HOST_PHY_TYPE    0x38UL

#ifndef HAOTIAN_OC_UNIFIED
#define HAOTIAN_OC_UNIFIED   0
#endif

#define OC_132_CLK           1436800000ULL
#define OC_144_CLK           1564800000ULL
#define OC_165_CLK           1801600000ULL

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

#define OFF_CTRL_TT_VAL     0x7a0UL

#define OFF_PANEL_HOST_CFG  0x4d0UL
#define OFF_PANEL_CUR_MODE  0x5a0UL
#define OFF_PANEL_NUM_TIM   0x5a8UL
#define OFF_PANEL_NUM_MODES 0x5acUL
#define OFF_PANEL_INIT      0x8cdUL

#define OFF_MODE_H_ACTIVE   0x00UL
#define OFF_MODE_V_ACTIVE   0x18UL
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
#define OFF_MODE_FLAGS      0xb8UL
#define OFF_MODE_IDX        0xc8UL
#define OFF_MODE_PRIV       0xd0UL

#define OFF_PRIV_PHY_VAL    0xf48UL
#define OFF_PRIV_PHY_LEN    0xf50UL
#define OFF_PRIV_MDP_TT     0xf60UL
#define OFF_PRIV_DSI_TT     0xf6cUL
#define OFF_PRIV_CLK        0xf78UL
#define OFF_PRIV_MIN_CLK    0xf80UL

typedef unsigned long (*kallsyms_lookup_name_t)(const char *name);
typedef void *(*mi_get_disp_feature_t)(void);
typedef int (*dsi_display_get_modes_t)(void *display, void **modes);
typedef void (*dsi_panel_calc_tt_t)(void *host_cfg, void *mode, uint32_t ctrl_val);
typedef int (*dsi_phy_calc_timing_t)(void *hw, void *mode, void *host_cfg, void *out_timing, uint32_t is_dyn_refresh);
typedef void (*dsi_phy_enable_fn_t)(void *hw, void *cfg);
typedef void (*dsi_phy_resync_fn_t)(void *hw);
typedef void (*dsi_phy_commit_fn_t)(void *hw, void *timing);
typedef int (*dsi_mgr_phy_cfg_fn_t)(void *display, int commit);
typedef int (*dsi_phy_idle_ctrl_fn_t)(void *phy, int enable);
typedef int (*dsi_ctrl_phy_reset_fn_t)(void *ctrl, int enable);
typedef int (*dsi_ctrl_clamp_fn_t)(void *ctrl, int enable, int ulps_enabled);
typedef int (*dsi_phy_clamp_fn_t)(void *phy, int enable);
typedef void (*dsi_phy_ulps_req_fn_t)(void *hw, void *cfg, uint32_t lanes);
typedef int (*sde_connector_fill_modes_t)(void *conn, uint32_t max_w, uint32_t max_h);
typedef int (*sde_connector_get_mode_info_t)(void *conn, void *drm_mode, void *sub_mode, void *mode_info);
typedef void (*sde_kms_info_reset_t)(void *info);
typedef void (*sde_kms_info_add_keystr_t)(void *info, const char *key, const char *val);
typedef void (*sde_kms_info_add_keyint_t)(void *info, const char *key, int64_t val);
typedef int (*msm_property_set_blob_t)(void *prop_info, void *blob_ptr, void *data, size_t len, uint32_t prop_idx);
typedef void *(*vzalloc_t)(unsigned long size);
typedef void (*vfree_t)(const void *addr);

extern void haotian_phy_enable_tramp(void *hw, void *cfg);
extern void haotian_phy_resync_tramp(void *hw);
extern int haotian_phy_configure_tramp(void *display, int commit);

struct oc_target {
    uint32_t replace_fps;
    uint32_t fps;
    uint64_t clk_rate_hz;
    uint32_t dt_mdp_tt_us;
};

/* Dual-profile OC clock architecture with +2/+2/+3Hz headroom + SM8750 PHY v7.2 hooks (v1.7.5):
 * - Profile 0 (fullspeed, HAOTIAN_OC_UNIFIED=0):
 *     All 8 native modes (60/90/120Hz + LTPO auto/idle/test) remain 100% stock 1286.0M (LB<=1.5G)
 *     for exact 1:1 60.16Hz / 120.21Hz; OC tiers run 132@1436.8M (~134Hz), 144@1564.8M (~146Hz,
 *     exact integer-N VCO=3129.6M), 165@1801.6M (~168Hz), with ULPS+Clamp cross-1.5G PHY re-init.
 * - Profile 1 (unified, HAOTIAN_OC_UNIFIED=1):
 *     All 10 non-165Hz modes (60/90/120/132/144Hz + all native LTPO auto/idle/test) share unified
 *     1564.8M (HB>1.5G, exact integer-N VCO=3129.6M, mdp_tt=dsi_tt~5946us, exact TIMING_CTRL_0..13)
 *     -> full-speed ~146Hz daily + ZERO MIPI clock change across 144<->120<->60<->Lock/AOD/Unlock
 *     (eliminates CSOT M9 downward-clock gray stripe completely in daily & AOD use; trade-off:
 *     native 120/60Hz beat-slip to ~107/50Hz). 165Hz runs 1801.6M (~168Hz, same HB>1.5G band). */
static const struct oc_target oc_targets[3] = {
#if HAOTIAN_OC_UNIFIED
    { 40U, 132U, OC_144_CLK, 0U },
    { 30U, 144U, OC_144_CLK, 0U },
    { 24U, 165U, OC_165_CLK, 0U },
#else
    { 40U, 132U, OC_132_CLK, 0U },
    { 30U, 144U, OC_144_CLK, 0U },
    { 24U, 165U, OC_165_CLK, 0U },
#endif
};

/* Saved state for clean rollback on rmmod */
static kallsyms_lookup_name_t g_kln;
static unsigned char *g_display;
static unsigned char *g_panel;
static unsigned char *g_ctrl0;
static unsigned char *g_phy0;
static unsigned char *g_clk_mngr;
static dsi_phy_enable_fn_t g_orig_phy_enable;
static dsi_phy_resync_fn_t g_orig_phy_resync;
static dsi_phy_commit_fn_t g_commit_phy_timing;
static dsi_mgr_phy_cfg_fn_t g_orig_mgr_phy_cfg;
static dsi_phy_idle_ctrl_fn_t g_phy_idle_ctrl;
static dsi_ctrl_phy_reset_fn_t g_ctrl_phy_reset;
static dsi_ctrl_clamp_fn_t g_ctrl_clamp;
static dsi_phy_clamp_fn_t g_phy_clamp;
static dsi_phy_ulps_req_fn_t g_phy_ulps_req;
static volatile uint32_t g_dms_reinit_done;
static int g_phy_is_v72;
static unsigned char *g_old_modes;
static unsigned char *g_new_modes;
static uint32_t g_old_count;
static int g_patched;

/* SM8750 DSI PHY v7.2 switches 4 analog/band registers (0x10c/0xec/0xf4/0xf8) at 1.5 Gbps inside
 * dsi_phy_hw_v7_2_enable() based on cfg->bit_clk_rate_hz (+0x138). Sync cfg->bit_clk_rate_hz here
 * on every PHY enable (Idle PC / screen ON) so Idle PC matches live_clk 100%. */
void haotian_phy_enable_hook(void *hw, void *cfg) {
    unsigned char *panel = g_panel;
    dsi_phy_enable_fn_t orig_en = g_orig_phy_enable;
    if (panel && cfg) {
        unsigned char *cur_mode = *(unsigned char **)(panel + OFF_PANEL_CUR_MODE);
        if (cur_mode) {
            uint64_t live_clk = *(uint64_t *)(cur_mode + OFF_MODE_CLK);
            if (live_clk >= 500000000ULL && live_clk <= 3000000000ULL) {
                uint64_t *cfg_clk = (uint64_t *)((unsigned char *)cfg + OFF_PHY_CFG_CLK);
                uint64_t old_clk = *cfg_clk;
                if (old_clk != live_clk) {
                    *cfg_clk = live_clk;
                    _printk("\x01" "6[haotian_disp_oc] phy_enable sync bit_clk: %llu -> %llu (%s)\n",
                            (unsigned long long)old_clk,
                            (unsigned long long)live_clk,
                            (live_clk > 1500000000ULL) ? "HB>1.5G" : "LB<=1.5G");
                }
            }
        }
    }
    if (orig_en)
        orig_en(hw, cfg);
}

/* Intercepts clk_mngr->phy_configure (dsi_display_mgr_phy_configure) right before dsi_pll_3nm_configure.
 * During live DMS clock changes (dyn_bit_clk_pending != 0), HS clocks are already stopped, the 3nm PLL
 * is already OFF (PHY+0x3c bit0 == 0), esc_clk is ON, and ULPS may already be active (dsi_pre_clkoff_cb).
 * - Same-band switches (LB<->LB: 120<->132; HB<->HB: 144<->165): calibration regs (0x138/13c/1c0..1f4)
 *   and band regs (0x10c/ec/f4/f8) are identical -> NEVER power-cycle PHY (0x1ac); only update bit_clk
 *   and commit TIMING_CTRL_0..13 cleanly while PLL=OFF.
 * - Cross-1.5G switches (LB<->HB: 132<->144): run Qualcomm's exact SM8750 ULPS-safe Idle-PC sequence:
 *   dsi_phy_idle_ctrl(0) -> dsi_ctrl_phy_reset_config(0) -> dsi_phy_idle_ctrl(1) ->
 *   re-assert PHY ULPS (if display->ulps_enabled) -> dsi_ctrl_phy_reset_config(1),
 *   so 0x10c/ec/f4/f8 + 0x138/13c/1c0..1f4 recalibrate cleanly without disturbing lane0/ULPS! */
int haotian_phy_configure_hook(void *disp, int commit) {
    unsigned char *display = g_display;
    unsigned char *panel = g_panel;
    unsigned char *ctrl0 = g_ctrl0;
    unsigned char *phy0 = g_phy0;
    dsi_mgr_phy_cfg_fn_t orig_cfg = g_orig_mgr_phy_cfg;
    dsi_phy_idle_ctrl_fn_t fn_idle = g_phy_idle_ctrl;
    dsi_ctrl_phy_reset_fn_t fn_phy_rst = g_ctrl_phy_reset;
    dsi_ctrl_clamp_fn_t fn_ctrl_clamp = g_ctrl_clamp;
    dsi_phy_clamp_fn_t fn_phy_clamp = g_phy_clamp;
    dsi_phy_ulps_req_fn_t fn_ulps_req = g_phy_ulps_req;
    dsi_phy_commit_fn_t fn_commit = g_commit_phy_timing;

    if (display && panel && phy0 && fn_idle && disp == (void *)display &&
        commit != 0 &&
        *(volatile uint32_t *)(display + OFF_DISP_DYN_CLK_PEND) != 0U &&
        *(volatile uint8_t *)(panel + OFF_PANEL_INIT) != 0U &&
        *(volatile uint8_t *)(display + OFF_DISP_PHY_IDLE_OFF) == 0U &&
        *(volatile uint8_t *)(display + OFF_DISP_CLAMP_EN) == 0U) {
        unsigned char *cur_mode = *(unsigned char **)(panel + OFF_PANEL_CUR_MODE);
        unsigned char *mmio_base = *(unsigned char **)(phy0 + OFF_PHY_HW);
        if (cur_mode && mmio_base) {
            uint64_t live_clk = *(uint64_t *)(cur_mode + OFF_MODE_CLK);
            uint32_t pll_ctrl = *(volatile uint32_t *)(mmio_base + 0x3cUL);
            if (live_clk >= 500000000ULL && live_clk <= 3000000000ULL &&
                (pll_ctrl & 1U) == 0U) {
                unsigned char *cfg = phy0 + OFF_PHY_CFG;
                uint64_t old_clk = *(uint64_t *)(cfg + OFF_PHY_CFG_CLK);
                int old_valid = (old_clk >= 500000000ULL && old_clk <= 3000000000ULL);
                int old_hb = old_valid ? ((old_clk > 1500000000ULL) ? 1 : 0) : -1;
                int new_hb = (live_clk > 1500000000ULL) ? 1 : 0;

                if (old_valid && old_hb == new_hb) {
                    /* Same 1.5Gbps band: avoid PHY 0x1ac power-cycle; commit TIMING_CTRL with PLL=OFF */
                    *(uint64_t *)(cfg + OFF_PHY_CFG_CLK) = live_clk;
                    if (fn_commit && *(volatile uint8_t *)(phy0 + OFF_PHY_TIMING_VALID) != 0U) {
                        void *phy_lock = (void *)(phy0 + OFF_PHY_LOCK);
                        mutex_lock(phy_lock);
                        fn_commit((void *)(phy0 + OFF_PHY_HW), (void *)(phy0 + OFF_PHY_CFG_TIMING));
                        mutex_unlock(phy_lock);
                        g_dms_reinit_done = 1U;
                        __sync_synchronize();
                    }
                    _printk("\x01" "6[haotian_disp_oc] live DMS same-band timing commit (PLL=OFF): %llu->%llu (%s, no PHY reset)\n",
                            (unsigned long long)old_clk,
                            (unsigned long long)live_clk,
                            new_hb ? "HB>1.5G" : "LB<=1.5G");
                } else {
                    /* Crossing 1.5Gbps boundary: Qualcomm-identical Idle-PC ULPS + Clamp PHY re-init:
                     * dsi_phy_idle_ctrl(0) -> set_clamp(1) -> phy_reset_config(0) ->
                     * dsi_phy_idle_ctrl(1) -> ulps_request -> phy_reset_config(1) -> set_clamp(0) */
                    uint8_t ulps_en = *(volatile uint8_t *)(display + OFF_DISP_ULPS_EN);
                    int rc_off = fn_idle((void *)phy0, 0);
                    int did_clamp = 0;
                    int rc_clmp1 = 0;
                    if (rc_off == 0) {
                        if (ctrl0 && fn_ctrl_clamp) {
                            rc_clmp1 |= fn_ctrl_clamp((void *)ctrl0, 1, (int)ulps_en);
                            did_clamp = 1;
                        }
                        if (fn_phy_clamp) {
                            rc_clmp1 |= fn_phy_clamp((void *)phy0, 1);
                            did_clamp = 1;
                        }
                    }
                    int rc_rst0 = (ctrl0 && fn_phy_rst) ? fn_phy_rst((void *)ctrl0, 0) : 0;
                    *(uint64_t *)(cfg + OFF_PHY_CFG_CLK) = live_clk;
                    int rc_on = fn_idle((void *)phy0, 1);
                    int did_ulps = 0;
                    if (rc_on == 0 && ulps_en != 0U && fn_ulps_req) {
                        uint32_t lanes = *(uint32_t *)(panel + OFF_PANEL_HOST_CFG + OFF_HOST_DATA_LANES);
                        uint32_t phy_type = *(uint32_t *)(panel + OFF_PANEL_HOST_CFG + OFF_HOST_PHY_TYPE);
                        if (phy_type != 1U)
                            lanes |= 0x10U;
                        if ((lanes & 0x1fU) == 0U)
                            lanes = 0x1fU;
                        void *phy_lock = (void *)(phy0 + OFF_PHY_LOCK);
                        mutex_lock(phy_lock);
                        fn_ulps_req((void *)(phy0 + OFF_PHY_HW), (void *)cfg, lanes);
                        mutex_unlock(phy_lock);
                        did_ulps = 1;
                    }
                    int rc_rst1 = (ctrl0 && fn_phy_rst) ? fn_phy_rst((void *)ctrl0, 1) : 0;
                    int rc_clmp0 = 0;
                    if (did_clamp) {
                        if (ctrl0 && fn_ctrl_clamp)
                            rc_clmp0 |= fn_ctrl_clamp((void *)ctrl0, 0, (int)ulps_en);
                        if (fn_phy_clamp)
                            rc_clmp0 |= fn_phy_clamp((void *)phy0, 0);
                    }
                    if (rc_off == 0 && rc_on == 0) {
                        g_dms_reinit_done = 1U;
                        __sync_synchronize();
                    }
                    uint32_t rf4  = *(volatile uint32_t *)(mmio_base + 0xf4UL);
                    uint32_t rf8  = *(volatile uint32_t *)(mmio_base + 0xf8UL);
                    uint32_t r10c = *(volatile uint32_t *)(mmio_base + 0x10cUL);
                    uint32_t r138 = *(volatile uint32_t *)(mmio_base + 0x138UL);
                    uint32_t r13c = *(volatile uint32_t *)(mmio_base + 0x13cUL);
                    uint32_t r1c0 = *(volatile uint32_t *)(mmio_base + 0x1c0UL);
                    uint32_t r1c4 = *(volatile uint32_t *)(mmio_base + 0x1c4UL);
                    _printk("\x01" "6[haotian_disp_oc] live DMS PHY re-init (PLL=OFF, ULPS+Clamp): %llu->%llu (%s) rc=(%d,%d) rst=(%d,%d) clmp=(%d,%d) ulps=%u/%d f4=%02x f8=%02x 10c=%02x cal=(%02x,%02x,%02x,%02x)\n",
                            (unsigned long long)old_clk,
                            (unsigned long long)live_clk,
                            new_hb ? "HB>1.5G" : "LB<=1.5G",
                            rc_off, rc_on, rc_rst0, rc_rst1, rc_clmp1, rc_clmp0,
                            (unsigned int)ulps_en, did_ulps,
                            rf4, rf8, r10c, r138, r13c, r1c0, r1c4);
                }
            }
        }
    }

    if (orig_cfg)
        return orig_cfg(disp, commit);
    return 0;
}

/* Fallback sync before toggle_resync_fifo: skipped cleanly when haotian_phy_configure_hook already
 * performed full PLL-off PHY re-initialization (g_dms_reinit_done == 1). */
void haotian_phy_resync_hook(void *hw) {
    unsigned char *display = g_display;
    unsigned char *panel = g_panel;
    unsigned char *phy0 = g_phy0;
    dsi_phy_commit_fn_t commit_fn = g_commit_phy_timing;
    dsi_phy_resync_fn_t orig_resync = g_orig_phy_resync;

    if (g_dms_reinit_done) {
        g_dms_reinit_done = 0U;
        __sync_synchronize();
        if (orig_resync)
            orig_resync(hw);
        return;
    }

    if (display && phy0 && commit_fn && hw == (void *)(phy0 + OFF_PHY_HW) &&
        *(volatile uint32_t *)(display + OFF_DISP_DYN_CLK_PEND) != 0U &&
        *(volatile uint8_t *)(phy0 + OFF_PHY_TIMING_VALID) != 0U) {
        unsigned char *timing = phy0 + OFF_PHY_CFG_TIMING;
        commit_fn(hw, (void *)timing);

        uint64_t live_clk = 0;
        if (panel) {
            unsigned char *cur_mode = *(unsigned char **)(panel + OFF_PANEL_CUR_MODE);
            if (cur_mode)
                live_clk = *(uint64_t *)(cur_mode + OFF_MODE_CLK);
        }

        uint32_t v_10c = 0U, v_ec = 0x88U, v_f4 = 0U, v_f8 = 0U;
        int band_synced = 0;
        if (live_clk >= 500000000ULL && live_clk <= 3000000000ULL) {
            unsigned char *cfg = phy0 + OFF_PHY_CFG;
            *(uint64_t *)(cfg + OFF_PHY_CFG_CLK) = live_clk;
            if (g_phy_is_v72) {
                unsigned char *mmio_base = *(unsigned char **)hw;
                if (mmio_base) {
                    int is_hb = (live_clk > 1500000000ULL);
                    uint64_t res_158 = *(uint64_t *)(cfg + OFF_PHY_CFG_RES158);
                    uint64_t res_160 = *(uint64_t *)(cfg + OFF_PHY_CFG_RES160);
                    v_10c = 0U;
                    v_ec  = 0x88U;
                    v_f4  = is_hb ? 0x03U : 0x3cU;
                    v_f8  = is_hb ? 0x3cU : 0x38U;
                    if (!is_hb && res_158 != 0ULL) {
                        v_ec  = (uint32_t)res_158;
                        v_10c = (res_160 != 0ULL) ? 7U : 1U;
                    }
                    *(volatile uint32_t *)(mmio_base + 0x10cUL) = v_10c;
                    *(volatile uint32_t *)(mmio_base + 0xecUL)  = v_ec;
                    *(volatile uint32_t *)(mmio_base + 0xf4UL)  = v_f4;
                    *(volatile uint32_t *)(mmio_base + 0xf8UL)  = v_f8;
                    __asm__ __volatile__("dsb st" ::: "memory");
                    band_synced = 1;
                }
            }
        }

        const uint8_t *t = (const uint8_t *)(timing + 0x34UL);
        if (band_synced) {
            _printk("\x01" "6[haotian_disp_oc] live DMS fallback sync: clk=%llu (%s) f4=%02x f8=%02x ec=%02x 10c=%02x timing=%02x %02x %02x %02x .. %02x %02x\n",
                    (unsigned long long)live_clk,
                    (live_clk > 1500000000ULL) ? "HB" : "LB",
                    v_f4, v_f8, v_ec, v_10c,
                    t[0], t[1], t[2], t[3], t[12], t[13]);
        } else {
            _printk("\x01" "6[haotian_disp_oc] live DMS commit_phy_timing: clk=%llu timing=%02x %02x %02x %02x .. %02x %02x\n",
                    (unsigned long long)live_clk,
                    t[0], t[1], t[2], t[3], t[12], t[13]);
        }
    }

    if (orig_resync)
        orig_resync(hw);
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
    dsi_panel_calc_tt_t fn_calc_tt = (dsi_panel_calc_tt_t)kln("dsi_panel_calc_dsi_transfer_time");
    if (!fn_get_df || !fn_get_modes || !fn_calc_tt) {
        _printk("\x01" "3[haotian_disp_oc] missing msm_drm symbols df=%px gm=%px tt=%px\n",
                (void *)fn_get_df, (void *)fn_get_modes, (void *)fn_calc_tt);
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
    unsigned char *ctrl0 = *(unsigned char **)(display + OFF_DISP_CTRL0);
    if (!panel || !ctrl0) {
        _printk("\x01" "3[haotian_disp_oc] panel=%px ctrl0=%px invalid\n", panel, ctrl0);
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

    uint32_t ctrl_val = *(uint32_t *)(ctrl0 + OFF_CTRL_TT_VAL);
    void *disp_lock = (void *)(display + OFF_DISP_LOCK);
    mutex_lock(disp_lock);

    unsigned char *old_modes = *(unsigned char **)(display + OFF_DISP_MODES);
    uint32_t old_count = *(uint32_t *)(panel + OFF_PANEL_NUM_MODES);

    if (!old_modes || old_count == 0 || old_count > 24) {
        _printk("\x01" "3[haotian_disp_oc] invalid modes=%px count=%u\n", old_modes, old_count);
        mutex_unlock(disp_lock);
        return -1;
    }

    /* Locate baseline 120Hz normal mode and the 40/30/24Hz slots to replace */
    unsigned char *base_120 = NULL;
    int base_120_slot = -1;
    int target_slots[3] = { -1, -1, -1 };

    for (uint32_t i = 0; i < old_count; i++) {
        unsigned char *m = old_modes + (size_t)i * DSI_MODE_SIZE;
        uint32_t w = *(uint32_t *)(m + OFF_MODE_H_ACTIVE);
        uint32_t h = *(uint32_t *)(m + OFF_MODE_V_ACTIVE);
        uint32_t fps = *(uint32_t *)(m + OFF_MODE_FPS);
        uint32_t idx = *(uint32_t *)(m + OFF_MODE_IDX);
        uint64_t clk = *(uint64_t *)(m + OFF_MODE_CLK);

        if (fps == 132U || fps == 144U || fps == 165U) {
            _printk("\x01" "6[haotian_disp_oc] OC mode %uHz already present, skipping\n", fps);
            mutex_unlock(disp_lock);
            return 0;
        }
        if (w == 1440U && h == 3200U && fps == 120U && idx == 0U && clk == 1286000000ULL) {
            base_120 = m;
            base_120_slot = (int)i;
        }
        if (w == 1440U && h == 3200U) {
            for (uint32_t k = 0; k < 3U; k++) {
                if (fps == oc_targets[k].replace_fps && target_slots[k] < 0) {
                    target_slots[k] = (int)i;
                }
            }
        }
    }

    if (!base_120 || base_120_slot < 0) {
        _printk("\x01" "3[haotian_disp_oc] baseline 1440x3200@120Hz (idx=0, clk=1286M) not found\n");
        mutex_unlock(disp_lock);
        return -1;
    }

    unsigned char *base_priv = *(unsigned char **)(base_120 + OFF_MODE_PRIV);
    if (!base_priv) {
        _printk("\x01" "3[haotian_disp_oc] baseline 120Hz priv_info is NULL\n");
        mutex_unlock(disp_lock);
        return -1;
    }

    /* Count any targets that did not find a 40/30/24Hz slot to replace (normally 0) */
    uint32_t extra = 0;
    for (uint32_t k = 0; k < 3U; k++) {
        if (target_slots[k] < 0) extra++;
    }

    uint32_t new_count = old_count + extra;
    unsigned char *new_modes = (unsigned char *)__kmalloc((size_t)new_count * DSI_MODE_SIZE, GFP_KERNEL_ZERO);
    if (!new_modes) {
        _printk("\x01" "3[haotian_disp_oc] failed to alloc new_modes\n");
        mutex_unlock(disp_lock);
        return -12;
    }

    memcpy(new_modes, old_modes, (size_t)old_count * DSI_MODE_SIZE);

    /* Resolve primary DSI PHY and Qualcomm's in-kernel D-PHY timing calculator */
    uint32_t ctrl_cnt = *(uint32_t *)(display + OFF_DISP_CTRL_CNT);
    unsigned char *phy0 = (ctrl_cnt >= 1U) ? *(unsigned char **)(display + OFF_DISP_PHY0) : NULL;
    dsi_phy_calc_timing_t fn_calc_phy = (dsi_phy_calc_timing_t)kln("dsi_phy_hw_calculate_timing_params");
    int can_calc_phy = 0;
    if (phy0 && fn_calc_phy && *(void **)(phy0 + OFF_PHY_OPS_CALC) == (void *)fn_calc_phy) {
        can_calc_phy = 1;
    }

    uint32_t append_cursor = old_count;

    for (uint32_t k = 0; k < 3U; k++) {
        uint32_t slot;
        uint32_t preserved_idx;
        if (target_slots[k] >= 0) {
            slot = (uint32_t)target_slots[k];
            preserved_idx = *(uint32_t *)(old_modes + (size_t)slot * DSI_MODE_SIZE + OFF_MODE_IDX);
        } else {
            slot = append_cursor++;
            preserved_idx = slot;
        }

        unsigned char *dst = new_modes + (size_t)slot * DSI_MODE_SIZE;
        memcpy(dst, base_120, DSI_MODE_SIZE);

        unsigned char *new_priv = (unsigned char *)kmemdup(base_priv, DSI_PRIV_INFO_SIZE, GFP_KERNEL);
        if (!new_priv) {
            _printk("\x01" "3[haotian_disp_oc] failed to dup priv_info for %uHz\n", oc_targets[k].fps);
            mutex_unlock(disp_lock);
            return -12;
        }

        uint32_t fps = oc_targets[k].fps;
        uint64_t clk = oc_targets[k].clk_rate_hz;
        uint32_t max_frame_us = (1000000U + fps - 1U) / fps;
        uint32_t init_tt = (oc_targets[k].dt_mdp_tt_us <= max_frame_us) ? oc_targets[k].dt_mdp_tt_us : 0U;

        *(unsigned char **)(dst + OFF_MODE_PRIV) = new_priv;
        *(uint32_t *)(dst + OFF_MODE_FPS) = fps;
        *(uint64_t *)(dst + OFF_MODE_CLK) = clk;
        *(uint32_t *)(dst + OFF_MODE_IDX) = preserved_idx;
        *(uint32_t *)(dst + OFF_MODE_MI_DDIC) = 0U;
        *(uint32_t *)(dst + OFF_MODE_MI_TIMING) = fps;
        *(uint32_t *)(dst + OFF_MODE_MI_SF_FPS) = fps;
        *(uint32_t *)(dst + OFF_MODE_MI_MIN_FPS) = fps;

        *(uint64_t *)(new_priv + OFF_PRIV_CLK) = clk;
        *(uint32_t *)(new_priv + OFF_PRIV_MDP_TT) = init_tt;

        /* Let stock msm_drm compute min_clk_rate_hz, mdp_tt=dsi_tt (< 1/fps), pixel_clk_khz */
        fn_calc_tt((void *)(panel + OFF_PANEL_HOST_CFG), (void *)dst, ctrl_val);

        uint32_t mdp_tt = *(uint32_t *)(dst + OFF_MODE_MDP_TT);
        uint32_t dsi_tt = *(uint32_t *)(dst + OFF_MODE_DSI_TT);
        uint64_t min_clk = *(uint64_t *)(dst + OFF_MODE_MIN_CLK);
        uint32_t pix_khz = *(uint32_t *)(dst + OFF_MODE_PIX_KHZ);

        *(uint32_t *)(new_priv + OFF_PRIV_MDP_TT) = mdp_tt;
        *(uint32_t *)(new_priv + OFF_PRIV_DSI_TT) = dsi_tt;
        *(uint64_t *)(new_priv + OFF_PRIV_MIN_CLK) = min_clk;

        /* Compute exact MIPI D-PHY v7.2 timing registers (TIMING_CTRL_0..13) for this OC tier */
        int phy_ok = 0;
        if (can_calc_phy) {
            unsigned char phy_out[0x100];
            for (size_t z = 0; z < sizeof(phy_out); z++) phy_out[z] = 0;
            int prc = fn_calc_phy((void *)(phy0 + OFF_PHY_HW), (void *)dst,
                                  (void *)(panel + OFF_PANEL_HOST_CFG), (void *)phy_out, 1U);
            uint32_t pcnt = *(uint32_t *)(phy_out + 0x44);
            if (prc == 0 && pcnt == 14U) {
                uint32_t *new_phy_val = (uint32_t *)__kmalloc(14U * sizeof(uint32_t), GFP_KERNEL);
                if (new_phy_val) {
                    for (uint32_t j = 0; j < 14U; j++) {
                        new_phy_val[j] = (uint32_t)phy_out[0x34U + j];
                    }
                    *(uint32_t **)(new_priv + OFF_PRIV_PHY_VAL) = new_phy_val;
                    *(uint32_t *)(new_priv + OFF_PRIV_PHY_LEN) = 14U;
                    phy_ok = 1;
                }
            }
        }

        _printk("\x01" "6[haotian_disp_oc] slot[%u] (replaced %uHz, idx=%u): 1440x3200@%uHz clk=%llu min_clk=%llu tt=(%u,%u) pix=%u phy=%s\n",
                slot, oc_targets[k].replace_fps, preserved_idx, fps,
                (unsigned long long)clk, (unsigned long long)min_clk,
                mdp_tt, dsi_tt, pix_khz, phy_ok ? "calc" : "base");
    }

#if HAOTIAN_OC_UNIFIED
    /* Unified HB profile: move all 8 native modes (60/90/120Hz + LTPO auto/idle/test) onto
     * 1564.80 MHz (same exact integer-N HB>1.5G clock as 132/144Hz) with freshly duplicated
     * priv_info, recalculated mdp_tt=dsi_tt (~5946us), and exact Qualcomm TIMING_CTRL_0..13.
     * Result: 144Hz full speed (~146Hz) + ZERO MIPI clock change across 144<->120<->60<->AOD. */
    for (uint32_t i = 0; i < old_count; i++) {
        if ((int)i == target_slots[0] || (int)i == target_slots[1] || (int)i == target_slots[2])
            continue;
        unsigned char *m = new_modes + (size_t)i * DSI_MODE_SIZE;
        unsigned char *orig_priv = *(unsigned char **)(m + OFF_MODE_PRIV);
        if (!orig_priv)
            continue;
        unsigned char *new_priv = (unsigned char *)kmemdup(orig_priv, DSI_PRIV_INFO_SIZE, GFP_KERNEL);
        if (!new_priv) {
            _printk("\x01" "3[haotian_disp_oc] failed to dup native priv_info for slot[%u]\n", i);
            mutex_unlock(disp_lock);
            return -12;
        }
        uint32_t fps = *(uint32_t *)(m + OFF_MODE_FPS);
        uint32_t idx = *(uint32_t *)(m + OFF_MODE_IDX);
        *(unsigned char **)(m + OFF_MODE_PRIV) = new_priv;
        *(uint64_t *)(m + OFF_MODE_CLK) = OC_144_CLK;
        *(uint64_t *)(new_priv + OFF_PRIV_CLK) = OC_144_CLK;
        *(uint32_t *)(new_priv + OFF_PRIV_MDP_TT) = 0U;

        fn_calc_tt((void *)(panel + OFF_PANEL_HOST_CFG), (void *)m, ctrl_val);

        uint32_t mdp_tt = *(uint32_t *)(m + OFF_MODE_MDP_TT);
        uint32_t dsi_tt = *(uint32_t *)(m + OFF_MODE_DSI_TT);
        uint64_t min_clk = *(uint64_t *)(m + OFF_MODE_MIN_CLK);
        uint32_t pix_khz = *(uint32_t *)(m + OFF_MODE_PIX_KHZ);

        *(uint32_t *)(new_priv + OFF_PRIV_MDP_TT) = mdp_tt;
        *(uint32_t *)(new_priv + OFF_PRIV_DSI_TT) = dsi_tt;
        *(uint64_t *)(new_priv + OFF_PRIV_MIN_CLK) = min_clk;

        int phy_ok = 0;
        if (can_calc_phy) {
            unsigned char phy_out[0x100];
            for (size_t z = 0; z < sizeof(phy_out); z++) phy_out[z] = 0;
            int prc = fn_calc_phy((void *)(phy0 + OFF_PHY_HW), (void *)m,
                                  (void *)(panel + OFF_PANEL_HOST_CFG), (void *)phy_out, 1U);
            uint32_t pcnt = *(uint32_t *)(phy_out + 0x44);
            if (prc == 0 && pcnt == 14U) {
                uint32_t *new_phy_val = (uint32_t *)__kmalloc(14U * sizeof(uint32_t), GFP_KERNEL);
                if (new_phy_val) {
                    for (uint32_t j = 0; j < 14U; j++) {
                        new_phy_val[j] = (uint32_t)phy_out[0x34U + j];
                    }
                    *(uint32_t **)(new_priv + OFF_PRIV_PHY_VAL) = new_phy_val;
                    *(uint32_t *)(new_priv + OFF_PRIV_PHY_LEN) = 14U;
                    phy_ok = 1;
                }
            }
        }
        _printk("\x01" "6[haotian_disp_oc] slot[%u] unified native (idx=%u): @%uHz clk=%llu tt=(%u,%u) pix=%u phy=%s\n",
                i, idx, fps, (unsigned long long)OC_144_CLK, mdp_tt, dsi_tt, pix_khz,
                phy_ok ? "calc" : "base");
    }
#else
    /* Full-speed per-tier profile: all 8 native modes (60/90/120Hz + LTPO auto/idle/test) remain
     * 100% stock 1286.0M so 60Hz LTPO and 120Hz LTPO run at exact 1:1 60.0Hz / 120.0Hz panel TE. */
#endif
    unsigned char *cur_mode = *(unsigned char **)(panel + OFF_PANEL_CUR_MODE);
    if (cur_mode >= old_modes && cur_mode < old_modes + (size_t)old_count * DSI_MODE_SIZE) {
        size_t off = (size_t)(cur_mode - old_modes);
        if ((off % DSI_MODE_SIZE) == 0) {
            *(unsigned char **)(panel + OFF_PANEL_CUR_MODE) = new_modes + off;
        }
    }

    *(unsigned char **)(display + OFF_DISP_MODES) = new_modes;
    *(uint32_t *)(panel + OFF_PANEL_NUM_MODES) = new_count;

    g_display = display;
    g_panel = panel;
    g_ctrl0 = ctrl0;
    g_old_modes = old_modes;
    g_new_modes = new_modes;
    g_old_count = old_count;
    g_patched = 1;

    /* Hook phy0->hw.ops.enable and phy0->hw.ops.toggle_resync_fifo, and validate ulps_request */
    if (phy0) {
        void *orig_en = *(void **)(phy0 + OFF_PHY_OPS_ENABLE);
        void *orig_resync = *(void **)(phy0 + OFF_PHY_OPS_RESYNC);
        void *orig_commit = *(void **)(phy0 + OFF_PHY_OPS_COMMIT);
        void *orig_ulps_req = *(void **)(phy0 + OFF_PHY_OPS_ULPS_REQ);

        unsigned long en_v72 = kln("dsi_phy_hw_v7_2_enable");
        unsigned long en_v50 = kln("dsi_phy_hw_v5_0_enable");
        unsigned long en_v40 = kln("dsi_phy_hw_v4_0_enable");
        int en_ok = (orig_en &&
                     ((en_v72 && (unsigned long)orig_en == en_v72) ||
                      (en_v50 && (unsigned long)orig_en == en_v50) ||
                      (en_v40 && (unsigned long)orig_en == en_v40)));

        unsigned long rs_v72 = kln("dsi_phy_hw_v7_2_toggle_resync_fifo");
        unsigned long rs_v50 = kln("dsi_phy_hw_v5_0_toggle_resync_fifo");
        unsigned long rs_v40 = kln("dsi_phy_hw_v4_0_toggle_resync_fifo");
        unsigned long cm_v72 = kln("dsi_phy_hw_v7_2_commit_phy_timing");
        unsigned long cm_v50 = kln("dsi_phy_hw_v5_0_commit_phy_timing");
        unsigned long cm_v40 = kln("dsi_phy_hw_v4_0_commit_phy_timing");
        int rs_ok = (orig_resync && orig_commit &&
                     ((rs_v72 && (unsigned long)orig_resync == rs_v72) ||
                      (rs_v50 && (unsigned long)orig_resync == rs_v50) ||
                      (rs_v40 && (unsigned long)orig_resync == rs_v40)) &&
                     ((cm_v72 && (unsigned long)orig_commit == cm_v72) ||
                      (cm_v50 && (unsigned long)orig_commit == cm_v50) ||
                      (cm_v40 && (unsigned long)orig_commit == cm_v40)));
        int is_v72 = (rs_v72 && (unsigned long)orig_resync == rs_v72) ? 1 : 0;

        unsigned long ur_v72 = kln("dsi_phy_hw_v7_2_ulps_request");
        unsigned long ur_v50 = kln("dsi_phy_hw_v5_0_ulps_request");
        unsigned long ur_v40 = kln("dsi_phy_hw_v4_0_ulps_request");
        int ur_ok = (orig_ulps_req &&
                     ((ur_v72 && (unsigned long)orig_ulps_req == ur_v72) ||
                      (ur_v50 && (unsigned long)orig_ulps_req == ur_v50) ||
                      (ur_v40 && (unsigned long)orig_ulps_req == ur_v40)));

        if (en_ok || rs_ok) {
            void *phy_lock = (void *)(phy0 + OFF_PHY_LOCK);
            mutex_lock(phy_lock);
            g_phy0 = phy0;
            g_phy_is_v72 = is_v72;
            if (ur_ok) {
                g_phy_ulps_req = (dsi_phy_ulps_req_fn_t)orig_ulps_req;
            }
            if (en_ok) {
                g_orig_phy_enable = (dsi_phy_enable_fn_t)orig_en;
                __sync_synchronize();
                *(void **)(phy0 + OFF_PHY_OPS_ENABLE) = (void *)haotian_phy_enable_tramp;
            }
            if (rs_ok) {
                g_orig_phy_resync = (dsi_phy_resync_fn_t)orig_resync;
                g_commit_phy_timing = (dsi_phy_commit_fn_t)orig_commit;
                __sync_synchronize();
                *(void **)(phy0 + OFF_PHY_OPS_RESYNC) = (void *)haotian_phy_resync_tramp;
            }
            __sync_synchronize();
            mutex_unlock(phy_lock);

            _printk("\x01" "6[haotian_disp_oc] hooks active: phy_enable=%s resync(fallback+1.5G_band=%s)=%s ulps_req=%s\n",
                    en_ok ? "on" : "skip", is_v72 ? "v7.2" : "off", rs_ok ? "on" : "skip",
                    ur_ok ? "on" : "skip");
        } else {
            _printk("\x01" "4[haotian_disp_oc] PHY hooks skipped (en=%px resync=%px commit=%px)\n",
                    orig_en, orig_resync, orig_commit);
        }
    }

    unsigned char *clk_handle = *(unsigned char **)(display + OFF_DISP_CLK_HANDLE);
    mutex_unlock(disp_lock);

    /* Hook clk_mngr->phy_configure (+0x170) outside disp_lock under clk_mutex so live DMS
     * re-initializes the SM8750 DSI PHY v7.2 ONLY on cross-1.5G transitions while PLL is OFF
     * (PHY+0x3c bit0 == 0), wrapped in Qualcomm's exact Idle-PC ULPS + Clamp + phy_reset_config
     * sequence; same-band transitions commit TIMING_CTRL with zero PHY reset. Zero boot impact. */
    int phy_cfg_hooked = 0;
    unsigned long sym_phy_rst = kln("dsi_ctrl_phy_reset_config");
    unsigned long sym_ctrl_clamp = kln("dsi_ctrl_set_clamp_state");
    unsigned long sym_phy_clamp = kln("dsi_phy_set_clamp_state");
    if (phy0 && clk_handle) {
        unsigned char *clk_mngr = *(unsigned char **)(clk_handle + OFF_CLK_HANDLE_MNGR);
        unsigned long sym_mgr_cfg = kln("dsi_display_mgr_phy_configure");
        unsigned long sym_idle_ctrl = kln("dsi_phy_idle_ctrl");
        if (clk_mngr && sym_mgr_cfg && sym_idle_ctrl &&
            *(unsigned char **)(clk_mngr + OFF_CLK_MNGR_PRIV) == display) {
            void *clk_lock = (void *)(clk_mngr + OFF_CLK_MNGR_MUTEX);
            mutex_lock(clk_lock);
            void *orig_cfg = *(void **)(clk_mngr + OFF_CLK_MNGR_PHY_CFG);
            if ((unsigned long)orig_cfg == sym_mgr_cfg) {
                g_clk_mngr = clk_mngr;
                g_orig_mgr_phy_cfg = (dsi_mgr_phy_cfg_fn_t)orig_cfg;
                g_phy_idle_ctrl = (dsi_phy_idle_ctrl_fn_t)sym_idle_ctrl;
                g_ctrl_phy_reset = (dsi_ctrl_phy_reset_fn_t)sym_phy_rst;
                g_ctrl_clamp = (dsi_ctrl_clamp_fn_t)sym_ctrl_clamp;
                g_phy_clamp = (dsi_phy_clamp_fn_t)sym_phy_clamp;
                g_dms_reinit_done = 0U;
                __sync_synchronize();
                *(void **)(clk_mngr + OFF_CLK_MNGR_PHY_CFG) = (void *)haotian_phy_configure_tramp;
                __sync_synchronize();
                phy_cfg_hooked = 1;
            }
            mutex_unlock(clk_lock);
        }
    }
    _printk("\x01" "6[haotian_disp_oc] clk_mngr phy_configure hook: %s (phy_rst=%s clamp=%s/%s ulps_req=%s)\n",
            phy_cfg_hooked ? "on (ULPS+Clamp cross-1.5G PHY re-init)" : "skip (resync fallback)",
            g_ctrl_phy_reset ? "on" : "skip",
            g_ctrl_clamp ? "on" : "skip",
            g_phy_clamp ? "on" : "skip",
            g_phy_ulps_req ? "on" : "skip");

    refresh_connector_blobs(kln, display);
#if HAOTIAN_OC_UNIFIED
    _printk("\x01" "6[haotian_disp_oc] activated v1.7.5-unified: unified HB 1564.8M (10 modes 60..144Hz/LTPO, 144@~146Hz zero-stripe) + 165@1801.6M/~168Hz (%u modes)\n",
            new_count);
#else
    _printk("\x01" "6[haotian_disp_oc] activated v1.7.5-fullspeed: per-tier OC +2/+2/+3Hz headroom (native 1286M + 132@1436.8M/~134Hz + 144@1564.8M/~146Hz + 165@1801.6M/~168Hz) + ULPS+Clamp cross-1.5G PHY re-init (%u modes)\n",
            new_count);
#endif
    return 0;
}

void haotian_oc_exit(void) {
    if (!g_patched || !g_display || !g_panel || !g_old_modes) {
        _printk("\x01" "6[haotian_disp_oc] exit (nothing to restore)\n");
        return;
    }

    if (g_clk_mngr && g_orig_mgr_phy_cfg) {
        void *clk_lock = (void *)(g_clk_mngr + OFF_CLK_MNGR_MUTEX);
        mutex_lock(clk_lock);
        if (*(void **)(g_clk_mngr + OFF_CLK_MNGR_PHY_CFG) == (void *)haotian_phy_configure_tramp) {
            *(void **)(g_clk_mngr + OFF_CLK_MNGR_PHY_CFG) = (void *)g_orig_mgr_phy_cfg;
        }
        __sync_synchronize();
        mutex_unlock(clk_lock);
        g_clk_mngr = NULL;
        g_orig_mgr_phy_cfg = NULL;
        g_phy_idle_ctrl = NULL;
        g_ctrl_phy_reset = NULL;
        g_ctrl_clamp = NULL;
        g_phy_clamp = NULL;
        g_dms_reinit_done = 0U;
    }

    int restored = 0;
    void *disp_lock = (void *)(g_display + OFF_DISP_LOCK);
    mutex_lock(disp_lock);

    if (g_phy0 && (g_orig_phy_enable || g_orig_phy_resync)) {
        void *phy_lock = (void *)(g_phy0 + OFF_PHY_LOCK);
        mutex_lock(phy_lock);
        if (g_orig_phy_resync &&
            *(void **)(g_phy0 + OFF_PHY_OPS_RESYNC) == (void *)haotian_phy_resync_tramp) {
            *(void **)(g_phy0 + OFF_PHY_OPS_RESYNC) = (void *)g_orig_phy_resync;
        }
        if (g_orig_phy_enable &&
            *(void **)(g_phy0 + OFF_PHY_OPS_ENABLE) == (void *)haotian_phy_enable_tramp) {
            *(void **)(g_phy0 + OFF_PHY_OPS_ENABLE) = (void *)g_orig_phy_enable;
        }
        __sync_synchronize();
        mutex_unlock(phy_lock);
        g_phy0 = NULL;
        g_phy_is_v72 = 0;
        g_orig_phy_enable = NULL;
        g_orig_phy_resync = NULL;
        g_commit_phy_timing = NULL;
        g_phy_ulps_req = NULL;
    }
    g_ctrl0 = NULL;

    if (*(unsigned char **)(g_display + OFF_DISP_MODES) == g_new_modes) {
        unsigned char *cur_mode = *(unsigned char **)(g_panel + OFF_PANEL_CUR_MODE);
        if (cur_mode >= g_new_modes && cur_mode < g_new_modes + (size_t)g_old_count * DSI_MODE_SIZE) {
            size_t off = (size_t)(cur_mode - g_new_modes);
            if ((off % DSI_MODE_SIZE) == 0) {
                *(unsigned char **)(g_panel + OFF_PANEL_CUR_MODE) = g_old_modes + off;
            }
        }
        *(unsigned char **)(g_display + OFF_DISP_MODES) = g_old_modes;
        *(uint32_t *)(g_panel + OFF_PANEL_NUM_MODES) = g_old_count;
        restored = 1;
        _printk("\x01" "6[haotian_disp_oc] restored original %u modes (including 24/30/40Hz)\n", g_old_count);
    }

    g_patched = 0;
    mutex_unlock(disp_lock);

    if (restored)
        refresh_connector_blobs(g_kln, g_display);
}
