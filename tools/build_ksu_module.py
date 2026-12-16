#!/usr/bin/env python3
import argparse, json, os, shutil, subprocess, zipfile
import xml.etree.ElementTree as ET

parser = argparse.ArgumentParser(description="Package haotian_display_oc KernelSU module")
parser.add_argument("--profile", choices=["fullspeed", "unified"], default="fullspeed")
args = parser.parse_args()
PROFILE = args.profile

PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD_DIR = os.path.join(PROJECT_ROOT, "build")
OVERLAY_DIR = os.path.join(PROJECT_ROOT, "overlay")
DIST_DIR = os.path.join(PROJECT_ROOT, "dist")
STAGE = os.path.join(BUILD_DIR, f"haotian_display_oc_pkg_{PROFILE}")
BASE_VER = "v1.2"
VERSION = f"{BASE_VER}-{PROFILE}"
VERSION_CODE = "120"
AUTHOR = "GitHub:MoChara"
UPDATE_JSON = f"https://raw.githubusercontent.com/INDEX1080/haotian_display/main/update_{PROFILE}.json"
ZIP_OUT = os.path.join(DIST_DIR, f"haotian_display_oc_{BASE_VER}_{PROFILE}.zip")

os.makedirs(DIST_DIR, exist_ok=True)
if os.path.exists(STAGE):
    shutil.rmtree(STAGE)

os.makedirs(os.path.join(STAGE, "ko"), exist_ok=True)
os.makedirs(os.path.join(STAGE, "bin"), exist_ok=True)
os.makedirs(os.path.join(STAGE, "state"), exist_ok=True)
os.makedirs(os.path.join(STAGE, "system/product/etc/device_features"), exist_ok=True)
os.makedirs(os.path.join(STAGE, "system/vendor/etc/display"), exist_ok=True)
os.makedirs(os.path.join(STAGE, "odm/etc/touch"), exist_ok=True)
os.makedirs(os.path.join(STAGE, "META-INF/com/google/android"), exist_ok=True)

# 1. Copy compiled KO, per-tier LTPO & touch daemon, and multi-kernel ABI auto-patcher
shutil.copy2(os.path.join(BUILD_DIR, "haotian_disp_oc.ko"), os.path.join(STAGE, "ko/haotian_disp_oc.ko"))
shutil.copy2(os.path.join(BUILD_DIR, "haotian_ltpo_tierd"), os.path.join(STAGE, "bin/haotian_ltpo_tierd"))
shutil.copy2(os.path.join(BUILD_DIR, "haotian_ko_patcher"), os.path.join(STAGE, "bin/haotian_ko_patcher"))

# Default modes: tier LTPO + auto touch report rate (<=144Hz -> 240Hz, 165Hz -> 300Hz) + profile tag
open(os.path.join(STAGE, "state/ltpo_mode"), "w", encoding="utf-8").write("tier\n")
open(os.path.join(STAGE, "state/touch_mode"), "w", encoding="utf-8").write("auto\n")
open(os.path.join(STAGE, "state/oc_profile"), "w", encoding="utf-8").write(f"{PROFILE}\n")

# 2. Patch haotian.xml (add 165, 144, 132, 90 to fpsList, keep smart_fps_value=120 & defaultFps=60)
haotian_xml = open(os.path.join(OVERLAY_DIR, "haotian.xml"), "r", encoding="utf-8").read()
old_fps = """    <integer-array name="fpsList">
        <item>120</item>
        <item>60</item>
    </integer-array>"""
new_fps = """    <integer-array name="fpsList">
        <item>165</item>
        <item>144</item>
        <item>132</item>
        <item>120</item>
        <item>90</item>
        <item>60</item>
    </integer-array>"""
assert old_fps in haotian_xml, "fpsList block not found in haotian.xml!"
patched_haotian = haotian_xml.replace(old_fps, new_fps, 1)
ET.fromstring(patched_haotian)
open(os.path.join(STAGE, "system/product/etc/device_features/haotian.xml"), "w", encoding="utf-8").write(patched_haotian)

# 3. Patch thermallevel_to_fps.xml (level 1-2: 144 -> 165, keep levels 3-10 intact)
therm_xml = open(os.path.join(OVERLAY_DIR, "thermallevel_to_fps.xml"), "r", encoding="utf-8").read()
patched_therm = therm_xml.replace('<ThermalLevelMap level="1" fps="144"/>', '<ThermalLevelMap level="1" fps="165"/>', 1)
patched_therm = patched_therm.replace('<ThermalLevelMap level="2" fps="144"/>', '<ThermalLevelMap level="2" fps="165"/>', 1)
assert 'fps="165"' in patched_therm
ET.fromstring(patched_therm)
open(os.path.join(STAGE, "system/vendor/etc/display/thermallevel_to_fps.xml"), "w", encoding="utf-8").write(patched_therm)

