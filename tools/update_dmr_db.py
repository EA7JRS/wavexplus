#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
"""
Fetch live DMR Talkgroup lists from BrandMeister, ADN Systems, TGIF, FreeSTAR,
and DMR-MARC (with optional local CSV fallback), deduplicate them by priority,
and generate:
  1) src/tgs_db.inc  (packed ROM string pool + O(log N) binary search table)
  2) data/wavex_talkgroups_unified.csv (CPS / Channel Manager ready)
  3) data/wavex_talkgroups_spain_ea.csv (Spain / EA 214* subset)
"""
import argparse
import csv
import json
import os
import re
import sys
import urllib.request

APIS = [
    ("BrandMeister", "https://api.brandmeister.network/v2/talkgroup", "bm_json"),
    ("ADN Systems",  "https://servers.adn.systems/talkgroup_ids.json", "adn_json"),
    ("TGIF",         "https://api.tgif.network/dmr/talkgroups/json",   "tgif_json"),
    ("FreeSTAR",     "https://api.freestar.network/v1/talkgroup_ids.json", "freestar_json"),
    ("DMR-MARC",     "https://www.dmr-marc.net/FAQ/TG.html",           "marc_html"),
]

def clean_str(s):
    if s is None:
        return ""
    return re.sub(r"\s+", " ", str(s)).strip()

def fetch_url(url, timeout=20):
    req = urllib.request.Request(url, headers={"User-Agent": "WAVE-X+-DM32-Updater/2.0.10"})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.read().decode("utf-8", errors="replace")

def parse_api(kind, raw):
    out = []
    if kind == "bm_json":
        data = json.loads(raw)
        if isinstance(data, dict):
            for k, v in data.items():
                if str(k).isdigit():
                    out.append((int(k), clean_str(v), "Group Call"))
    elif kind in ("adn_json", "freestar_json"):
        data = json.loads(raw)
        if isinstance(data, dict):
            items = data.get("results") or data.get("talkgroups") or data
            if isinstance(items, dict):
                for k, v in items.items():
                    if str(k).isdigit():
                        nm = v.get("name", "") if isinstance(v, dict) else v
                        out.append((int(k), clean_str(nm), "Group Call"))
            elif isinstance(items, list):
                for row in items:
                    if isinstance(row, dict):
                        tid = row.get("id") or row.get("talkgroup_id") or row.get("tg")
                        nm = row.get("name") or row.get("description") or ""
                        if tid is not None and str(tid).isdigit():
                            out.append((int(tid), clean_str(nm), "Group Call"))
        elif isinstance(data, list):
            for row in data:
                if isinstance(row, dict):
                    tid = row.get("id") or row.get("talkgroup_id") or row.get("tg")
                    nm = row.get("name") or row.get("description") or ""
                    if tid is not None and str(tid).isdigit():
                        out.append((int(tid), clean_str(nm), "Group Call"))
    elif kind == "tgif_json":
        data = json.loads(raw)
        items = data.get("talkgroups", data) if isinstance(data, dict) else data
        if isinstance(items, list):
            for row in items:
                if isinstance(row, dict):
                    tid = row.get("id") or row.get("tg")
                    nm = row.get("name") or row.get("description") or ""
                    if tid is not None and str(tid).isdigit():
                        out.append((int(tid), clean_str(nm), "Group Call"))
    elif kind == "marc_html":
        for m in re.finditer(r"<tr[^>]*>\s*<td[^>]*>\s*(\d{1,7})\s*</td>\s*<td[^>]*>(.*?)</td>", raw, re.I | re.S):
            tid = int(m.group(1))
            nm = clean_str(re.sub(r"<[^>]+>", "", m.group(2)))
            if nm:
                out.append((tid, nm, "Group Call"))
    return out

def load_csv(path):
    out = []
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        for row in csv.DictReader(f):
            tid = row.get("Radio ID") or row.get("id") or row.get("TG")
            nm = row.get("Name") or row.get("name") or ""
            ct = row.get("Call Type") or "Group Call"
            if tid and str(tid).strip().isdigit():
                out.append((int(str(tid).strip()), clean_str(nm), clean_str(ct) or "Group Call"))
    return out

def sanitize_raw(s, max_len=24):
    s = "".join(ch for ch in s if ord(ch) >= 32)
    if len(s) > max_len:
        s = s[:max_len].rstrip()
    return s

def c_escape_literal(s):
    return s.replace("\\", "\\\\").replace('"', '\\"').replace("??", "?\\?")

