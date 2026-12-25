#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The VOR ident through the whole receive path (radio.c pump, not only analog.c): "vor:N" plays N seconds of the VOR SVL
# to the radio and prints the ident confirmed ("-": none). Opened by its NAV category the air app has its 121.5 guard on
# VFO B, and dual watch used to keep the decoder off. Needs build/sim.
sim=${SIM:-build/sim}; fails=0; n=0
run() { SIM_FLASH=/nonexistent $sim "$1" /tmp/vor_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
D="down t:30"; NAV="open:259 t:300 ok t:300 $D $D $D ok t:400"
check "the VFO in the air band" "$(run "vfo:113700000 vor:60")" "SVL|"
check "the air app, its NAV category (the guard on VFO B)" "$(run "$NAV vfo:113700000 vor:60")" "SVL|"
check "another VOR: the last one's ident goes" "$(run "$NAV vfo:113700000 vor:60 vfo:112000000 vor:1")" "SVL|-|"
check "COM: no ident decoder" "$(run "open:259 t:300 vfo:118100000 vor:60")" "-|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
