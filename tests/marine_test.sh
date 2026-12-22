#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The Marine CH app (marvfo.inc): the channel groups INT / USA / CAN as marine radios have them (ITU-R RR Appendix 18;
# Icom IC-M94D's lists), a ship's own frequency on the duplex channels, the receive-only ones, channel 70 kept for DSC.
# Needs build/sim. "rxtx" prints where the radio listens and where PTT would send; setv:108,1 is TX range > Wide.
# The simulator starts in Region 2: the USA group; 0 goes on to CAN, then INT. The list opens on channel 16.
# EA7JRS (Manuel, 2026-12-22): open:256 now lands straight in the sea-walkie mode (on channel 16); the first OK opens
# the channel list. So every run is "open ... ok" to reach the list, then navigates it; the down counts are distances
# in the INT list order from channel 16.
sim=${SIM:-build/sim}; fails=0; n=0
run() { SIM_FLASH=/nonexistent $sim "$1" /tmp/marine_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
D="down t:30"; U="up t:30"; INT="0 t:50 0 t:50"
downs() { i=0; o=""; while [ $i -lt $1 ]; do o="$o $D"; i=$((i+1)); done; echo "$o"; }
check "USA: channel 16, simplex" "$(run "open:256 t:300 ok t:300 ok t:400 rxtx")" "156800000/156800000|"
check "USA: channel 20 is duplex: heard on 161.600, sent on 157.000" "$(run "open:256 t:300 ok t:300 $D $D $D $D ok t:400 rxtx")" "161600000/157000000|"
check "USA: 1020, the ship's frequency simplex" "$(run "open:256 t:300 ok t:300 $D $D $D $D $D ok t:400 rxtx")" "157000000/157000000|"
check "INT: channels 12 and 14 are simplex (port operations)" "$(run "open:256 t:300 ok t:300 $INT $U $U $U $U ok t:400 rxtx open:256 t:300 ok t:300 $D $D ok t:400 rxtx")" "156600000/156600000|156700000/156700000|"
check "INT: channel 88 is simplex, 157.425 (not AIS 2)" "$(run "open:256 t:300 ok t:300 $INT $(downs 45) ok t:400 rxtx")" "157425000/157425000|"
check "INT: 2019 is a coast frequency: PTT refused" "$(run "setv:108,1 open:256 t:300 ok t:300 $INT $D $D $D $D $D ok t:400 rxtx PTT t:300 txst")" "161550000/161550000|0|"
check "INT: channel 19 with TX range Wide: sent on the ship's 156.950" "$(run "setv:108,1 open:256 t:300 ok t:300 $INT $D $D $D ok t:400 rxtx PTT t:300 txst")" "161550000/156950000|1|"
check "INT: channel 70 is for DSC: no voice" "$(run "setv:108,1 open:256 t:300 ok t:300 $INT $(downs 67) ok t:400 rxtx PTT t:300 txst")" "156525000/156525000|0|"
check "INT: channels 75 and 76 at 1 W, 74 as set" "$(run "setv:108,1 open:256 t:300 ok t:300 $INT $(downs 62) ok t:400 rxtx txcap open:256 t:300 ok t:300 $D ok t:400 txcap")" "156775000/156775000|0|0|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
