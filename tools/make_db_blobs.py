#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# WAVE-X+: build ready-to-flash database blobs for the web installer to write to the radio's external flash.
# A CI step fetches the live sources (as tools/update_*.py already do), then runs this to make the blobs; the
# installer downloads them from GitHub Pages and writes them over the cable (TLE 'U', repeaters 'Q', DMR IDs 'D',
# talkgroup names 'd'). On-flash formats match the firmware readers (sats.c, radio.c, iddb.c).
import sys, struct, json

def w16(v): return struct.pack('<H', v & 0xFFFF)
def w24(v): return struct.pack('<I', v & 0xFFFFFF)[:3]
def w32(v): return struct.pack('<I', v & 0xFFFFFFFF)

# ---- TLE (satellites): "WXTL", count u16, rec size 176 @8, records from 16; one sector (<=23). Record: name 0-15,
#      L1 16-85, L2 86-155, down 156 (u32 Hz), up 160 (u32 Hz), tone 164 (u16, 0.1 Hz), note 166-175.
def tle_blob(tle_text, freqs):
    recs, it = [], iter(l.rstrip('\n') for l in tle_text.splitlines() if l.strip())
    rows = list(it)
    i = 0
    while i + 2 < len(rows) + 1 and i + 1 < len(rows):
        name = rows[i].strip()
        if name.startswith('1 ') or name.startswith('2 '):  # no name line (bare TLE) — skip malformed
            i += 1; continue
        if i + 2 >= len(rows) or not rows[i+1].startswith('1 ') or not rows[i+2].startswith('2 '):
            i += 1; continue
        l1, l2 = rows[i+1], rows[i+2]; i += 3
        f = freqs.get(name.upper(), {})
        r = bytearray(176)
        r[0:16]   = name.encode('ascii', 'replace')[:15].ljust(15, b'\0') + b'\0'
        r[16:86]  = l1.encode('ascii', 'replace')[:70].ljust(70, b'\0')
        r[86:156] = l2.encode('ascii', 'replace')[:70].ljust(70, b'\0')
        r[156:160] = w32(int(f.get('down', 0)))
        r[160:164] = w32(int(f.get('up', 0)))
        r[164:166] = w16(int(round(f.get('tone', 0) * 10)))
        r[166:176] = f.get('note', '').encode('ascii', 'replace')[:10].ljust(10, b'\0')
        recs.append(bytes(r))
    recs = recs[:23]
    blob = b'WXTL' + w16(len(recs)) + b'\0\0' + bytes([176]) + b'\0'*7 + b''.join(recs)
    return blob


def enc_tone(t):  # "" / "123.0" (CTCSS, *10) / "D023N"/"D023I" (DCS, 0x8000 | octal | 0x4000 if inverted)
    t = (t or '').strip()
    if not t: return 0
    if t[0] in 'Dd':
        import re
        m = re.match(r'[Dd]?([0-7]{3})([NIni]?)', t)
        if m: return 0x8000 | int(m.group(1), 8) | (0x4000 if m.group(2) in 'Ii' else 0)
        return 0
    try: return int(round(float(t) * 10)) & 0x7FFF
    except ValueError: return 0

# ---- repeaters: "WXRP", count u16 @4, rec size 32 @8, records from sector 1 (byte 4096). 32-byte record:
#      rx u32 @0, tx u32 @4, tone u16 @8, lat_e5 i32 @10, lon_e5 i32 @14, name 13 @18, byte 31 bit0 = wide.
#      The record carries lat/lon, so the installer filters by proximity (and name/country) itself; capped here.
def rpt_blob(rows, cap):
    recs = []
    for r in rows[:cap]:
        rec = bytearray(32)
        rec[0:4]   = w32(int(r['rx']))
        rec[4:8]   = w32(int(r['tx']))
        rec[8:10]  = w16(enc_tone(r.get('tone', '')))
        rec[10:14] = struct.pack('<i', int(round(float(r.get('lat', 0)) * 1e5)))
        rec[14:18] = struct.pack('<i', int(round(float(r.get('lon', 0)) * 1e5)))
        # the radio's repeater list shows this 13-char name: put the callsign (indicativo) first so it lists by callsign.
        # 'call' is the repeater callsign; 'name' an optional place. Falls back to 'name' alone if there is no 'call'.
        call = r.get('call', '').strip()
        place = r.get('name', '').strip()
        disp = (call + ' ' + place).strip() if call else place
        rec[18:31] = disp.encode('ascii', 'replace')[:13].ljust(13, b'\0')
        rec[31]    = 1 if str(r.get('wide', '1')) in ('1', 'wide', 'W', 'True', 'true') else 0
        recs.append(bytes(rec))
    # one header sector, then the records from sector 1 (matches the firmware reader and the 'Q' cable write)
    hdr = bytearray(4096)
    hdr[0:4] = b'WXRP'; hdr[4:6] = w16(len(recs)); hdr[8] = 32
    return bytes(hdr) + b''.join(recs)