# 4. Patch advanced_sf_offsets.xml: add calibrated 132Hz & 165Hz VSync phase durations
#    Eliminates 165Hz fallback to 60Hz defaults (+1ms/+1ms wakeup collision & HWC/GPU missed frames)
sf_off_xml = open(os.path.join(OVERLAY_DIR, "advanced_sf_offsets.xml"), "r", encoding="utf-8").read()
old_v4_144 = '            <FpsOffsetMap fps="144" SfDurationPercentage="149" AppDuration="10333333"/>'
new_v4_144 = (
    '            <FpsOffsetMap fps="132" SfDurationPercentage="136" AppDuration="11500000"/>\n'
    '            <FpsOffsetMap fps="144" SfDurationPercentage="149" AppDuration="10333333"/>\n'
    '            <FpsOffsetMap fps="165" SfDurationPercentage="149" AppDuration="9000000"/>'
)
assert sf_off_xml.count(old_v4_144) >= 3, "Expected 144Hz entries in advanced_sf_offsets.xml!"
patched_sf_off = sf_off_xml.replace(old_v4_144, new_v4_144)
# Also add 132/165 to Device versions 1-3 for completeness
for old_line, pct in [
    ('            <FpsOffsetMap fps="144" SfDurationPercentage="140"/>', "140"),
    ('            <FpsOffsetMap fps="144" SfDurationPercentage="157"/>', "149"),
]:
    rep = (
        '            <FpsOffsetMap fps="132" SfDurationPercentage="136" AppDuration="11500000"/>\n'
        f'{old_line}\n'
        f'            <FpsOffsetMap fps="165" SfDurationPercentage="{pct}" AppDuration="9000000"/>'
    )
    patched_sf_off = patched_sf_off.replace(old_line, rep)
ET.fromstring(patched_sf_off)
open(os.path.join(STAGE, "system/vendor/etc/display/advanced_sf_offsets.xml"), "w", encoding="utf-8").write(patched_sf_off)

# 5. Patch /odm/etc/touch/dynamicrate.json: disable 68/135Hz dynamic touch downscaling
#    so touchfeature-service stops fighting our per-tier 240Hz/300Hz report rate
dyn_raw = open(os.path.join(OVERLAY_DIR, "dynamicrate.json"), "r", encoding="utf-8").read()
dyn_obj = json.loads(dyn_raw)
dyn_obj["DynamicRate"]["DEFAULT"] = False
dyn_obj["DynamicRate"]["APP"] = ""
patched_dyn = json.dumps(dyn_obj, indent=4, ensure_ascii=False) + "\n"
json.loads(patched_dyn)
open(os.path.join(STAGE, "odm/etc/touch/dynamicrate.json"), "w", encoding="utf-8").write(patched_dyn)

# 6. module.prop
if PROFILE == "unified":
    MOD_NAME = "Xiaomi 15 Pro 132/144/165Hz Display OC (Unified Zero-Stripe)"
    BASE_DESC = "KO 挂载方案解锁 132/144/165Hz（统一高频零灰条版：60/90/120/132/144Hz 及全原生 LTPO 共用 1564.8M 满血 ~146Hz 且锁屏/AOD/日用 0 换频 0 灰条，165Hz 独立 1801.6M ~168Hz；代价为原生 120/60Hz 约 107/50Hz；同机型多内核自动适配、触控 240/300Hz 联动、不刷 dtbo）"
else:
    MOD_NAME = "Xiaomi 15 Pro 132/144/165Hz Display OC (Full-Speed Per-Tier)"
    BASE_DESC = "KO 挂载方案解锁 132/144/165Hz（分档满血版：原生 60/90/120Hz 保持 1286M 真满血 + 超频 132/144/165Hz 预留 +2/+2/+3Hz 余量 134/146/168Hz + ULPS/Clamp 跨 1.5G PHY 实时重校准、同机型多内核自动适配、触控 240/300Hz 联动、不刷 dtbo）"
module_prop = f"""id=haotian_display_oc
name={MOD_NAME}
version={VERSION}
versionCode={VERSION_CODE}
author={AUTHOR}
description={BASE_DESC}[待重启生效]
updateJson={UPDATE_JSON}
"""
open(os.path.join(STAGE, "module.prop"), "w", encoding="utf-8").write(module_prop)

