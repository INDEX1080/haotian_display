#!/usr/bin/env python3
import subprocess, re, sys

ko = sys.argv[1] if len(sys.argv) > 1 else "/vendor_dlkm/lib/modules/msm_drm.ko"

sec_out = subprocess.check_output(["readelf", "-SW", ko], text=True)
secs = {}
for line in sec_out.splitlines():
    m = re.search(r"\[\s*(\d+)\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)", line)
    if m:
        secs[m.group(2)] = (int(m.group(4), 16), int(m.group(5), 16))
ko_bytes = open(ko, "rb").read()

def read_rostr(sec_name, off):
    if sec_name not in secs: return None
    foff, fsz = secs[sec_name]
    if off >= fsz: return None
    end = ko_bytes.find(b"\x00", foff + off)
    return ko_bytes[foff+off:end].decode("utf-8", "replace") if end != -1 else None

def disasm_annotated(func):
    out = subprocess.check_output(["llvm-objdump", "-dr", f"--disassemble-symbols={func}", ko], text=True)
    lines = out.splitlines()
    res = []
    for i, l in enumerate(lines):
        note = ""
        if "R_AARCH64_" in l:
            m = re.search(r"(\.rodata(?:\.\S+)?)\+0x([0-9a-f]+)", l)
            if m:
                s = read_rostr(m.group(1), int(m.group(2), 16))
                if s is not None:
                    note = f"  ;; STR={repr(s[:80])}"
        res.append(l + note)
    return res

# 1. Find where qcom,mdss-dsi-panel-clockrate and qcom,mdss-mdp-transfer-time-us are parsed in msm_drm.ko
print("=== 1. SEARCH ALL SYMBOLS FOR clockrate / transfer-time / dsi_conn_get_modes ===")
syms = subprocess.check_output(["readelf", "-sW", ko], text=True)
for line in syms.splitlines():
    if any(k in line for k in ["dsi_conn_get_modes", "dsi_display_get_modes", "dsi_panel_parse_timing", "mi_get_disp_feature", "mi_dsi_display_read_panel_info", "dsi_display_get_main", "dsi_display_convert_to_drm_mode", "dsi_display_populate_dsi_mode", "dsi_panel_get_mode"]):
        if "FUNC" in line:
            print(" ", line.strip())

# 2. Disassemble dsi_display_get_modes_helper (lines 120..end)
print("\n=== 2. dsi_display_get_modes_helper (full key calls & stores) ===")
gmh = disasm_annotated("dsi_display_get_modes_helper")
for i, l in enumerate(gmh):
    if any(k in l for k in ["R_AARCH64_CALL26", ";; STR=", "#0xd8", "#0x318", "#0x5ac", "#0x5a8", "#0x14f0", "umull", "madd", "udiv", "mul\t"]):
        print(f"L{i:3d}: {l}")

# 3. Disassemble mi_get_disp_feature & check disp_feature struct
print("\n=== 3. mi_get_disp_feature ===")
for l in disasm_annotated("mi_get_disp_feature")[:40]:
    print(l)
