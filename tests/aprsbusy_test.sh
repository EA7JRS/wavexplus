#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# APRS with the squelch open on the APRS frequency (set to 0, or opened by noise): the open squelch said "Channel busy"
# for ever and no beacon went out (Manuel, 2.1.15). It now counts for its first 3 s only; a packet the modem hears
# still holds everything. And the card of a station heard, in the middle of the screen: its keys.
# "txn" prints the transmissions so far and the last one's frequency; "bcn" what the last beacon said. setv:1 is Squelch.
sim=${SIM:-build/sim}; fails=0; n=0
run() { SIM_FLASH=/nonexistent $sim "$1" /tmp/aprsbusy_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
sec() { i=0; o=""; while [ $i -lt $1 ]; do o="$o gpsat:36.53,-6.19 t:1000"; i=$((i+1)); done; echo "$o"; }
S="mycall gpsat:36.53,-6.19"; B30="open:207 t:300 # t:100"; HOME="back t:300 back t:300"
check "30 s beacons from another frequency: 7 in 3 min, and back" "$(run "$S $B30 $HOME vfo:145500000 $(sec 180) txn rxtx")" "7@144800000|145500000/145500000|"
check "the APRS app open, squelch 4: 7 in 3 min" "$(run "$S $B30 $(sec 180) txn")" "7@144800000|"
check "the APRS app open, squelch open: they go out" "$(run "$S setv:1,0 $B30 $(sec 180) txn bcn")" "6@144800000|Beacon_sent|"
check "the VFO on the APRS frequency, squelch open: they go out" "$(run "$S setv:1,0 $B30 $HOME vfo:144800000 $(sec 180) txn")" "6@144800000|"
check "the squelch just opened: busy; 3 s later: sent" "$(run "$S setv:1,0 open:207 t:300 p2 bcn t:3500 p2 bcn")" "Channel_busy|Beacon_sent|"
K='EA7KLM-9>APLJRT,ED7YAV-3*,WIDE2-1:=3641.20N/00608.50W>088/025/A=000154 QRV 145.500'
card() { SIM_APRS="$K" run "$S $HOME vfo:145500000 t:4000 aprsenv t:300 $1"; }
check "the card: Back closes it, the radio as it was" "$(card "back t:300 rxtx")" "145500000/145500000|"
check "the card: another key closes it and does its job" "$(card "up t:300 rxtx")" "145512500/145512500|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
