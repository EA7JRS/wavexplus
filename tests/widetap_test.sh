#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# TETRA phase 1: Radio check > 9, the discriminator at 32 kHz. "wtap" prints the tap on / its page running / kS/s
# (the simulator gives one half a radio tick: 25 kS/s), "hz" where the radio listens.
sim=${SIM:-build/sim}; fails=0; n=0
run() { SIM_FLASH=/nonexistent $sim "$1" /tmp/widetap_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
R="gps open:219 t:300"
check "off until asked"                  "$(run "$R wtap")" "0/0/0|"
check "9: on, counting"                  "$(run "$R 9 t:3000 wtap")" "1/1/25|"
check "Back: off, the same frequency"     "$(run "$R hz 9 t:2000 back t:1500 wtap hz")" "146520000|0/0/25|146520000|"
check "to the home screen another way: off" "$(run "$R 9 t:2000 open:-1 t:1500 wtap")" "0/0/25|"
check "the other keys do nothing there"   "$(run "$R 9 t:1000 ok 1 0 t:1000 wtap")" "1/1/25|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
