#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# Mode CW on the PC (needs build/sim): the mode button reaches it in the Analog list (FM, AM, SSB, CW), the receiver sits 700 Hz below the dial
# (the carrier gives a 700 Hz note), PTT keys it in the band plan's CW segment only, and the carrier stays up 0.8 s
# after the key is let go (semi break-in). "rfhz" prints the receiver's frequency, the mode (11 CW) and transmitting.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_POKE="v0=0,x156=$1" $sim "$2" /tmp/cw_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "SK1: FM, then the Analog list, 4 = CW"     "$(run 1 'vfo:144050000 sk1 t:200 4 t:200 rfhz')" "144049300 11 0|"
check "Analog list: SK1 again goes to DV (FM kept)" "$(run 1 'vfo:144050000 sk1 t:200 sk1 t:200 rfhz')" "144050000 0 0|"
check "Analog list: 3 = SSB"                      "$(run 1 'vfo:144050000 sk1 t:200 3 t:200 rfhz')" "144050000 9 0|"
check "SK1 from CW: the DV list (not CW again)"   "$(run 1 'vfo:144050000 setv:0,11 back sk1 t:200 rfhz')" "144049300 11 0|"
check "CW: the receiver 700 Hz below the dial"   "$(run 1 'vfo:432050000 vfomode:11 rfhz')" "432049300 11 0|"
check "CW: the key (P1) keys on 144.050 (Region 1)"       "$(run 1 'vfo:144050000 vfomode:11 pads:1 t:20 rfhz')" "144049300 11 1|"
check "CW: carrier kept 0.8 s after the key"     "$(run 1 'vfo:144050000 vfomode:11 pads:1 t:20 pads:0 t:20 t:500 rfhz')" "144049300 11 1|"
check "CW: back to receive after the hang"       "$(run 1 'vfo:144050000 vfomode:11 pads:1 t:20 pads:0 t:20 t:900 rfhz')" "144049300 11 0|"
check "CW: not in the beacon segment 144.450"    "$(run 1 'vfo:144450000 vfomode:11 pads:1 t:20 rfhz')" "144449300 11 0|"
check "CW: not in the FM simplex segment"        "$(run 1 'vfo:145500000 vfomode:11 pads:1 t:20 rfhz')" "145499300 11 0|"
check "FM: the receiver on the dial"             "$(run 1 'vfo:145500000 vfomode:0 rfhz')" "145500000 0 0|"
# EA7JRS 2.0.8: the sidetone, CW practice and the keyer. Settings rows: 104 CW keyer (1 iambic A, 2 B), 105 CW speed
# (2: 20 WPM, a dit 60 ms = 6 ticks), 106 CW paddles (0 P1/P2, 1 SK1/SK2, +2 reversed), 114 CW sidetone (0 Off, 1-3),
# 115 CW practice. "pads:N" the paddles held (bit 0 P1, 1 P2, 2 SK1, 3 SK2); "cwrun:ms" the key as runs of 10 ms
# ticks, down and up in turn; "side" the sidetone (hz/level, - off); "txst" transmitting
H='back t:50 back t:50'
check "sidetone Off: none while keying"            "$(run 1 'vfo:144050000 vfomode:11 pads:1 t:20 t:100 side txst')" "-|1|"
check "sidetone Mid: on with the key, off 0.5 s after it" "$(run 1 'vfo:144050000 vfomode:11 setv:114,2 back t:50 back t:50 pads:1 t:20 t:100 side pads:0 t:20 t:100 side t:500 side')" "700/2|700/2|-|"
check "sidetone: the CW pitch row's note, High (800 Hz = index 10)"    "$(run 1 'vfo:144050000 vfomode:11 setv:114,3 setv:111,10 back t:50 back t:50 pads:1 t:20 t:100 side')" "800/3|"
check "practice: the key sounds, nothing is sent"  "$(run 1 'vfo:144050000 vfomode:11 setv:115,1 back t:50 back t:50 pads:1 t:20 t:100 side txst pads:0 t:20 t:700 side')" "700/2|0|-|"
check "practice: also outside the CW segment"      "$(run 1 'vfo:145500000 vfomode:11 setv:115,1 back t:50 back t:50 pads:1 t:20 t:100 side txst')" "700/2|0|"
check "CW: PTT keys nothing (2.0.11)"             "$(run 1 'vfo:144050000 vfomode:11 PTT t:100 rfhz PTTUP')" "144049300 11 0|"
check "sidetone: not in FM"                        "$(run 1 'vfo:145500000 vfomode:0 setv:114,2 PTT t:100 side')" "-|"
check "keyer: P1 held: dits of 60 ms"              "$(run 1 "vfo:144050000 vfomode:11 setv:104,1 setv:105,2 $H pads:1 cwrun:300 txst")" "6,6,6,6,|1|"
check "keyer: P2 held: dashes of 180 ms"           "$(run 1 "vfo:144050000 vfomode:11 setv:104,1 setv:105,2 $H pads:2 cwrun:400")" "18,6,|"
check "keyer: both held (the squeeze): dit, dash in turn" "$(run 1 "vfo:144050000 vfomode:11 setv:104,1 setv:105,2 $H pads:3 cwrun:500")" "6,6,18,6,6,6,|"
check "keyer: SK1 / SK2, both held"                "$(run 1 "vfo:144050000 vfomode:11 setv:104,1 setv:105,2 setv:106,1 $H pads:12 cwrun:500")" "6,6,18,6,6,6,|"
check "keyer: paddles reversed: P1 the dash"       "$(run 1 "vfo:144050000 vfomode:11 setv:104,1 setv:105,2 setv:106,2 $H pads:1 cwrun:300")" "18,6,|"
check "keyer in practice: the same, not sent"      "$(run 1 "vfo:144050000 vfomode:11 setv:104,1 setv:105,2 setv:115,1 $H pads:3 cwrun:500 txst")" "6,6,18,6,6,6,|0|"
# EA7JRS: external straight key / accessory PTT on the PTT line (row 121 External key, 1 = Straight; "ptt:N" the line).
# Read raw -- a speaker-mic's PTT grounds this line, the same line the radio reads as PTT in FM.
check "external key (Straight): the PTT line keys CW"    "$(run 1 "vfo:144050000 vfomode:11 setv:121,1 $H ptt:1 t:30 rfhz")" "144049300 11 1|"
check "external key: carrier back to RX after the hang"  "$(run 1 "vfo:144050000 vfomode:11 setv:121,1 $H ptt:1 t:30 ptt:0 t:20 t:900 rfhz")" "144049300 11 0|"
check "external key Off: the PTT line keys nothing"      "$(run 1 "vfo:144050000 vfomode:11 $H ptt:1 t:30 rfhz")" "144049300 11 0|"
check "external key: not outside the CW segment"         "$(run 1 "vfo:145500000 vfomode:11 setv:121,1 $H ptt:1 t:30 rfhz")" "145499300 11 0|"