# 7. customize.sh (device verification + install-time multi-kernel ABI pre-adaptation)
customize_sh = r"""#!/system/bin/sh
ui_print "- Xiaomi 15 Pro (haotian) Display OC __VERSION__ by GitHub:MoChara"

DEV="$(getprop ro.product.device 2>/dev/null)"
MDEV="$(getprop ro.product.mod_device 2>/dev/null)"
SDEV="$(getprop ro.product.system.device 2>/dev/null)"
case "$DEV $MDEV $SDEV" in
    *haotian*)
        ui_print "- 设备校验通过: $DEV ($MDEV)"
        ;;
    *)
        abort "! 仅支持 Xiaomi 15 Pro (haotian)，当前设备: $DEV"
        ;;
esac

chmod 0755 "$MODPATH/bin/haotian_ko_patcher" "$MODPATH/bin/haotian_ltpo_tierd" \
           "$MODPATH/post-fs-data.sh" "$MODPATH/service.sh" "$MODPATH/oc_ctl.sh" \
           "$MODPATH/action.sh" "$MODPATH/uninstall.sh" 2>/dev/null || true

mkdir -p "$MODPATH/state"
[ -f "$MODPATH/state/ltpo_mode" ] || echo "tier" > "$MODPATH/state/ltpo_mode"
[ -f "$MODPATH/state/touch_mode" ] || echo "auto" > "$MODPATH/state/touch_mode"
echo "__PROFILE__" > "$MODPATH/state/oc_profile"

KVER="$(uname -r)"
MSM_DRM="/vendor_dlkm/lib/modules/msm_drm.ko"
[ -f "$MSM_DRM" ] || MSM_DRM="/vendor/lib/modules/msm_drm.ko"
KFP="${KVER}|$(stat -c '%s:%Y' "$MSM_DRM" 2>/dev/null || echo none)|$(stat -c '%s:%Y' "$MODPATH/ko/haotian_disp_oc.ko" 2>/dev/null || echo 0)"

ui_print "- 正在为当前内核自动适配 KO ABI: $KVER"
if PATCH_OUT=$("$MODPATH/bin/haotian_ko_patcher" "$MODPATH/ko/haotian_disp_oc.ko" "$MODPATH/state/haotian_disp_oc_patched.ko" 2>&1); then
    echo "$KFP" > "$MODPATH/state/patched.fp"
    echo "$PATCH_OUT" > "$MODPATH/state/patcher.log"
    echo "$PATCH_OUT" | while IFS= read -r line; do
        ui_print "  $line"
    done
    ui_print "- 多内核适配成功，重启后自动生效（后续更换内核亦会在开机时自动重新适配）。"
else
    echo "$PATCH_OUT" > "$MODPATH/state/patcher.log"
    ui_print "! 当前内核/驱动预适配未通过，开机时将再次尝试或安全跳过："
    echo "$PATCH_OUT" | while IFS= read -r line; do
        ui_print "  $line"
    done
fi
""".replace("__VERSION__", VERSION).replace("__PROFILE__", PROFILE)
open(os.path.join(STAGE, "customize.sh"), "w", encoding="utf-8").write(customize_sh)

