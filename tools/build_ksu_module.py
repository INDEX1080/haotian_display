#!/usr/bin/env python3
import json, os, shutil, subprocess, zipfile
import xml.etree.ElementTree as ET

PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD_DIR = os.path.join(PROJECT_ROOT, "build")
OVERLAY_DIR = os.path.join(PROJECT_ROOT, "overlay")
DIST_DIR = os.path.join(PROJECT_ROOT, "dist")
STAGE = os.path.join(BUILD_DIR, "haotian_display_oc_pkg")
VERSION = "v1.2"
VERSION_CODE = "120"
AUTHOR = "GitHub:MoChara"
UPDATE_JSON = "https://raw.githubusercontent.com/INDEX1080/haotian_display/main/update.json"
ZIP_OUT = os.path.join(DIST_DIR, f"haotian_display_oc_{VERSION}.zip")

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

# Default states: tier LTPO + auto touch (<=144Hz -> 240Hz, >=165Hz -> 300Hz) + HyperOS tp-idle suppression ON + KO tuning defaults
open(os.path.join(STAGE, "state/ltpo_mode"), "w", encoding="utf-8").write("tier\n")
open(os.path.join(STAGE, "state/touch_mode"), "w", encoding="utf-8").write("auto\n")
open(os.path.join(STAGE, "state/mi_tp_idle_off"), "w", encoding="utf-8").write("1\n")
open(os.path.join(STAGE, "state/oc_tuning.conf"), "w", encoding="utf-8").write(
    "porch_scale=1\n"
    "transfer_time_scale=1\n"
    "recalc_min_dsi_clk=1\n"
    "phy_timing_scale=1\n"
)

# 2. Patch haotian.xml (add 185, 165, 144, 90 to fpsList, keep smart_fps_value=120 & defaultFps=60)
haotian_xml = open(os.path.join(OVERLAY_DIR, "haotian.xml"), "r", encoding="utf-8").read()
old_fps = """    <integer-array name="fpsList">
        <item>120</item>
        <item>60</item>
    </integer-array>"""
new_fps = """    <integer-array name="fpsList">
        <item>185</item>
        <item>165</item>
        <item>144</item>
        <item>120</item>
        <item>90</item>
        <item>60</item>
    </integer-array>"""
assert old_fps in haotian_xml, "fpsList block not found in haotian.xml!"
patched_haotian = haotian_xml.replace(old_fps, new_fps, 1)
ET.fromstring(patched_haotian)
open(os.path.join(STAGE, "system/product/etc/device_features/haotian.xml"), "w", encoding="utf-8").write(patched_haotian)

# 3. Patch thermallevel_to_fps.xml (level 1-2: 144 -> 185, keep levels 3-10 intact)
therm_xml = open(os.path.join(OVERLAY_DIR, "thermallevel_to_fps.xml"), "r", encoding="utf-8").read()
patched_therm = therm_xml.replace('<ThermalLevelMap level="1" fps="144"/>', '<ThermalLevelMap level="1" fps="185"/>', 1)
patched_therm = patched_therm.replace('<ThermalLevelMap level="2" fps="144"/>', '<ThermalLevelMap level="2" fps="185"/>', 1)
assert 'fps="185"' in patched_therm
ET.fromstring(patched_therm)
open(os.path.join(STAGE, "system/vendor/etc/display/thermallevel_to_fps.xml"), "w", encoding="utf-8").write(patched_therm)

