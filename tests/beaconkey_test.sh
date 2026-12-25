#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# "APRS beacon" as a key's job (Settings > Keys): a beacon by hand from the home screen. "bcn" prints what the last
# beacon said ("none": not tried). setv:54 SK1 key, 41 SK2 key (its own list, 8), 56 SK2 hold, 57 P1 hold, 58 P2 hold: 22 is the beacon.
sim=${SIM:-build/sim}; fails=0; n=0
run() { SIM_FLASH=/nonexistent $sim "$1" /tmp/beaconkey_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
S="gpsat:36.53,-6.19 mycall"; H="back t:300 back t:300"
check "P2 held" "$(run "$S setv:58,22 $H hold:p2 bcn")" "Beacon_sent|"
check "P1 held" "$(run "$S setv:57,22 $H hold:p1 bcn")" "Beacon_sent|"
check "SK2 held" "$(run "$S setv:56,22 $H hold:sk2 bcn")" "Beacon_sent|"
check "SK2 pressed" "$(run "$S setv:41,8 $H sk2 bcn")" "Beacon_sent|"
check "SK1 pressed" "$(run "$S setv:54,22 $H sk1 bcn")" "Beacon_sent|"
check "back on the frequency it was on" "$(run "$S vfo:145500000 setv:58,22 $H hold:p2 bcn rxtx")" "Beacon_sent|145500000/145500000|"
check "P2 pressed short sends nothing" "$(run "$S setv:58,22 $H tap:p2 bcn")" "none|"
check "not assigned: nothing" "$(run "$S $H hold:p2 bcn")" "none|"
check "no callsign: it says so" "$(run "gpsat:36.53,-6.19 setv:58,22 $H hold:p2 bcn")" "Set_your_callsign_first|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