# 8. post-fs-data.sh (multi-kernel auto-patch + odm dynamicrate bind-mount + health guard)
post_fs_data = r"""#!/system/bin/sh
MODDIR="${0%/*}"
STATE_DIR="$MODDIR/state"
KO_ORIG="$MODDIR/ko/haotian_disp_oc.ko"
KO_PATCHED="$STATE_DIR/haotian_disp_oc_patched.ko"
PATCHER="$MODDIR/bin/haotian_ko_patcher"
LOG_FILE="$STATE_DIR/boot.log"
PROP_FILE="$MODDIR/module.prop"
BASE_DESC="__BASE_DESC__"

mkdir -p "$STATE_DIR"
[ -f "$STATE_DIR/ltpo_mode" ] || echo "tier" > "$STATE_DIR/ltpo_mode"
[ -f "$STATE_DIR/touch_mode" ] || echo "auto" > "$STATE_DIR/touch_mode"
echo "__PROFILE__" > "$STATE_DIR/oc_profile"

log() {
    echo "[$(date '+%Y-%m-%d %H:%M:%S' 2>/dev/null || echo boot)] $*" >> "$LOG_FILE"
    echo "<6>haotian_disp_oc: $*" > /dev/kmsg 2>/dev/null
}

set_desc() {
    sed -i "s#^description=.*#description=${BASE_DESC} [$1]#" "$PROP_FILE" 2>/dev/null
    sync
}

bind_overlay_if_needed() {
    src_a="$1"
    src_b="$2"
    dst="$3"
    ctx="$4"
    marker="$5"
    src=""
    [ -f "$src_a" ] && src="$src_a"
    [ -z "$src" ] && [ -f "$src_b" ] && src="$src_b"
    [ -n "$src" ] && [ -f "$dst" ] || return 0
    grep -q "$marker" "$dst" 2>/dev/null && return 0
    chcon "$ctx" "$src" 2>/dev/null || true
    chmod 0644 "$src" 2>/dev/null || true
    if mount -o bind "$src" "$dst" 2>/dev/null; then
        log "Bind-mounted $dst (fallback overlay)."
    else
        log "WARNING: failed to bind-mount $dst."
    fi
}

if [ -f "$LOG_FILE" ] && [ "$(wc -c < "$LOG_FILE" 2>/dev/null || echo 0)" -gt 65536 ]; then
    tail -n 100 "$LOG_FILE" > "$LOG_FILE.tmp" && mv "$LOG_FILE.tmp" "$LOG_FILE"
fi

KVER="$(uname -r)"
log "=== post-fs-data start (uname=$KVER) ==="

if [ -f "$STATE_DIR/disabled" ]; then
    log "Disabled by user (state/disabled exists), skipping KO load."
    echo "disabled" > "$STATE_DIR/status"
    set_desc "已禁用(下次启动不加载)"
    exit 0
fi

if [ -f "$STATE_DIR/boot_pending" ]; then
    log "WARNING: previous boot did not pass health check! Auto-skipping KO load to prevent bootloop."
    rm -f "$STATE_DIR/boot_pending"
    echo "auto_skipped" > "$STATE_DIR/status"
    set_desc "上次启动健康检查未通过，已自动跳过加载"
    exit 0
fi

# Self-contained bind-mount fallback for XML overlays (protects against disabled/safe-mode metamodule e.g. nomount)
bind_overlay_if_needed \
    "$MODDIR/product/etc/device_features/haotian.xml" \
    "$MODDIR/system/product/etc/device_features/haotian.xml" \
    "/product/etc/device_features/haotian.xml" \
    "u:object_r:system_file:s0" \
    "<item>165</item>"
bind_overlay_if_needed \
    "$MODDIR/vendor/etc/display/advanced_sf_offsets.xml" \
    "$MODDIR/system/vendor/etc/display/advanced_sf_offsets.xml" \
    "/vendor/etc/display/advanced_sf_offsets.xml" \
    "u:object_r:vendor_configs_file:s0" \
    'fps="165"'
bind_overlay_if_needed \
    "$MODDIR/vendor/etc/display/thermallevel_to_fps.xml" \
    "$MODDIR/system/vendor/etc/display/thermallevel_to_fps.xml" \
    "/vendor/etc/display/thermallevel_to_fps.xml" \
    "u:object_r:vendor_configs_file:s0" \
    'fps="165"'

# Ensure /odm/etc/touch/dynamicrate.json disables 68/135Hz downscaling before touchfeature-service starts
TOUCH_MODE="$(cat "$STATE_DIR/touch_mode" 2>/dev/null || echo auto)"
DYN_MOD="$MODDIR/odm/etc/touch/dynamicrate.json"
DYN_SYS="/odm/etc/touch/dynamicrate.json"
if [ "$TOUCH_MODE" != "stock" ] && [ -f "$DYN_MOD" ] && [ -f "$DYN_SYS" ]; then
    if grep -q '"DEFAULT":[[:space:]]*true' "$DYN_SYS" 2>/dev/null; then
        chcon u:object_r:vendor_configs_file:s0 "$DYN_MOD" 2>/dev/null || true
        chmod 0644 "$DYN_MOD" 2>/dev/null || true
        if mount -o bind "$DYN_MOD" "$DYN_SYS" 2>/dev/null; then
            log "Bind-mounted dynamicrate.json (disabled 68/135Hz touch downscaling)."
        else
            log "WARNING: failed to bind-mount dynamicrate.json."
        fi
    fi
fi

WAIT=0
while [ ! -f /sys/class/mi_display/disp-DSI-0/panel_info ] && [ "$WAIT" -lt 25 ]; do
    sleep 0.2
    WAIT=$((WAIT + 1))
done

PANEL_INFO="$(cat /sys/class/mi_display/disp-DSI-0/panel_info 2>/dev/null)"
log "panel_info=$PANEL_INFO"
case "$PANEL_INFO" in
    *o2_42_02_0a*) ;;
    *)
        log "ERROR: panel mismatch ($PANEL_INFO), aborting."
        echo "panel_mismatch" > "$STATE_DIR/status"
        set_desc "面板不匹配，已跳过加载"
        exit 0
        ;;
esac

if [ ! -f "$KO_ORIG" ]; then
    log "ERROR: KO file missing: $KO_ORIG"
    echo "ko_missing" > "$STATE_DIR/status"
    set_desc "KO文件缺失"
    exit 0
fi

# Auto-adapt KO ABI whenever kernel version or msm_drm.ko changes
MSM_DRM="/vendor_dlkm/lib/modules/msm_drm.ko"
[ -f "$MSM_DRM" ] || MSM_DRM="/vendor/lib/modules/msm_drm.ko"
KFP="${KVER}|$(stat -c '%s:%Y' "$MSM_DRM" 2>/dev/null || echo none)|$(stat -c '%s:%Y' "$KO_ORIG" 2>/dev/null || echo 0)"
OLD_FP="$(cat "$STATE_DIR/patched.fp" 2>/dev/null || echo '')"

KO_TO_LOAD="$KO_PATCHED"
if [ "$KFP" != "$OLD_FP" ] || [ ! -f "$KO_PATCHED" ]; then
    log "Kernel/driver changed ($OLD_FP -> $KFP), running haotian_ko_patcher..."
    if [ -x "$PATCHER" ] && PATCH_OUT=$("$PATCHER" "$KO_ORIG" "$KO_PATCHED" 2>&1); then
        echo "$KFP" > "$STATE_DIR/patched.fp"
        echo "$PATCH_OUT" > "$STATE_DIR/patcher.log"
        log "haotian_ko_patcher succeeded for $KVER"
    else
        echo "$PATCH_OUT" > "$STATE_DIR/patcher.log"
        log "ERROR: haotian_ko_patcher failed: $PATCH_OUT"
        echo "patch_failed" > "$STATE_DIR/status"
        set_desc "当前内核/驱动不兼容，已安全跳过(见state/patcher.log)"
        exit 0
    fi
else
    log "Using cached adapted KO for $KVER"
fi

echo "1" > "$STATE_DIR/boot_pending"
sync

LOAD_OUT=""
if LOAD_OUT=$(insmod "$KO_TO_LOAD" 2>&1); then
    log "insmod succeeded ($KO_TO_LOAD)."
    echo "loaded_pending_health" > "$STATE_DIR/status"
    set_desc "KO已加载(等待健康检查)"
elif command -v ksud >/dev/null 2>&1 && LOAD_OUT=$(ksud insmod "$KO_TO_LOAD" 2>&1); then
    log "ksud insmod succeeded ($KO_TO_LOAD)."
    echo "loaded_pending_health" > "$STATE_DIR/status"
    set_desc "KO已加载(等待健康检查)"
else
    log "ERROR: insmod failed: $LOAD_OUT"
    rm -f "$STATE_DIR/boot_pending" "$STATE_DIR/patched.fp"
    echo "load_failed" > "$STATE_DIR/status"
    set_desc "KO加载失败(请查看state/boot.log)"
fi

exit 0
""".replace("__BASE_DESC__", BASE_DESC).replace("__PROFILE__", PROFILE)
open(os.path.join(STAGE, "post-fs-data.sh"), "w", encoding="utf-8").write(post_fs_data)