def write_inc(path, sorted_items):
    pool, entries, off = [], [], 0
    for it in sorted_items:
        raw = sanitize_raw(it["name"], 24)
        entries.append((it["id"], off))
        pool.append(c_escape_literal(raw))
        off += len(raw.encode("utf-8")) + 1

    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write("// SPDX-License-Identifier: GPL-3.0-or-later\n")
        f.write("// Auto-generated by tools/update_dmr_db.py — DO NOT EDIT BY HAND.\n")
        f.write(f"// {len(entries)} deduplicated DMR Talkgroups. Pool: {off} B, Index: {len(entries)*8} B, RAM: 0 B.\n\n")
        f.write("static const char tgs_db_pool[] =\n")
        for i in range(0, len(pool), 6):
            f.write("\t" + "".join(f'"{s}\\0"' for s in pool[i:i+6]) + "\n")
        f.write(";\n\nstatic const struct { uint32_t id; uint32_t off; } tgs_db[] = {\n")
        for i in range(0, len(entries), 6):
            f.write("\t" + ", ".join(f"{{{tid}u,{o}u}}" for tid, o in entries[i:i+6]) + ",\n")
        f.write("};\n#define NTGS_DB ((int)(sizeof tgs_db / sizeof tgs_db[0]))\n\n")
        f.write("static const char *tgs_db_find(uint32_t id)\n{\n")
        f.write("\tint lo = 0, hi = NTGS_DB - 1;\n")
        f.write("\twhile (lo <= hi) {\n")
        f.write("\t\tint mid = lo + ((hi - lo) >> 1);\n")
        f.write("\t\tuint32_t cur = tgs_db[mid].id;\n")
        f.write("\t\tif (cur == id) return tgs_db_pool + tgs_db[mid].off;\n")
        f.write("\t\tif (cur < id) lo = mid + 1; else hi = mid - 1;\n")
        f.write("\t}\n\treturn 0;\n}\n")

# EA7JRS 2.0.7: guards for the unattended run (the weekly workflow). --strict: a source that did not answer stops the
# update (the table would lose that source's rows). --min-keep: the new table against the one in the tree; one that
# shrinks below that share of it is not written.
def old_count(inc_path):
    try:
        with open(inc_path, encoding="utf-8") as f:
            for _ in range(4):
                m = re.match(r"//\s*(\d+)\s", f.readline())
                if m:
                    return int(m.group(1))
    except OSError:
        pass
    return 0

def guard(args, failed, new_n):
    if args.strict and failed:
        print(f"[ERROR] --strict: no answer from {', '.join(failed)}; table left as it was.", file=sys.stderr)
        sys.exit(2)
    old = old_count(args.inc)
    if args.min_keep > 0 and old and new_n < old * args.min_keep:
        print(f"[ERROR] the table would shrink from {old} to {new_n} rows (--min-keep {args.min_keep}); left as it was.", file=sys.stderr)
        sys.exit(3)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--inc", default="src/tgs_db.inc")
    ap.add_argument("--out-dir", default="data")
    ap.add_argument("--csv", action="append", default=[], help="Optional local CSV(s) as Network=path.csv")
    ap.add_argument("--offline", action="store_true", help="Skip HTTP fetch and use only --csv inputs")
    ap.add_argument("--strict", action="store_true", help="Stop if any live source fails")
    ap.add_argument("--min-keep", type=float, default=0.0, help="Refuse a table below this share of the old one's rows (0.9)")
    args = ap.parse_args()
    failed = []

    merged = {}
    def ingest(net, rows):
        for tid, nm, ct in rows:
            if tid <= 0 or tid > 16777215 or not nm:
                continue
            if tid not in merged:
                merged[tid] = {"id": tid, "name": nm, "call_type": ct, "network": net, "networks": [net]}
            elif net not in merged[tid]["networks"]:
                merged[tid]["networks"].append(net)

    if not args.offline:
        for net, url, kind in APIS:
            try:
                raw = fetch_url(url)
                rows = parse_api(kind, raw)
                ingest(net, rows)
                print(f"[OK] {net}: {len(rows)} rows")
            except Exception as e:
                print(f"[WARN] {net} ({url}): {e}", file=sys.stderr)
                failed.append(net)

    for spec in args.csv:
        net, path = spec.split("=", 1) if "=" in spec else ("Local", spec)
        rows = load_csv(path)
        ingest(net, rows)
        print(f"[OK] CSV {net} ({path}): {len(rows)} rows")

    if not merged:
        print("[ERROR] No talkgroups loaded.", file=sys.stderr)
        sys.exit(1)

    items = [merged[k] for k in sorted(merged.keys())]
    guard(args, failed, len(items))
    write_inc(args.inc, items)
    os.makedirs(args.out_dir, exist_ok=True)
    all_csv = os.path.join(args.out_dir, "wavex_talkgroups_unified.csv")
    ea_csv  = os.path.join(args.out_dir, "wavex_talkgroups_spain_ea.csv")
    for path, subset in [(all_csv, items), (ea_csv, [x for x in items if str(x["id"]).startswith("214")])]:
        with open(path, "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            w.writerow(["No.", "Radio ID", "Name", "Call Type", "Call Alert", "Primary Network", "All Networks"])
            for idx, x in enumerate(subset, 1):
                w.writerow([idx, x["id"], x["name"], x["call_type"], "None", x["network"], "; ".join(x["networks"])])
    print(f"[DONE] {len(items)} unique TGs -> {args.inc}, {all_csv}, {ea_csv}")

if __name__ == "__main__":
    main()
