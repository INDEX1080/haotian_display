#!/usr/bin/env python3
import struct, sys, os

DTBO_MAGIC = 0xD7B7AB1E
FDT_MAGIC = 0xD00DFEED
FDT_BEGIN_NODE = 1
FDT_END_NODE = 2
FDT_PROP = 3
FDT_NOP = 4
FDT_END = 9

def parse_dtbo_entries(path):
    data = open(path, 'rb').read()
    magic, total_size, header_size, dt_entry_size, dt_entry_count, dt_entries_offset, page_size, version = struct.unpack('>8I', data[:32])
    assert magic == DTBO_MAGIC, f"Bad DTBO magic: {hex(magic)}"
    entries = []
    for i in range(dt_entry_count):
        off = dt_entries_offset + i * dt_entry_size
        vals = struct.unpack('>8I', data[off:off+32])
        dt_size, dt_offset, dt_id, dt_rev = vals[0], vals[1], vals[2], vals[3]
        custom = vals[4:8]
        entries.append({
            'index': i,
            'size': dt_size,
            'offset': dt_offset,
            'id': dt_id,
            'rev': dt_rev,
            'custom': custom,
            'blob': data[dt_offset:dt_offset+dt_size],
        })
    return {
        'total_size': total_size,
        'header_size': header_size,
        'dt_entry_size': dt_entry_size,
        'dt_entry_count': dt_entry_count,
        'page_size': page_size,
        'version': version,
        'file_size': len(data),
        'entries': entries,
    }

def parse_fdt(blob):
    magic, totalsize, off_dt_struct, off_dt_strings, off_mem_rsvmap, version, last_comp_version, boot_cpuid_phys, size_dt_strings, size_dt_struct = struct.unpack('>10I', blob[:40])
    assert magic == FDT_MAGIC, f"Bad FDT magic: {hex(magic)}"
    
    def get_str(soff):
        end = blob.index(b'\x00', off_dt_strings + soff)
        return blob[off_dt_strings + soff:end].decode('utf-8', 'replace')

    pos = off_dt_struct
    stack = []
    root = None
    while pos < off_dt_struct + size_dt_struct:
        token = struct.unpack('>I', blob[pos:pos+4])[0]
        pos += 4
        if token == FDT_BEGIN_NODE:
            end = blob.index(b'\x00', pos)
            name = blob[pos:end].decode('utf-8', 'replace')
            pos = (end + 1 + 3) & ~3
            node = {'name': name, 'props': {}, 'children': {}}
            if stack:
                parent = stack[-1]
                # handle duplicate names if any
                key = name
                c = 1
                while key in parent['children']:
                    key = f"{name}#{c}"
                    c += 1
                parent['children'][key] = node
            else:
                root = node
            stack.append(node)
        elif token == FDT_END_NODE:
            stack.pop()
        elif token == FDT_PROP:
            plen, nameoff = struct.unpack('>2I', blob[pos:pos+8])
            pos += 8
            val = blob[pos:pos+plen]
            pos = (pos + plen + 3) & ~3
            pname = get_str(nameoff)
            stack[-1]['props'][pname] = val
        elif token == FDT_NOP:
            pass
        elif token == FDT_END:
            break
        else:
            raise ValueError(f"Unknown token {token} at {pos}")
    return root

def find_nodes(node, pred, path=""):
    res = []
    cur = path + "/" + node['name'] if node['name'] else (path or "/")
    if pred(node, cur):
        res.append((cur, node))
    for k, ch in node['children'].items():
        res.extend(find_nodes(ch, pred, cur.rstrip("/")))
    return res

def parse_dsi_cmds(data):
    i = 0
    cmds = []
    while i + 7 <= len(data):
        dtype, last, vc, ack, wait, dlen = struct.unpack('>BBBBBH', data[i:i+7])
        pl = data[i+7:i+7+dlen]
        cmds.append((dtype, last, wait, pl))
        i += 7 + dlen
    return cmds

def fmt_val(name, val):
    if len(val) == 0:
        return "<flag>"
    if len(val) == 4 and ('command' not in name and 'string' not in name and 'name' not in name and 'type' not in name):
        u = struct.unpack('>I', val)[0]
        return f"{u} (0x{u:08x})"
    if len(val) == 8 and 'clock' not in name and 'command' not in name:
        a, b = struct.unpack('>2I', val)
        return f"[{a}, {b}]"
    if all(32 <= b < 127 for b in val[:-1]) and val.endswith(b'\x00'):
        return repr(val[:-1].decode('ascii'))
    if 'command' in name and not name.endswith('-state') and not name.endswith('-update'):
        cmds = parse_dsi_cmds(val)
        return f"({len(val)}B, {len(cmds)} cmds)"
    return f"({len(val)}B) {val.hex()}"