# 9. service.sh (health check + start zero-poll per-tier LTPO & touch daemon)
service_sh = r"""#!/system/bin/sh
MODDIR="${0%/*}"
STATE_DIR="$MODDIR/state"
LOG_FILE="$STATE_DIR/boot.log"
PROP_FILE="$MODDIR/module.prop"
DAEMON="$MODDIR/bin/haotian_ltpo_tierd"
PID_FILE="$STATE_DIR/ltpo_tierd.pid"
BASE_DESC="__BASE_DESC__"

mkdir -p "$STATE_DIR"
[ -f "$STATE_DIR/ltpo_mode" ] || echo "tier" > "$STATE_DIR/ltpo_mode"
[ -f "$STATE_DIR/touch_mode" ] || echo "auto" > "$STATE_DIR/touch_mode"

log() {
    echo "[$(date '+%Y-%m-%d %H:%M:%S' 2>/dev/null || echo svc)] $*" >> "$LOG_FILE"
}

set_desc() {
    sed -i "s#^description=.*#description=${BASE_DESC} [$1]#" "$PROP_FILE" 2>/dev/null
    sync
}

COUNT=0
while [ "$(getprop sys.boot_completed)" != "1" ] && [ "$COUNT" -lt 120 ]; do
    sleep 1
    COUNT=$((COUNT + 1))
done

if [ "$(getprop sys.boot_completed)" != "1" ]; then
    log "ERROR: sys.boot_completed did not reach 1 within 120s; leaving boot_pending armed."
    exit 1
fi

sleep 5

if lsmod 2>/dev/null | grep -q "^haotian_disp_oc "; then
    SF_PID="$(pidof surfaceflinger 2>/dev/null)"
    RATES="$(dumpsys display 2>/dev/null | grep -m1 'mSupportedRefreshRates=' | sed 's/.*mSupportedRefreshRates=//')"
    if [ -n "$SF_PID" ]; then
        rm -f "$STATE_DIR/boot_pending"
        echo "running" > "$STATE_DIR/status"
        echo "$RATES" > "$STATE_DIR/supported_rates"
        log "Health check PASSED (sf_pid=$SF_PID, rates=$RATES). Cleared boot_pending."

        if [ -x "$DAEMON" ]; then
            for p in $(pidof haotian_ltpo_tierd 2>/dev/null); do
                kill "$p" 2>/dev/null || true
            done
            nohup "$DAEMON" "$STATE_DIR" >/dev/null 2>&1 &
            echo "$!" > "$PID_FILE"
            log "Started haotian_ltpo_tierd (pid=$!, ltpo=$(cat "$STATE_DIR/ltpo_mode" 2>/dev/null), touch=$(cat "$STATE_DIR/touch_mode" 2>/dev/null))"
        fi

        LTPO_MODE="$(cat "$STATE_DIR/ltpo_mode" 2>/dev/null || echo tier)"
        TOUCH_MODE="$(cat "$STATE_DIR/touch_mode" 2>/dev/null || echo auto)"
        set_desc "运行中 | LTPO:${LTPO_MODE} | Touch:${TOUCH_MODE} | 165/144/132/120/90/60Hz"
    else
        log "WARNING: surfaceflinger not running; keeping boot_pending armed."
    fi
else
    CUR_ST="$(cat "$STATE_DIR/status" 2>/dev/null)"
    log "service.sh: KO not loaded (status=$CUR_ST)"
fi

exit 0
""".replace("__BASE_DESC__", BASE_DESC)
open(os.path.join(STAGE, "service.sh"), "w", encoding="utf-8").write(service_sh)

