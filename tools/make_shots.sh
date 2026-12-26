#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The manuals' screenshots from the simulator: tools/shots.txt -> docs/img/<name>.png (480 x 640). make sim first.
# Usage: sh tools/make_shots.sh [name ...]   (no names: all of them)
cd "$(dirname "$0")/.." || exit 1
sim=build/sim; out=docs/img; tmp=${TMPDIR:-/tmp}/wavex_shots; mkdir -p "$out" "$tmp"
[ -x $sim ] || { echo "make sim first"; exit 1; }
# the satellites the installer writes, in a flash image (as tests/sataprs_test.sh); the sample VOR list
node tools/test_sats.mjs "$tmp/sats_sector.bin" >/dev/null || { echo "tools/test_sats.mjs failed"; exit 1; }
python3 -c "
s = open('$tmp/sats_sector.bin', 'rb').read(); b = bytearray(b'\xff' * 0x1000000); b[0xFB0000:0xFB0000 + len(s)] = s; open('$tmp/sats.bin', 'wb').write(b)"
node tools/test_vor.mjs build/vor_sample.bin >/dev/null || { echo "tools/test_vor.mjs failed"; exit 1; }
n=0
grep -v '^#' tools/shots.txt | while IFS='|' read -r name env keys; do
	[ -z "$name" ] && continue
	if [ $# -gt 0 ]; then case " $* " in *" $name "*) ;; *) continue ;; esac; fi
	env=$(echo "$env" | sed "s|=SATS|=$tmp/sats.bin|; s|=VOR|=build/vor_sample.bin|")
	env SIM_FLASH=/nonexistent $env $sim "$keys" "$tmp/$name.raw" >/dev/null 2>&1
	python3 tools/shot.py "$out/$name.png" "$tmp/$name.raw" && echo "$out/$name.png"
done
