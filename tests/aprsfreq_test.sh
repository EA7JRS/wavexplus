#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# Settings > Zones & region > APRS > Custom and IARU region defaults (src/ui.c, src/wx11.inc), on the PC (needs build/sim):
# picking Custom opens the entry, the frequency typed in kHz is the APRS frequency (kept in xplus.c's sector), out of
# 144-148 MHz is refused, Back with none typed goes back to the region default. Selecting an IARU region sets both
# AFSK 1200 and FSK 4800 defaults (R1: 144.800 / 432.500, R2: 144.390 / 433.025, R3: 144.390 / 432.500).
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_POKE="v0=0" $sim "$1 aprshz" /tmp/aprsfreq_test.rgb565 | grep -o 'aprs=[0-9]*' | tail -1; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "a preset: Europe 144.800"                "$(run 'setv:60,1')"                                   "aprs=144800000"
check "Custom: India's 144.630 typed"           "$(run 'setv:60,11 back back back back back back 1 4 4 6 3 0 ok')"   "aprs=144630000"
check "Custom: 145.525 typed"                   "$(run 'setv:60,11 back back back back back back 1 4 5 5 2 5 ok')"   "aprs=145525000"
check "out of 2 m (432.500): refused"          "$(run 'setv:60,11 back back back back back back 4 3 2 5 0 0 ok back')" "aprs=144390000"
check "out of range (50.000): refused, not kept" "$(run 'setv:60,11 back back back back back back 5 0 0 0 0 ok back')" "aprs=144390000"
check "Back with none typed: the first again"   "$(run 'setv:60,11 back back back back back back back')"            "aprs=144390000"
check "IARU R1 default AFSK 1200: 144.800"      "$(run 'setv:70,1')"                                   "aprs=144800000"
check "IARU R2 default AFSK 1200: 144.390"      "$(run 'setv:70,2')"                                   "aprs=144390000"
check "IARU R3 default AFSK 1200: 144.390"      "$(run 'setv:70,3')"                                   "aprs=144390000"
check "IARU R1 default FSK 4800: 432.500"       "$(run 'setv:70,1 setv:102,1')"                        "aprs=432500000"
check "IARU R2 default FSK 4800: 433.025"       "$(run 'setv:70,2 setv:102,1')"                        "aprs=433025000"
check "IARU R3 default FSK 4800: 432.500"       "$(run 'setv:70,3 setv:102,1')"                        "aprs=432500000"
check "FSK 4800 follows R1 -> R2 -> R1"         "$(run 'setv:70,1 setv:102,1 setv:70,2 setv:70,1')"    "aprs=432500000"
check "AFSK follows R1 -> R2 -> R1"             "$(run 'setv:70,1 setv:70,2 setv:70,1')"               "aprs=144800000"
check "Auto region + Europe TZ: 144.800"        "$(run 'setv:17,9')"                                   "aprs=144800000"
check "Auto region + Europe TZ + FSK: 432.500"  "$(run 'setv:17,9 setv:102,1')"                        "aprs=432500000"
check "Boot with R1 saved: 144.800"             "$(SIM_FLASH=/nonexistent SIM_POKE='v0=0,x156=1' $sim 'aprshz' /tmp/aprsfreq_test.rgb565 | grep -o 'aprs=[0-9]*' | tail -1)" "aprs=144800000"
check "FSK custom 434.850 kept on R1 -> R2"     "$(run 'setv:70,1 setv:102,1 back t:300 back t:300 hold:ok t:400 down down down down down ok t:300 down down ok back back back back back back 4 3 4 8 5 0 ok setv:70,2')" "aprs=434850000"
# EA7JRS: the APRS setup list is Settings > APRS (the sixth group); the app's key 9 no longer opens it, and from
# Settings the radio is not moved to the APRS frequency
V() { SIM_FLASH=/nonexistent SIM_POKE="v0=0" $sim "$1" /tmp/aprsfreq_test.rgb565 2>/dev/null; }
check "Settings > APRS: the radio stays where it was"  "$(V 'gpsat:36.53,-6.19 mycall back t:300 back t:300 vfo:434000000 t:500 hold:ok t:400 down down down down down ok t:400 rxtx')" "434000000/434000000|"
check "the APRS app does go to the APRS frequency"     "$(V 'gpsat:36.53,-6.19 mycall back t:300 back t:300 vfo:434000000 t:500 open:207 t:400 rxtx')" "144800000/144800000|"
check "FSK 4800 -> AFSK 1200 in R1: 144.800"    "$(run 'setv:70,1 setv:102,1 setv:102,0')"             "aprs=144800000"
[ $fails = 0 ] && echo "aprsfreq_test: all passed" || { echo "aprsfreq_test: $fails failed"; exit 1; }