# 4. Patch advanced_sf_offsets.xml: add calibrated 165Hz & 185Hz VSync phase durations
sf_off_xml = open(os.path.join(OVERLAY_DIR, "advanced_sf_offsets.xml"), "r", encoding="utf-8").read()
old_v4_144 = '            <FpsOffsetMap fps="144" SfDurationPercentage="149" AppDuration="10333333"/>'
new_v4_144 = (
    '            <FpsOffsetMap fps="144" SfDurationPercentage="149" AppDuration="10333333"/>\n'
    '            <FpsOffsetMap fps="165" SfDurationPercentage="149" AppDuration="9000000"/>\n'
    '            <FpsOffsetMap fps="185" SfDurationPercentage="149" AppDuration="8000000"/>'
)
assert sf_off_xml.count(old_v4_144) >= 3, "Expected 144Hz entries in advanced_sf_offsets.xml!"
patched_sf_off = sf_off_xml.replace(old_v4_144, new_v4_144)
for old_line, pct in [
    ('            <FpsOffsetMap fps="144" SfDurationPercentage="140"/>', "140"),
    ('            <FpsOffsetMap fps="144" SfDurationPercentage="157"/>', "149"),
]:
    rep = (
        f'{old_line}\n'
        f'            <FpsOffsetMap fps="165" SfDurationPercentage="{pct}" AppDuration="9000000"/>\n'
        f'            <FpsOffsetMap fps="185" SfDurationPercentage="{pct}" AppDuration="8000000"/>'
    )
    patched_sf_off = patched_sf_off.replace(old_line, rep)
ET.fromstring(patched_sf_off)
open(os.path.join(STAGE, "system/vendor/etc/display/advanced_sf_offsets.xml"), "w", encoding="utf-8").write(patched_sf_off)

# 5. Patch /odm/etc/touch/dynamicrate.json: disable 68/135Hz dynamic touch downscaling
dyn_raw = open(os.path.join(OVERLAY_DIR, "dynamicrate.json"), "r", encoding="utf-8").read()
dyn_obj = json.loads(dyn_raw)
dyn_obj["DynamicRate"]["DEFAULT"] = False
dyn_obj["DynamicRate"]["APP"] = ""
patched_dyn = json.dumps(dyn_obj, indent=4, ensure_ascii=False) + "\n"
json.loads(patched_dyn)
open(os.path.join(STAGE, "odm/etc/touch/dynamicrate.json"), "w", encoding="utf-8").write(patched_dyn)

# 6. module.prop
MOD_NAME = "Xiaomi 15 Pro 144/165/185Hz Display OC"
BASE_DESC = "KO 静态追加方案解锁 144/165/185Hz（完整保留 11 档原生 1286M 与 LTPO、逐档线性时钟、可配 Porch/传输窗口/最小DSI时钟/原厂D-PHY时序调校、SM8750 DSI PHY v7.2 1.500G bit_clk/校准寄存器实时同步彻底消除跨阈值灰条、HyperOS tp-idle 压制、多内核自动适配、触控 240/300Hz 联动、不刷 dtbo）"
module_prop = f"""id=haotian_display_oc
name={MOD_NAME}
version={VERSION}
versionCode={VERSION_CODE}
author={AUTHOR}
description={BASE_DESC}[待重启生效]
updateJson={UPDATE_JSON}
"""
open(os.path.join(STAGE, "module.prop"), "w", encoding="utf-8").write(module_prop)

# 7. customize.sh (device verification + preserve user state + install-time multi-kernel ABI pre-adaptation)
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
OLD_STATE="/data/adb/modules/haotian_display_oc/state"
for sf in ltpo_mode touch_mode mi_tp_idle_off oc_tuning.conf; do
    if [ -f "$OLD_STATE/$sf" ]; then
        cp -f "$OLD_STATE/$sf" "$MODPATH/state/$sf" 2>/dev/null || true
    fi
done
[ -f "$MODPATH/state/ltpo_mode" ] || echo "tier" > "$MODPATH/state/ltpo_mode"
[ -f "$MODPATH/state/touch_mode" ] || echo "auto" > "$MODPATH/state/touch_mode"
[ -f "$MODPATH/state/mi_tp_idle_off" ] || echo "1" > "$MODPATH/state/mi_tp_idle_off"
TCFG="$MODPATH/state/oc_tuning.conf"
[ -f "$TCFG" ] || : > "$TCFG"
for k in porch_scale transfer_time_scale recalc_min_dsi_clk phy_timing_scale; do
    grep -q "^${k}=" "$TCFG" 2>/dev/null || echo "${k}=1" >> "$TCFG"