# 10. oc_ctl.sh
oc_ctl = r"""#!/system/bin/sh
MODDIR="${0%/*}"
STATE_DIR="$MODDIR/state"
PROP_FILE="$MODDIR/module.prop"
DAEMON="$MODDIR/bin/haotian_ltpo_tierd"
PATCHER="$MODDIR/bin/haotian_ko_patcher"
BASE_DESC="__BASE_DESC__"

mkdir -p "$STATE_DIR"

set_desc() {
    sed -i "s#^description=.*#description=${BASE_DESC} [$1]#" "$PROP_FILE" 2>/dev/null
    sync
}

notify_daemon() {
    DPID="$(pidof haotian_ltpo_tierd 2>/dev/null | awk '{print $1}')"
    if [ -n "$DPID" ] && kill -0 "$DPID" 2>/dev/null; then
        kill -USR1 "$DPID" 2>/dev/null
        return 0
    fi
    [ -x "$DAEMON" ] && "$DAEMON" "$STATE_DIR" --once
}

show_status() {
    echo "=== Xiaomi 15 Pro Display OC __VERSION__ (by GitHub:MoChara) 状态 ==="
    echo "时钟架构类型: $(cat "$STATE_DIR/oc_profile" 2>/dev/null || echo __PROFILE__)"
    echo "内核版本: $(uname -r)"
    echo "适配指纹: $(cat "$STATE_DIR/patched.fp" 2>/dev/null || echo 未缓存)"
    if lsmod 2>/dev/null | grep -q "^haotian_disp_oc "; then
        echo "KO 加载状态: 已加载 (haotian_disp_oc)"
    else
        echo "KO 加载状态: 未加载"
    fi
    echo "运行状态标记: $(cat "$STATE_DIR/status" 2>/dev/null || echo unknown)"
    if [ -f "$STATE_DIR/disabled" ]; then
        echo "下次启动策略: 禁用 (跳过加载)"
    else
        echo "下次启动策略: 启用 (正常加载)"
    fi
    if [ -f "$STATE_DIR/boot_pending" ]; then
        echo "健康检查标记: pending (若立即重启将触发自动跳过)"
    else
        echo "健康检查标记: normal (已通过/未武装)"
    fi
    LTPO_MODE="$(cat "$STATE_DIR/ltpo_mode" 2>/dev/null || echo tier)"
    LTPO_ACT="$(cat "$STATE_DIR/ltpo_active" 2>/dev/null || echo unknown)"
    TOUCH_MODE="$(cat "$STATE_DIR/touch_mode" 2>/dev/null || echo auto)"
    TOUCH_ACT="$(cat "$STATE_DIR/touch_active" 2>/dev/null || echo unknown)"
    DPID="$(pidof haotian_ltpo_tierd 2>/dev/null | awk '{print $1}')"
    if [ -n "$DPID" ] && kill -0 "$DPID" 2>/dev/null; then
        DSTAT="运行中 (pid=$DPID)"
    else
        DSTAT="未运行"
    fi
    echo "LTPO 分档策略: $LTPO_MODE (tier=超频档关 | hb=仅144/165关,132保LTPO | off=全局关 | on=全局原厂)"
    echo "LTPO 守护进程: $DSTAT | 当前生效: $LTPO_ACT"
    echo "触控采样策略: $TOUCH_MODE (auto=<=144Hz用240,165Hz用300 | 240 | 300 | stock) | 当前生效: $TOUCH_ACT"
    echo "当前系统档位: is_smart_fps=$(settings get system is_smart_fps 2>/dev/null) miui_refresh_rate=$(settings get secure miui_refresh_rate 2>/dev/null) user_refresh_rate=$(settings get secure user_refresh_rate 2>/dev/null)"
    echo "当前物理刷新率: $(cat /sys/class/mi_display/disp-DSI-0/dynamic_fps 2>/dev/null) Hz"
    echo "当前 VSync: $(cat /sys/class/mi_display/disp-DSI-0/hw_vsync_info 2>/dev/null)"
    echo "SF 活动模式: $(dumpsys SurfaceFlinger 2>/dev/null | grep -m1 'activeMode=' | sed 's/^[[:space:]]*//')"
    echo "SF 策略范围: $(dumpsys SurfaceFlinger 2>/dev/null | grep -m1 'displayManagerPolicy=' | sed 's/^[[:space:]]*//')"
}

case "${1:-status}" in
    status)
        show_status
        ;;
    repatch)
        MSM_DRM="/vendor_dlkm/lib/modules/msm_drm.ko"
        [ -f "$MSM_DRM" ] || MSM_DRM="/vendor/lib/modules/msm_drm.ko"
        KFP="$(uname -r)|$(stat -c '%s:%Y' "$MSM_DRM" 2>/dev/null || echo none)|$(stat -c '%s:%Y' "$MODDIR/ko/haotian_disp_oc.ko" 2>/dev/null || echo 0)"
        if "$PATCHER" "$MODDIR/ko/haotian_disp_oc.ko" "$STATE_DIR/haotian_disp_oc_patched.ko"; then
            echo "$KFP" > "$STATE_DIR/patched.fp"
            echo "重新适配完成，重启后生效。"
        else
            echo "重新适配失败！"
            exit 1
        fi
        ;;
    disable)
        touch "$STATE_DIR/disabled"
        rm -f "$STATE_DIR/boot_pending"
        echo "disabled" > "$STATE_DIR/status"
        set_desc "已禁用(下次启动不加载)"
        echo "已设置为【下次启动禁用】，重启后将恢复原厂刷新率档位。"
        ;;
    enable)
        rm -f "$STATE_DIR/disabled" "$STATE_DIR/boot_pending"
        echo "enabled_pending_reboot" > "$STATE_DIR/status"
        set_desc "已启用(重启生效)"
        echo "已设置为【下次启动启用】（并已重置健康检查标记），重启后生效。"
        ;;
    ltpo-tier)
        echo "tier" > "$STATE_DIR/ltpo_mode"
        notify_daemon
        echo "已切换为【分档 LTPO 模式】：超频档位(132/144/165Hz)自动关闭 LTPO，原生档位(60/90/120Hz/智能)保持不变。"
        ;;
    ltpo-hb)
        echo "hb" > "$STATE_DIR/ltpo_mode"
        notify_daemon
        echo "已切换为【省电高频段模式(hb)】：仅 144/165Hz 关闭 LTPO，132Hz 及原生 60/90/120Hz 均保留原厂 1Hz/10Hz LTPO。"
        ;;
    ltpo-off)
        echo "off" > "$STATE_DIR/ltpo_mode"
        notify_daemon
        echo "已切换为【全局关闭 LTPO】。"
        ;;
    ltpo-on)
        echo "on" > "$STATE_DIR/ltpo_mode"
        notify_daemon
        echo "已切换为【全局保持原厂 LTPO】（超频档位也不锁定）。"
        ;;
    touch-auto)
        echo "auto" > "$STATE_DIR/touch_mode"
        notify_daemon
        echo "已切换为【触控采样率分档联动】：144Hz 及以下使用 240Hz，165Hz 使用 300Hz。"
        ;;
    touch-240)
        echo "240" > "$STATE_DIR/touch_mode"
        notify_daemon
        echo "已切换为【全局 240Hz 触控采样率】。"
        ;;
    touch-300)
        echo "300" > "$STATE_DIR/touch_mode"
        notify_daemon
        echo "已切换为【全局 300Hz 触控采样率】。"
        ;;
    touch-stock)
        echo "stock" > "$STATE_DIR/touch_mode"
        notify_daemon
        echo "已切换为【恢复原厂触控动态采样】（重启后恢复 dynamicrate.json）。"
        ;;
    *)
        echo "用法: sh $0 {status|repatch|enable|disable|ltpo-tier|ltpo-hb|ltpo-off|ltpo-on|touch-auto|touch-240|touch-300|touch-stock}"
        exit 1
        ;;
esac
""".replace("__BASE_DESC__", BASE_DESC).replace("__VERSION__", VERSION).replace("__PROFILE__", PROFILE)
open(os.path.join(STAGE, "oc_ctl.sh"), "w", encoding="utf-8").write(oc_ctl)