def dump_panel_timings(label, panel_node):
    print(f"\n================ {label} ================")
    t_node = panel_node['children'].get('qcom,mdss-dsi-display-timings')
    if not t_node:
        print("No timings node!")
        return
    for tname, tn in sorted(t_node['children'].items()):
        p = tn['props']
        def u32(k):
            return struct.unpack('>I', p[k])[0] if k in p and len(p[k]) == 4 else None
        w = u32('qcom,mdss-dsi-panel-width')
        h = u32('qcom,mdss-dsi-panel-height')
        fps = u32('qcom,mdss-dsi-panel-framerate')
        clk = u32('qcom,mdss-dsi-panel-clockrate')
        tt = u32('qcom,mdss-mdp-transfer-time-us')
        hfp, hbp, hpw = u32('qcom,mdss-dsi-h-front-porch'), u32('qcom,mdss-dsi-h-back-porch'), u32('qcom,mdss-dsi-h-pulse-width')
        vfp, vbp, vpw = u32('qcom,mdss-dsi-v-front-porch'), u32('qcom,mdss-dsi-v-back-porch'), u32('qcom,mdss-dsi-v-pulse-width')
        print(f"  [{tname}] {w}x{h} @{fps}Hz clk={clk} tt={tt}us H=({hfp},{hbp},{hpw}) V=({vfp},{vbp},{vpw})")
        if 'qcom,mdss-dsi-timing-switch-command' in p:
            for dt, last, wait, pl in parse_dsi_cmds(p['qcom,mdss-dsi-timing-switch-command']):
                print(f"      sw_cmd dt={dt:02x} w={wait} len={len(pl)}: {pl.hex()}")

def diff_nodes(n1, n2, path=""):
    k1 = set(n1['props'].keys())
    k2 = set(n2['props'].keys())
    for k in sorted(k1 - k2):
        print(f"  - PROP {path}/{k}: {fmt_val(k, n1['props'][k])}")
    for k in sorted(k2 - k1):
        print(f"  + PROP {path}/{k}: {fmt_val(k, n2['props'][k])}")
    for k in sorted(k1 & k2):
        if n1['props'][k] != n2['props'][k]:
            print(f"  ~ PROP {path}/{k}:")
            print(f"      stock: {fmt_val(k, n1['props'][k])}")
            print(f"      mod  : {fmt_val(k, n2['props'][k])}")
            if 'command' in k and not k.endswith('-state') and not k.endswith('-update'):
                c1 = parse_dsi_cmds(n1['props'][k])
                c2 = parse_dsi_cmds(n2['props'][k])
                if len(c1) <= 30 and len(c2) <= 30:
                    print("      stock cmds:", [f"{dt:02x}:{pl.hex()}" for dt,_,_,pl in c1])
                    print("      mod   cmds:", [f"{dt:02x}:{pl.hex()}" for dt,_,_,pl in c2])
                else:
                    # show command-level diff
                    s1 = [f"{dt:02x}:{w}:{pl.hex()}" for dt,_,w,pl in c1]
                    s2 = [f"{dt:02x}:{w}:{pl.hex()}" for dt,_,w,pl in c2]
                    import difflib
                    for line in list(difflib.unified_diff(s1, s2, lineterm='', n=1))[:40]:
                        print("      " + line)
    c1k = set(n1['children'].keys())
    c2k = set(n2['children'].keys())
    for k in sorted(c1k - c2k):
        print(f"  - NODE {path}/{k}")
    for k in sorted(c2k - c1k):
        print(f"  + NODE {path}/{k}")
    for k in sorted(c1k & c2k):
        diff_nodes(n1['children'][k], n2['children'][k], f"{path}/{k}")

stock_path = sys.argv[1]
mod_path = sys.argv[2]

s_dtbo = parse_dtbo_entries(stock_path)
m_dtbo = parse_dtbo_entries(mod_path)
print(f"STOCK: entries={s_dtbo['dt_entry_count']} total_size={s_dtbo['total_size']} file_size={s_dtbo['file_size']} ver={s_dtbo['version']}")
print(f"MOD  : entries={m_dtbo['dt_entry_count']} total_size={m_dtbo['total_size']} file_size={m_dtbo['file_size']} ver={m_dtbo['version']}")

s_map = {}
for e in s_dtbo['entries']:
    if b'o2_42_02_0a' in e['blob']:
        print(f"  STOCK entry #{e['index']} id={hex(e['id'])} rev={hex(e['rev'])} custom={[hex(x) for x in e['custom']]} size={e['size']}")
        s_map[(e['id'], e['rev'], e['custom'])] = e

m_map = {}
for e in m_dtbo['entries']:
    if b'o2_42_02_0a' in e['blob']:
        print(f"  MOD   entry #{e['index']} id={hex(e['id'])} rev={hex(e['rev'])} custom={[hex(x) for x in e['custom']]} size={e['size']}")
        m_map[(e['id'], e['rev'], e['custom'])] = e

# Pick first matching entry with o2_42_02_0a
s_entry = next(iter(s_map.values()))
m_entry = m_map.get((s_entry['id'], s_entry['rev'], s_entry['custom'])) or next(iter(m_map.values()))

s_root = parse_fdt(s_entry['blob'])
m_root = parse_fdt(m_entry['blob'])

s_panels = find_nodes(s_root, lambda n, p: 'o2_42_02_0a' in n['name'])
m_panels = find_nodes(m_root, lambda n, p: 'o2_42_02_0a' in n['name'])

print(f"\nFound {len(s_panels)} stock panel nodes, {len(m_panels)} mod panel nodes")
for (sp, sn), (mp, mn) in zip(s_panels, m_panels):
    dump_panel_timings(f"MOD PANEL {mp}", mn)
    print(f"\n=== FULL DIFF OF PANEL {sp} ===")
    diff_nodes(sn, mn, sp)
