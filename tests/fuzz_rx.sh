#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# WAVE-X+ DM-32: builds tests/fuzz_rx.c with the address and undefined-behaviour sanitizers and runs it.
#   sh tests/fuzz_rx.sh [rounds per reader] [seed] [one reader]
set -e
cd "$(dirname "$0")/.."
SRC=$(make -s print-FUZZ_SRC)
mkdir -p build/fz
F="-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -w -Isrc ${FUZZ_HALT:+-fno-sanitize-recover=undefined}"
for f in $SRC; do
	o=build/fz/$(echo "$f" | tr '/' '_' | sed 's/\.c$/.o/')
	if [ ! -f "$o" ] || [ "$f" -nt "$o" ]; then echo "gcc $F -Dmain=sim_main -c $f -o $o"; fi
done | xargs -P "$(nproc)" -I{} sh -c '{}'
gcc $F -c tests/fuzz_rx.c -o build/fz_main.o
gcc -fsanitize=address,undefined -o build/fuzz_rx build/fz_main.o build/fz/*.o -lm
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1 ./build/fuzz_rx "${1:-20000}" "${2:-1}" ${3:+"$3"}
