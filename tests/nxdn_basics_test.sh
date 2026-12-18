#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# NXDN as NXDN radios are set up: no transmission without this radio's own NXDN ID (it went out as unit 1), and the
# talk group and RAN a transmission uses (on the VFO: the radio's, from Contacts; an NXDN channel's own are its talk
# group and RAN fields). Needs build/sim (it has no voice codec: with an ID set, that is what PTT says next).
sim=${SIM:-build/sim}; fails=0; n=0
run() { SIM_FLASH=/nonexistent $sim "$1" /tmp/nxdn_basics.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
check "no NXDN ID: PTT refused, and says why" "$(run "t:200 vfo:438000000 vfomode:2 t:300 PTT t:300 txwhy txst")" "Set_your_NXDN_ID|0|"
check "NXDN 9600 too" "$(run "t:200 vfo:438000000 vfomode:4 t:300 PTT t:300 txwhy")" "Set_your_NXDN_ID|"
check "with an ID: on to the next check (the simulator has no codec)" "$(run "t:200 nxid:1234 vfo:438000000 vfomode:2 t:300 PTT t:300 txwhy")" "No_voice_codec_installed|"
check "the VFO: the radio's talk group and RAN (1 and 1 to start)" "$(run "t:200 vfo:438000000 vfomode:2 t:300 nxnow")" "1/1|"
check "FM is not asked for an NXDN ID" "$(run "t:200 vfo:438000000 t:300 PTT t:300 txst")" "1|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
