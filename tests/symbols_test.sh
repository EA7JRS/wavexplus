#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The APRS symbols' pictures in the data flash (src/symdb.c), in the simulator: with the package the installer
# writes, the symbols are drawn; a radio without it (SIM_NOSYMS=1) shows the same screens without them, says so once
# on opening APRS, and nothing else changes. Screens are 240 x 320 RGB565; the comparison is by rows and columns.
sim=${SIM:-build/sim}; fails=0; n=0; d=/tmp/symbols_test; mkdir -p $d
G="gpsat:36.53,-6.19 mycall"
L='EA7KLM-9>APLJRT:=3641.20N/00608.50W>088/025 QRV|EB7XYZ-7>APLJRT:=3635.10N\00612.00W^ plane|EA7AAA-1>APRS:=3633.00NS00605.00W# digi S|ED7ZAB>APRS:!3631.00N/00615.00W_090/010g015t068 wx'
shot() { if [ -n "$1" ]; then export SIM_NOSYMS=1; else unset SIM_NOSYMS; fi; SIM_APRS="$L" SIM_FLASH=/nonexistent $sim "$2" $d/$3.raw >/dev/null 2>&1; }
# where two screens differ: "none", or the box x0-x1,y0-y1 and how many rows of the list (48 pixels each from y 58) have a difference
box() { python3 -c "
import sys
a = open('$d/$1.raw', 'rb').read(); b = open('$d/$2.raw', 'rb').read()
assert len(a) == len(b) == 240 * 320 * 2
p = [(i % 240, i // 240) for i in range(240 * 320) if a[2 * i:2 * i + 2] != b[2 * i:2 * i + 2]]
if not p: print('none'); sys.exit()
xs = [x for x, y in p]; ys = [y for x, y in p]
print('x%d-%d y%d-%d rows%d' % (min(xs) // 10 * 10, max(xs) // 10 * 10 + 9, min(ys) // 10 * 10, max(ys) // 10 * 10 + 9, len({(y - 58) // 48 for y in ys})))"; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
A="$G open:207 t:500 aprsenv t:6000"
shot "" "$A" list; shot 1 "$A" list0
check "the list: four stations, each with its symbol; without the package only that column changes" "$(box list list0)" "x20-49 y60-219 rows4"
shot "" "$A 0 t:600" map; shot 1 "$A 0 t:600" map0
check "the map: the symbols are there with the package" "$(box map map0 | cut -c1-1)" "x"
shot "" "$A ok t:500" card; shot 1 "$A ok t:500" card0
check "a station's page has no symbol: the same either way" "$(box card card0)" "none"
shot "" "$G open:207 t:300" open; shot 1 "$G open:207 t:300" open0
check "opening APRS without the package: a note at the bottom, and nothing else" "$(box open open0 | sed 's/ rows.*//;s/x[0-9-]* //')" "y280-319"
shot "" "$G open:207 t:6000" late; shot 1 "$G open:207 t:6000" late0
check "the note goes away" "$(box late late0)" "none"
shot "" "$G open:999 t:300" about; shot 1 "$G open:999 t:300" about0
check "About: the same either way" "$(box about about0)" "none"
shot "" "$G back t:300 back t:300 vfo:145500000 t:2000" home; shot 1 "$G back t:300 back t:300 vfo:145500000 t:2000" home0
check "the home screen: the same either way" "$(box home home0)" "none"
echo "$n checks, $fails failed"; [ $fails = 0 ]
