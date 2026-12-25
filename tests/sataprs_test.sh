#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# APRS through a satellite, in the simulator. The satellites are the ones the installer writes (tools/test_sats.mjs
# packs the sector: ISS, SO-50, ISS APRS, SO-131), at Cadiz during an ISS pass (25 December 2026, 01:33 UTC).
# "aprshz" prints the APRS frequency in use, "bcn" what the last beacon said, "txn" how many transmissions and where.
sim=${SIM:-build/sim}; fails=0; n=0; img=/tmp/sataprs_flash.bin
node tools/test_sats.mjs /tmp/sataprs_sector.bin >/dev/null || { echo "FAIL the installer's sector"; exit 1; }
python3 -c "
s = open('/tmp/sataprs_sector.bin', 'rb').read(); b = bytearray(b'\xff' * 0x1000000); b[0xFB0000:0xFB0000 + len(s)] = s; open('$img', 'wb').write(b)"
run() { SIM_FLASH=$img $sim "$1" /tmp/sataprs_test.rgb565 2>/dev/null | tr '\n' ' ' | sed 's/ $//'; }
check() { n=$((n+1)); if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1"; echo "  got  $2"; echo "  want $3"; fails=$((fails+1)); fi; }
S="gpsat:36.53,-6.19 utc:261225013300 mycall open:208 t:20000"	# the list by the next pass: ISS, SO-131, ISS APRS, SO-50
A="$S down down ok t:1500"					# ISS APRS, its page
ground=$(run "$S aprshz")
check "following ISS APRS: the APRS frequency is its uplink, with the Doppler" "$(run "$A ok t:3000 aprshz")" "aprs=145821720|"
check "P2 sends the beacon up on it" "$(run "$A ok t:3000 p2 t:300 bcn txn")" "Beacon_sent|1@145821720|"
check "not followed yet: P2 sends nothing" "$(run "$A p2 t:300 bcn txn")" "none|0@0|"
check "OK again stops it: the APRS frequency of Settings is back" "$(run "$A ok t:3000 ok t:300 aprshz")" "$ground"
check "Back with it followed: the home screen, still through the satellite (Doppler active, as the voice ones)" "$(run "$A ok t:3000 back t:300 aprshz")" "aprs=145821720|"
check "the satellite sets: the tracking ends and the APRS frequency of Settings is back" "$(run "$A ok t:3000 back t:2500 run:700 t:3000 aprshz")" "$ground"
check "a voice satellite (ISS): APRS stays where it was, P2 sends nothing" "$(run "$S ok t:1500 ok t:3000 p2 t:300 aprshz bcn")" "${ground}none|"
check "the frequency of Settings is on the ground" "$(case "$ground" in aprs=1458*) echo sat;; aprs=14*) echo ground;; *) echo "$ground";; esac)" "ground"
echo "$n checks, $fails failed"; [ $fails = 0 ]