done

tuning_fp() {
    p="$(grep -m1 '^porch_scale=' "$1" 2>/dev/null | cut -d= -f2 | tr -d ' \r\n')"
    t="$(grep -m1 '^transfer_time_scale=' "$1" 2>/dev/null | cut -d= -f2 | tr -d ' \r\n')"
    m="$(grep -m1 '^recalc_min_dsi_clk=' "$1" 2>/dev/null | cut -d= -f2 | tr -d ' \r\n')"
    y="$(grep -m1 '^phy_timing_scale=' "$1" 2>/dev/null | cut -d= -f2 | tr -d ' \r\n')"
    printf 'p=%s,t=%s,m=%s,y=%s' "${p:-1}" "${t:-1}" "${m:-1}" "${y:-1}"
}

KVER="$(uname -r)"
MSM_DRM="/vendor_dlkm/lib/modules/msm_drm.ko"
[ -f "$MSM_DRM" ] || MSM_DRM="/vendor/lib/modules/msm_drm.ko"
TF="$(tuning_fp "$TCFG")"
KFP="${KVER}|$(stat -c '%s:%Y' "$MSM_DRM" 2>/dev/null || echo none)|$(stat -c '%s:%Y' "$MODPATH/ko/haotian_disp_oc.ko" 2>/dev/null || echo 0)|${TF}"

ui_print "- 正在为当前内核自动适配 KO ABI: $KVER ($TF)"
if PATCH_OUT=$("$MODPATH/bin/haotian_ko_patcher" "$MODPATH/ko/haotian_disp_oc.ko" "$MODPATH/state/haotian_disp_oc_patched.ko" "$TCFG" 2>&1); then
    echo "$KFP" > "$MODPATH/state/patched.fp"
    echo "$TF" > "$MODPATH/state/patched_tuning"
    echo "$PATCH_OUT" > "$MODPATH/state/patcher.log"
    echo "$PATCH_OUT" | while IFS= read -r line; do
        ui_print "  $line"
    done
    ui_print "- 多内核适配成功，重启后自动生效（后续更换内核或修改调校参数均会在开机时自动重新适配）。"
else
    echo "$PATCH_OUT" > "$MODPATH/state/patcher.log"
    ui_print "! 当前内核/驱动预适配未通过，开机时将再次尝试或安全跳过："
    echo "$PATCH_OUT" | while IFS= read -r line; do
        ui_print "  $line"
    done
fi
""".replace("__VERSION__", VERSION)
open(os.path.join(STAGE, "customize.sh"), "w", encoding="utf-8").write(customize_sh)

# 8. post-fs-data.sh (multi-kernel auto-patch + HyperOS tp-idle suppression + bind-mount fallback + health guard)
post_fs_data = r"""#!/system/bin/sh
MODDIR="${0%/*}"
STATE_DIR="$MODDIR/state"
KO_ORIG="$MODDIR/ko/haotian_disp_oc.ko"
KO_PATCHED="$STATE_DIR/haotian_disp_oc_patched.ko"
PATCHER="$MODDIR/bin/haotian_ko_patcher"
TCFG="$STATE_DIR/oc_tuning.conf"
LOG_FILE="$STATE_DIR/boot.log"
PROP_FILE="$MODDIR/module.prop"
BASE_DESC="__BASE_DESC__"

mkdir -p "$STATE_DIR"
[ -f "$STATE_DIR/ltpo_mode" ] || echo "tier" > "$STATE_DIR/ltpo_mode"
[ -f "$STATE_DIR/touch_mode" ] || echo "auto" > "$STATE_DIR/touch_mode"
[ -f "$STATE_DIR/mi_tp_idle_off" ] || echo "1" > "$STATE_DIR/mi_tp_idle_off"
[ -f "$TCFG" ] || : > "$TCFG"
for k in porch_scale transfer_time_scale recalc_min_dsi_clk phy_timing_scale; do
    grep -q "^${k}=" "$TCFG" 2>/dev/null || echo "${k}=1" >> "$TCFG"
