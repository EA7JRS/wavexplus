#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# WAVE-X+ DM-32: builds tests/fuzz_dig.c four ways with the address and undefined-behaviour sanitizers and runs them.
#   sh tests/fuzz_dig.sh [calls per mode] [seed] [hotspot rounds]
set -e
cd "$(dirname "$0")/.."
mkdir -p build
F="-g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -w -Isrc"
gcc $F -DFUZZ_AIR -DM17_TEST -DNXDN_TEST -DYSF_TEST -o build/fuzz_air tests/fuzz_dig.c src/m17.c src/m17meta.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/nxdn.c src/nxdntx.c src/nxdnfec.c src/ambe.c src/golay_soft.c src/conceal.c src/ysf.c src/ysf_gps.c src/ysftx.c src/p25fec.c -lm
gcc $F -DFUZZ_DSTAR -DDSTAR_TEST -o build/fuzz_dstar tests/fuzz_dig.c src/dstar.c src/fsk4.c src/golay_soft.c src/dprs.c src/ax25.c src/fx25.c src/il2p.c src/mbe/*.c -lm
gcc $F -DFUZZ_P25 -DP25_AIRTEST -o build/fuzz_p25 tests/fuzz_dig.c src/p25.c src/fsk4.c src/p25fec.c src/golay_soft.c src/conceal.c src/mini.c -lm
gcc $F -DFUZZ_HOTSPOT -o build/fuzz_hotspot tests/fuzz_dig.c src/rf/dmrFec.c src/rf/dmr_lc.c src/rf/dmrDataFrame.c src/mini.c -lm
export ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1
./build/fuzz_hotspot "${3:-200000}" "${2:-1}"
./build/fuzz_air "${1:-6}" "${2:-1}"
./build/fuzz_dstar "${1:-6}" "${2:-1}"
./build/fuzz_p25 "${1:-6}" "${2:-1}"
