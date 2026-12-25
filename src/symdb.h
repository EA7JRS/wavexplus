// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the APRS symbols' pictures in the data flash at FLASH_SYMS (they were 63 KB of program flash). The web
// installer writes the package when the radio connects and lacks it (tools/flasher-template.html, port.c 'y').
// Package: sector 0 = "WXSY", format (1), side (24), symbols, 0, CRC-32 and length of what follows the header (u32
// each), then the index [3][94] (primary, alternate, overlay characters; 255 none); from sector 1, the symbols, each
// 16 colours (RGB565, low byte first), 16 alphas (0..15) and 24 x 24 pixels of 4 bits, low nibble first.
#pragma once
#include <stdint.h>
#define APRS_SYM_N 24
#define SYMDB_FORMAT 1
#define SYMDB_REC (32 + 16 + APRS_SYM_N * APRS_SYM_N / 2)	// 336 bytes
typedef struct { uint8_t c[32]; uint8_t a[16]; uint8_t px[APRS_SYM_N * APRS_SYM_N / 2]; } symdb_sym_t;
int symdb_have(void);				// 1: the package is in the radio
void symdb_reset(void);				// look again (the installer wrote or blanked the header)
int symdb_index(int table, char c);		// table 0 primary, 1 alternate, 2 overlay characters; -1: no picture
int symdb_get(int index, symdb_sym_t *out);	// 1 read