done

tuning_fp() {
    p="$(grep -m1 '^porch_scale=' "$1" 2>/dev/null | cut -d= -f2 | tr -d ' \r\n')"
    t="$(grep -m1 '^transfer_time_scale=' "$1" 2>/dev/null | cut -d= -f2 | tr -d ' \r\n')"
    m="$(grep -m1 '^recalc_min_dsi_clk=' "$1" 2>/dev/null | cut -d= -f2 | tr -d ' \r\n')"
    y="$(grep -m1 '^phy_timing_scale=' "$1" 2>/dev/null | cut -d= -f2 | tr -d ' \r\n')"
    printf 'p=%s,t=%s,m=%s,y=%s' "${p:-1}" "${t:-1}" "${m:-1}" "${y:-1}"
}

log() {
    echo "[$(date '+%Y-%m-%d %H:%M:%S' 2>/dev/null || echo boot)] $*" >> "$LOG_FILE"
    echo "<6>haotian_disp_oc: $*" > /dev/kmsg 2>/dev/null
}

set_desc() {
    sed -i "s#^description=.*#description=${BASE_DESC} [$1]#" "$PROP_FILE" 2>/dev/null
    sync
}

find_resetprop() {
    for rp in /data/adb/ksu/bin/resetprop /data/adb/ap/bin/resetprop /data/adb/magisk/resetprop "$(command -v resetprop 2>/dev/null)"; do
        if [ -n "$rp" ] && [ -x "$rp" ]; then
            printf '%s' "$rp"
            return 0
        fi
    done
    return 1
}