def read_csv(path):
    import csv
    rows = []
    with open(path, newline='', encoding='utf-8', errors='replace') as fh:
        for d in csv.DictReader(fh):
            rows.append({k.strip().lower(): (v or '').strip() for k, v in d.items() if k})
    return rows

# ---- DMR IDs: "WXID", count u16 @4, rec size 24 @8, records from byte 16, SORTED BY ID. 24-byte record:
#      id u24 @0, callsign 7 @3, name 14 @10. The id's first 3 digits are the country (MCC), so the installer
#      filters by country without extra metadata; capped here (whole world ~250k; a country is far smaller).
def dmrid_blob(rows, cap):
    seen = {}
    for r in rows:
        try: i = int(r.get('radio_id') or r.get('id') or r.get('dmr id') or 0)
        except ValueError: continue
        if not (0 < i < 16777216): continue
        call = (r.get('callsign') or r.get('call') or '').strip().upper()
        fn = (r.get('first_name') or '').strip(); ln = (r.get('last_name') or '').strip()
        name = (r.get('name') or (fn + (' ' + ln[0] if ln else ''))).strip()
        seen[i] = (call, name)
    recs = []
    for i in sorted(seen)[:cap]:
        call, name = seen[i]
        rec = bytearray(24)
        rec[0:3]  = w24(i)
        rec[3:10] = call.encode('ascii','replace')[:7].ljust(7,b'\0')
        rec[10:24]= name.encode('ascii','replace')[:14].ljust(14,b'\0')
        recs.append(bytes(rec))
    return b'WXID' + w16(len(recs)) + b'\0\0' + bytes([24]) + b'\0'*7 + b''.join(recs)

def main():
    if len(sys.argv) < 2: print('usage: make_db_blobs.py tle <tle.txt> [freqs.json] <out.bin>', file=sys.stderr); return 1
    kind = sys.argv[1]
    if kind == 'tle':
        tle = open(sys.argv[2], encoding='utf-8', errors='replace').read()
        freqs = {}
        args = sys.argv[3:]
        if len(args) == 2:
            freqs = {k.upper(): v for k, v in json.load(open(args[0])).items()}; out = args[1]
        else: out = args[0]
        b = tle_blob(tle, freqs)
        open(out, 'wb').write(b)
        print('tle: %d satellites, %d bytes' % ((len(b) - 16) // 176, len(b)), file=sys.stderr)
        return 0
    if kind == 'rpt':
        # make_db_blobs.py rpt <repeaters.csv> <out.bin> [cap]
        rows = read_csv(sys.argv[2]); out = sys.argv[3]
        cap = int(sys.argv[4]) if len(sys.argv) > 4 else 6000
        b = rpt_blob(rows, cap)
        print('rpt: %d repeaters (cap %d), %d bytes' % ((len(b) - 4096) // 32, cap, len(b)), file=sys.stderr)
        open(out, 'wb').write(b); return 0
    if kind == 'dmrid':
        rows = read_csv(sys.argv[2]); out = sys.argv[3]
        cap = int(sys.argv[4]) if len(sys.argv) > 4 else 300000
        b = dmrid_blob(rows, cap)
        print('dmrid: %d IDs (cap %d), %d bytes' % ((len(b)-16)//24, cap, len(b)), file=sys.stderr)
        open(out,'wb').write(b); return 0
    print('unknown kind:', kind, file=sys.stderr); return 1

if __name__ == '__main__': sys.exit(main())
