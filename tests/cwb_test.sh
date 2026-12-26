#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The CW beacon, the fox and ARTS (src/cwb.inc, the CW keyer's second page): picking a mode starts nothing. It sends by
# itself only once started with * and "Start ...?" answered with OK; * again or another mode stops it; # sends once.
# (2.1.23: two presses of a side key on the Mode row used to leave the radio transmitting every minute.)
# Each case: the transmissions in 80 s with the app open on 434.000 MHz, as "count@frequency".
sim=${SIM:-build/sim}; fails=0; n=0
P="gpsat:36.53,-6.19 mycall vfo:434000000 open:225 t:400 down down down down t:300"
T="t:20000 t:20000 t:20000 t:20000 txn"
run() { SIM_FLASH=/nonexistent $sim "$P $1 $T" /tmp/cwb_test.raw 2>/dev/null; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
check "nothing picked: nothing sent"                         "$(run '')"                              "0@0|"
check "the beacon picked (P2), not started: nothing sent"    "$(run 'p2 t:300')"                      "0@0|"
check "the fox picked (P2 twice), not started: nothing sent" "$(run 'p2 t:200 p2 t:300')"             "0@0|"
check "ARTS picked (P1), not started: nothing sent"          "$(run 'p1 t:300')"                      "0@0|"
check "the fox, * and OK: it sends by itself"                "$(run 'p2 t:200 p2 t:300 * t:300 ok t:300')" "2@434000000|"
check "the beacon, * and OK: it sends by itself"             "$(run 'p2 t:300 * t:300 ok t:300')"     "2@434000000|"
check "* and then another key: not started"                  "$(run 'p2 t:200 p2 t:300 * t:300 5 t:300')" "0@0|"
check "* and then Up: not started"                           "$(run 'p2 t:200 p2 t:300 * t:300 up t:300')" "0@0|"
check "started, then * again: stopped"                       "$(run 'p2 t:200 p2 t:300 * t:300 ok t:300 * t:300')" "0@0|"
check "started, then another mode: stopped"                  "$(run 'p2 t:200 p2 t:300 * t:300 ok t:300 p2 t:300')" "0@0|"
check "* with nothing picked: nothing to start"              "$(run '* t:300 ok t:300')"              "0@0|"
check "# sends once, started or not"                         "$(run 'p2 t:200 p2 t:300 # t:300')"     "1@434000000|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