# 11. action.sh
action_sh = r"""#!/system/bin/sh
MODDIR="${0%/*}"
STATE_DIR="$MODDIR/state"

sh "$MODDIR/oc_ctl.sh" status
echo ""
if [ -f "$STATE_DIR/disabled" ]; then
    sh "$MODDIR/oc_ctl.sh" enable
else
    sh "$MODDIR/oc_ctl.sh" disable
fi
"""
open(os.path.join(STAGE, "action.sh"), "w", encoding="utf-8").write(action_sh)

# 12. uninstall.sh
uninstall_sh = r"""#!/system/bin/sh
MODDIR="${0%/*}"
for p in $(pidof haotian_ltpo_tierd 2>/dev/null); do
    kill "$p" 2>/dev/null || true
done
service call SurfaceFlinger 31117 i32 0 >/dev/null 2>&1 || true
service call SurfaceFlinger 31108 i32 0 >/dev/null 2>&1 || true
setprop persist.vendor.disable_idle_fps false 2>/dev/null || true
rmmod haotian_disp_oc 2>/dev/null || true
"""
open(os.path.join(STAGE, "uninstall.sh"), "w", encoding="utf-8").write(uninstall_sh)

# 13. Standard Magisk/KSU zip installer metadata
open(os.path.join(STAGE, "META-INF/com/google/android/update-binary"), "w", encoding="utf-8").write("""#!/sbin/sh
umask 022
ui_print() { echo "$1"; }
require_new_magisk() { exit 1; }
OUTFD=$2
ZIPFILE=$3
mount /data 2>/dev/null
[ -f /data/adb/magisk/util_functions.sh ] && . /data/adb/magisk/util_functions.sh
install_module
exit 0
""")
open(os.path.join(STAGE, "META-INF/com/google/android/updater-script"), "w", encoding="utf-8").write("#MAGISK\n")

# Verify shell script syntax
for s in ["customize.sh", "post-fs-data.sh", "service.sh", "oc_ctl.sh", "action.sh", "uninstall.sh"]:
    p = os.path.join(STAGE, s)
    os.chmod(p, 0o755)
    subprocess.check_call(["sh", "-n", p])

# Build installable zip with proper Unix permissions
with zipfile.ZipFile(ZIP_OUT, "w", zipfile.ZIP_DEFLATED) as zf:
    for root, dirs, files in os.walk(STAGE):
        for fn in sorted(files):
            full = os.path.join(root, fn)
            rel = os.path.relpath(full, STAGE).replace(os.sep, "/")
            zi = zipfile.ZipInfo(rel)
            is_exec = fn.endswith(".sh") or fn in ("update-binary", "haotian_ltpo_tierd", "haotian_ko_patcher")
            mode = 0o755 if is_exec else 0o644
            zi.external_attr = (0o100000 | mode) << 16
            zi.compress_type = zipfile.ZIP_DEFLATED
            zf.writestr(zi, open(full, "rb").read())

print("PACKAGED OK:", ZIP_OUT, os.path.getsize(ZIP_OUT), "bytes")
