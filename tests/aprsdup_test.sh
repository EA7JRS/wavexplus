#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# APRS messages heard again, on the PC (needs build/sim): the same number and text is a repeat, kept once; the same
# number with another text is a new one (the sender's radio started its numbers again). "apmsg": the APRS messages' count and newest.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_APRS="$1" $sim "t:500 mycall aprsenv $2 apmsg" /tmp/aprsdup_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
P="EA1ZZ>APRS::N0CALL-9 :"
check "a message"                              "$(run "${P}hola{1")" "1 EA1ZZ hola|"
check "  again, the same: a repeat"            "$(run "${P}hola{1|${P}hola{1")" "1 EA1ZZ hola|"
check "  the same number, another text: new"   "$(run "${P}hola{1|${P}adios{1")" "2 EA1ZZ adios|"
check "  the same text, another number: new"   "$(run "${P}73{1|${P}73{2")" "2 EA1ZZ 73|"
check "  from another station: new"            "$(run "${P}73{1|EA2ZZ>APRS::N0CALL-9 :73{1")" "2 EA2ZZ 73|"
check "no number, twice at once: a repeat"     "$(run "${P}hola|${P}hola")" "1 EA1ZZ hola|"
check "  again 40 s later: new"                "$(run "${P}hola" "t:40000 aprsenv")" "2 EA1ZZ hola|"
check "a number, again 10 min later: a repeat" "$(run "${P}hola{1" "t:600000 aprsenv")" "1 EA1ZZ hola|"
[ $fails -eq 0 ] && echo "aprsdup_test: all passed" || echo "aprsdup_test: $fails failed"
exit $fails