apply_mi_tp_idle_off() {
    [ "$(tr -d ' \r\n' < "$STATE_DIR/mi_tp_idle_off" 2>/dev/null)" = "1" ] || return 0
    RP="$(find_resetprop)" || {
        log "mi_tp_idle_off: resetprop not found, skipped."
        return 0
    }
    BK="$STATE_DIR/mi_tp_idle_backup"
    PROPS="ro.surface_flinger.use_content_detection_for_refresh_rate ro.vendor.display.touch.idle.enable ro.vendor.mi_sf.enable_tp_idle_automode ro.vendor.display.uiservice_tpidle.enable ro.vendor.mi_sf.dynamic_skip_override_refresh_rate"
    if [ ! -f "$BK" ]; then
        : > "$BK"
        for k in $PROPS; do
            printf '%s=%s\n' "$k" "$(getprop "$k" 2>/dev/null)" >> "$BK"
        done
    fi
    for k in $PROPS; do
        "$RP" -n "$k" false 2>/dev/null || true
    done
    log "Applied HyperOS tp-idle suppression (5 non-persistent resetprops)."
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
log "=== post-fs-data start (__VERSION__, uname=$KVER) ==="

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

# Suppress HyperOS unsolicited 110ms tp-idle auto-drop (non-persistent; disables cleanly on reboot)
apply_mi_tp_idle_off

# Self-contained bind-mount fallback for XML overlays
bind_overlay_if_needed \
    "$MODDIR/product/etc/device_features/haotian.xml" \
    "$MODDIR/system/product/etc/device_features/haotian.xml" \
    "/product/etc/device_features/haotian.xml" \
    "u:object_r:system_file:s0" \
    "<item>185</item>"
bind_overlay_if_needed \
    "$MODDIR/vendor/etc/display/advanced_sf_offsets.xml" \
    "$MODDIR/system/vendor/etc/display/advanced_sf_offsets.xml" \
    "/vendor/etc/display/advanced_sf_offsets.xml" \
    "u:object_r:vendor_configs_file:s0" \
    'fps="185"'
bind_overlay_if_needed \
    "$MODDIR/vendor/etc/display/thermallevel_to_fps.xml" \
    "$MODDIR/system/vendor/etc/display/thermallevel_to_fps.xml" \
    "/vendor/etc/display/thermallevel_to_fps.xml" \
    "u:object_r:vendor_configs_file:s0" \
    'fps="185"'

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

# Auto-adapt KO ABI & tuning whenever kernel, msm_drm.ko, KO binary, or oc_tuning.conf changes
MSM_DRM="/vendor_dlkm/lib/modules/msm_drm.ko"
[ -f "$MSM_DRM" ] || MSM_DRM="/vendor/lib/modules/msm_drm.ko"
TF="$(tuning_fp "$TCFG")"
KFP="${KVER}|$(stat -c '%s:%Y' "$MSM_DRM" 2>/dev/null || echo none)|$(stat -c '%s:%Y' "$KO_ORIG" 2>/dev/null || echo 0)|${TF}"
OLD_FP="$(cat "$STATE_DIR/patched.fp" 2>/dev/null || echo '')"

KO_TO_LOAD="$KO_PATCHED"
if [ "$KFP" != "$OLD_FP" ] || [ ! -f "$KO_PATCHED" ]; then
    log "Kernel/driver/tuning changed ($OLD_FP -> $KFP), running haotian_ko_patcher..."
    if [ -x "$PATCHER" ] && PATCH_OUT=$("$PATCHER" "$KO_ORIG" "$KO_PATCHED" "$TCFG" 2>&1); then
        echo "$KFP" > "$STATE_DIR/patched.fp"
        echo "$TF" > "$STATE_DIR/patched_tuning"
        echo "$PATCH_OUT" > "$STATE_DIR/patcher.log"
        log "haotian_ko_patcher succeeded for $KVER ($TF)"
    else
        echo "$PATCH_OUT" > "$STATE_DIR/patcher.log"
        log "ERROR: haotian_ko_patcher failed: $PATCH_OUT"
        echo "patch_failed" > "$STATE_DIR/status"
        set_desc "当前内核/驱动不兼容，已安全跳过(见state/patcher.log)"
        exit 0
    fi
else
    log "Using cached adapted KO for $KVER ($TF)"
fi

echo "1" > "$STATE_DIR/boot_pending"
sync

LOAD_OUT=""
if LOAD_OUT=$(insmod "$KO_TO_LOAD" 2>&1); then
    log "insmod succeeded ($KO_TO_LOAD, $TF)."
    echo "$TF" > "$STATE_DIR/live_tuning"
    echo "loaded_pending_health" > "$STATE_DIR/status"
    set_desc "KO已加载(等待健康检查)"
elif command -v ksud >/dev/null 2>&1 && LOAD_OUT=$(ksud insmod "$KO_TO_LOAD" 2>&1); then
    log "ksud insmod succeeded ($KO_TO_LOAD, $TF)."
    echo "$TF" > "$STATE_DIR/live_tuning"
    echo "loaded_pending_health" > "$STATE_DIR/status"
    set_desc "KO已加载(等待健康检查)"
else
    log "ERROR: insmod failed: $LOAD_OUT"
    rm -f "$STATE_DIR/boot_pending" "$STATE_DIR/patched.fp"
    echo "load_failed" > "$STATE_DIR/status"
    set_desc "KO加载失败(请查看state/boot.log)"
fi

exit 0
""".replace("__BASE_DESC__", BASE_DESC).replace("__VERSION__", VERSION)
open(os.path.join(STAGE, "post-fs-data.sh"), "w", encoding="utf-8").write(post_fs_data)

# 9. service.sh (health check + record live_tuning + start zero-poll per-tier LTPO & touch daemon)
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
[ -f "$STATE_DIR/mi_tp_idle_off" ] || echo "1" > "$STATE_DIR/mi_tp_idle_off"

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

        DM_CFG="$(dmesg 2>/dev/null | grep '\[haotian_disp_oc\] activated' | tail -n 1 | sed -n 's/.*cfg=(porch=\([01]\) tt=\([01]\) minclk=\([01]\) phy=\([01]\)).*/p=\1,t=\2,m=\3,y=\4/p')"
        if [ -n "$DM_CFG" ]; then
            echo "$DM_CFG" > "$STATE_DIR/live_tuning"
        elif [ ! -f "$STATE_DIR/live_tuning" ] && [ -f "$STATE_DIR/patched_tuning" ]; then
            cp -f "$STATE_DIR/patched_tuning" "$STATE_DIR/live_tuning" 2>/dev/null || true
        fi

        log "Health check PASSED (sf_pid=$SF_PID, live_tuning=$(cat "$STATE_DIR/live_tuning" 2>/dev/null), rates=$RATES). Cleared boot_pending."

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
        TP_OFF="$(tr -d ' \r\n' < "$STATE_DIR/mi_tp_idle_off" 2>/dev/null || echo 1)"
        set_desc "运行中 | LTPO:${LTPO_MODE} | Touch:${TOUCH_MODE} | tpIdleOff:${TP_OFF} | 185/165/144/120/90/60Hz"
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
TCFG="$STATE_DIR/oc_tuning.conf"
BASE_DESC="__BASE_DESC__"

mkdir -p "$STATE_DIR"

ensure_tuning_conf() {
    [ -f "$TCFG" ] || : > "$TCFG"
    for k in porch_scale transfer_time_scale recalc_min_dsi_clk phy_timing_scale; do
        grep -q "^${k}=" "$TCFG" 2>/dev/null || echo "${k}=1" >> "$TCFG"
    done
}

get_cfg_val() {
    ensure_tuning_conf
    v="$(grep -m1 "^${1}=" "$TCFG" 2>/dev/null | cut -d= -f2 | tr -d ' \r\n')"
    [ "$v" = "0" ] && echo "0" || echo "1"
}

tuning_fp() {
    ensure_tuning_conf
    printf 'p=%s,t=%s,m=%s,y=%s' \
        "$(get_cfg_val porch_scale)" \
        "$(get_cfg_val transfer_time_scale)" \
        "$(get_cfg_val recalc_min_dsi_clk)" \
        "$(get_cfg_val phy_timing_scale)"
}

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

do_repatch() {
    ensure_tuning_conf
    MSM_DRM="/vendor_dlkm/lib/modules/msm_drm.ko"
    [ -f "$MSM_DRM" ] || MSM_DRM="/vendor/lib/modules/msm_drm.ko"
    TF="$(tuning_fp)"
    KFP="$(uname -r)|$(stat -c '%s:%Y' "$MSM_DRM" 2>/dev/null || echo none)|$(stat -c '%s:%Y' "$MODDIR/ko/haotian_disp_oc.ko" 2>/dev/null || echo 0)|${TF}"
    if "$PATCHER" "$MODDIR/ko/haotian_disp_oc.ko" "$STATE_DIR/haotian_disp_oc_patched.ko" "$TCFG"; then
        echo "$KFP" > "$STATE_DIR/patched.fp"
        echo "$TF" > "$STATE_DIR/patched_tuning"
        return 0
    fi
    return 1
}

read_live_tuning() {
    if lsmod 2>/dev/null | grep -q "^haotian_disp_oc "; then
        DM_CFG="$(dmesg 2>/dev/null | grep '\[haotian_disp_oc\] activated' | tail -n 1 | sed -n 's/.*cfg=(porch=\([01]\) tt=\([01]\) minclk=\([01]\) phy=\([01]\)).*/p=\1,t=\2,m=\3,y=\4/p')"
        if [ -n "$DM_CFG" ]; then
            printf '%s' "$DM_CFG"
            return 0
        fi
        if [ -f "$STATE_DIR/live_tuning" ]; then
            tr -d ' \r\n' < "$STATE_DIR/live_tuning" 2>/dev/null
            return 0
        fi
        printf 'p=1,t=1,m=1,y=1'
        return 0
    fi
    printf ''
}

emit_tuning_get() {
    ensure_tuning_conf
    KO_LOADED=0
    lsmod 2>/dev/null | grep -q "^haotian_disp_oc " && KO_LOADED=1

    CFG_TP_IDLE="$(tr -d ' \r\n' < "$STATE_DIR/mi_tp_idle_off" 2>/dev/null || echo 1)"
    [ "$CFG_TP_IDLE" = "0" ] || CFG_TP_IDLE=1
    TP_PROP="$(getprop ro.vendor.display.touch.idle.enable 2>/dev/null | tr -d ' \r\n')"
    LIVE_TP_IDLE=0
    [ "$TP_PROP" = "false" ] && LIVE_TP_IDLE=1

    CFG_PORCH="$(get_cfg_val porch_scale)"
    CFG_TT="$(get_cfg_val transfer_time_scale)"
    CFG_MINCLK="$(get_cfg_val recalc_min_dsi_clk)"
    CFG_PHY="$(get_cfg_val phy_timing_scale)"
    CFG_TF="p=${CFG_PORCH},t=${CFG_TT},m=${CFG_MINCLK},y=${CFG_PHY}"

    LIVE_PORCH=-1
    LIVE_TT=-1
    LIVE_MINCLK=-1
    LIVE_PHY=-1
    LIVE_TF="$(read_live_tuning)"
    if [ "$KO_LOADED" = "1" ] && [ -n "$LIVE_TF" ]; then
        LIVE_PORCH="$(printf '%s' "$LIVE_TF" | sed -n 's/.*p=\([01]\).*/\1/p')"
        LIVE_TT="$(printf '%s' "$LIVE_TF" | sed -n 's/.*t=\([01]\).*/\1/p')"
        LIVE_MINCLK="$(printf '%s' "$LIVE_TF" | sed -n 's/.*m=\([01]\).*/\1/p')"
        LIVE_PHY="$(printf '%s' "$LIVE_TF" | sed -n 's/.*y=\([01]\).*/\1/p')"
        [ -n "$LIVE_PORCH" ] || LIVE_PORCH=1
        [ -n "$LIVE_TT" ] || LIVE_TT=1
        [ -n "$LIVE_MINCLK" ] || LIVE_MINCLK=1
        [ -n "$LIVE_PHY" ] || LIVE_PHY=1
    fi

    NEED_REBOOT=0
    if [ "$KO_LOADED" != "1" ]; then
        NEED_REBOOT=1
    elif [ "$CFG_TP_IDLE" != "$LIVE_TP_IDLE" ]; then
        NEED_REBOOT=1
    elif [ "p=${LIVE_PORCH},t=${LIVE_TT},m=${LIVE_MINCLK},y=${LIVE_PHY}" != "$CFG_TF" ]; then
        NEED_REBOOT=1
    fi

    echo "OC_INSTALLED=1"
    echo "OC_VERSION=__VERSION__"
    echo "KO_LOADED=${KO_LOADED}"
    echo "CFG_TP_IDLE=${CFG_TP_IDLE}"
    echo "LIVE_TP_IDLE=${LIVE_TP_IDLE}"
    echo "CFG_PORCH=${CFG_PORCH}"
    echo "CFG_TT=${CFG_TT}"
    echo "CFG_MINCLK=${CFG_MINCLK}"
    echo "CFG_PHY=${CFG_PHY}"
    echo "LIVE_PORCH=${LIVE_PORCH}"
    echo "LIVE_TT=${LIVE_TT}"
    echo "LIVE_MINCLK=${LIVE_MINCLK}"
    echo "LIVE_PHY=${LIVE_PHY}"
    echo "NEED_REBOOT=${NEED_REBOOT}"
}

set_tuning_key() {
    key="$1"
    val="$2"
    case "$val" in
        0|1) ;;
        *)
            echo "ERROR: invalid value '$val' (expected 0 or 1)" >&2
            return 1
            ;;
    esac

    case "$key" in
        mi_tp_idle_off)
            echo "$val" > "$STATE_DIR/mi_tp_idle_off"
            sync
            echo "OK mi_tp_idle_off=${val} NEED_REBOOT=1"
            return 0
            ;;
        porch_scale|transfer_time_scale|recalc_min_dsi_clk|phy_timing_scale)
            ensure_tuning_conf
            awk -v k="$key" -v v="$val" '
                BEGIN { found=0 }
                $0 ~ ("^" k "=") { print k "=" v; found=1; next }
                { print }
                END { if (!found) print k "=" v }
            ' "$TCFG" > "${TCFG}.tmp" && mv -f "${TCFG}.tmp" "$TCFG"
            if do_repatch >/dev/null 2>&1; then
                echo "OK ${key}=${val} REPATCH=1 NEED_REBOOT=1"
                return 0
            else
                echo "ERROR: repatch failed after setting ${key}=${val}" >&2
                return 1
            fi
            ;;
        *)
            echo "ERROR: unknown tuning key '$key'" >&2
            return 1
            ;;
    esac
}

show_status() {
    ensure_tuning_conf
    echo "=== Xiaomi 15 Pro Display OC __VERSION__ (by GitHub:MoChara) 状态 ==="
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
    TP_OFF="$(tr -d ' \r\n' < "$STATE_DIR/mi_tp_idle_off" 2>/dev/null || echo 1)"
    DPID="$(pidof haotian_ltpo_tierd 2>/dev/null | awk '{print $1}')"
    if [ -n "$DPID" ] && kill -0 "$DPID" 2>/dev/null; then
        DSTAT="运行中 (pid=$DPID)"
    else
        DSTAT="未运行"
    fi
    LIVE_TF="$(read_live_tuning)"
    echo "HyperOS tp-idle 压制: ${TP_OFF} (1=开机非持久压制5项tp-idle属性 | 0=原厂) | 实时 touch.idle=$(getprop ro.vendor.display.touch.idle.enable 2>/dev/null)"
    echo "KO 底层调校(已保存): $(tuning_fp) | 运行中: ${LIVE_TF:-未加载}"
    echo "LTPO 分档策略: $LTPO_MODE (tier=超频档144/165/185关 | off=全局关 | on=全局原厂)"
    echo "LTPO 守护进程: $DSTAT | 当前生效: $LTPO_ACT"
    echo "触控采样策略: $TOUCH_MODE (auto=<=144Hz用240,>=165Hz用300 | 240 | 300 | stock) | 当前生效: $TOUCH_ACT"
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
        if do_repatch; then
            echo "重新适配完成，重启后生效。"
        else
            echo "重新适配失败！"
            exit 1
        fi
        ;;
    tuning-get)
        emit_tuning_get
        ;;
    tuning-set)
        set_tuning_key "$2" "$3"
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
    tp-idle-off)
        echo "1" > "$STATE_DIR/mi_tp_idle_off"
        echo "已开启【HyperOS tp-idle 自动降频压制】（重启生效，非持久注入，关闭后重启即还原）。"
        ;;
    tp-idle-on)
        echo "0" > "$STATE_DIR/mi_tp_idle_off"
        echo "已关闭【HyperOS tp-idle 压制】，重启后恢复原厂触摸空闲自动降频属性。"
        ;;
    ltpo-tier|ltpo-hb)
        echo "tier" > "$STATE_DIR/ltpo_mode"
        notify_daemon
        echo "已切换为【分档 LTPO 模式】：超频档位(144/165/185Hz)自动关闭 LTPO，原生档位(60/90/120Hz/智能)保持不变。"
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
        echo "已切换为【触控采样率分档联动】：144Hz 及以下使用 240Hz，165/185Hz 使用 300Hz。"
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
        echo "用法: sh $0 {status|repatch|tuning-get|tuning-set <key> <0|1>|enable|disable|tp-idle-off|tp-idle-on|ltpo-tier|ltpo-off|ltpo-on|touch-auto|touch-240|touch-300|touch-stock}"
        exit 1
        ;;
esac
""".replace("__BASE_DESC__", BASE_DESC).replace("__VERSION__", VERSION)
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
