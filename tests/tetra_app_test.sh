#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The TETRA app (tetra_ui.inc): navigation and the key entry, with a made-up network (tetrademo). "tetradbg" prints
# screen(TV_MAIN 0, MENU 1, GROUPS 2, KEY 3, SEARCH 4, MEM 5) / selected group SSI / cipher (0 none..3 TEA3).
sim=${SIM:-build/sim}; fails=0; n=0
run() { SIM_FLASH=/nonexistent $sim "$1" /tmp/tetra_app_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
P="gps open:263 t:100 tetrademo t:100"
check "opens on the main screen"        "$(run "$P tetradbg")" "0/0/2|"
check "OK: menu"                        "$(run "$P ok tetradbg")" "1/0/2|"
check "menu OK on Groups: the list"     "$(run "$P ok ok tetradbg")" "2/100601/2|"
check "Down moves the group cursor"     "$(run "$P ok ok down tetradbg")" "2/100701/2|"
check "Back from groups: the main"      "$(run "$P ok ok back tetradbg")" "0/0/2|"
check "*: the encryption key"           "$(run "$P * tetradbg")" "3/0/2|"
check "cipher cycles: one # -> TEA3"    "$(run "$P * # tetradbg")" "3/0/3|"
check "cipher cycles: two # -> none"    "$(run "$P * # # tetradbg")" "3/0/0|"
check "#: search from the main"         "$(run "$P # tetradbg")" "4/0/2|"
check "menu Down x3, OK: memories"      "$(run "$P ok down down down ok tetradbg")" "5/0/2|"
check "key store, country and Spanish operator" "$(run "$P tetrakey")" "1/2/A1/Suiza/ADIF (rail)|"
check "roaming by location: Madrid -> Spain"    "$(run "$P tetrahere:4041680,-370380")" "1/214/Espana|"
echo "$n checks, $fails failed"; [ $fails = 0 ]
# EA7JRS (phase 4): the key store (xplus) and the country
# (appended)