# EA7JRS: a self-keyed FM tone / CW (the CW beacon, fox, ARTS, the EAI beep) stays FM even on a digital (DMR) channel,
# so it never keys up a talk group (WaveX 1.8). "txkind:KIND[,AUTO]" sets the next PTT's kind as those features do;
# "txrf" prints whether the RF (FM) side keyed -- the DMR path keys the modem, not rf_tx_on, so txrf stays 0 there.
rund() { SIM_FLASH=/nonexistent SIM_POKE="v0=0,d=3136001" $sim "$1" /tmp/cw_test.rgb565 | tr -d '\n'; }
check "DMR channel: a voice PTT still transmits DMR"      "$(rund "vfo:433500000 vfomode:1 PTT t:50 txrf PTTUP")" "tx=0|"
check "DMR channel: a CW beacon / ARTS tone goes out FM"  "$(rund "vfo:433500000 vfomode:1 txkind:8,0 PTT t:50 txrf PTTUP")" "tx=1|"
check "DMR channel: CW A1A goes out FM"                   "$(rund "vfo:433500000 vfomode:1 txkind:16,0 PTT t:50 txrf PTTUP")" "tx=1|"
check "DMR channel: the EAI beep (exempt) goes out FM"    "$(rund "vfo:433000000 vfomode:1 txkind:0 PTT t:50 txrf PTTUP")" "tx=1|"
check "FM channel: a tone still transmits FM"             "$(rund "vfo:145500000 vfomode:0 txkind:8,0 PTT t:50 txrf PTTUP")" "tx=1|"
[ $fails -eq 0 ] && echo "cw_test: all passed" || echo "cw_test: $fails failed"
exit $fails
