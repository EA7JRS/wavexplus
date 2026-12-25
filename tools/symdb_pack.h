// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the APRS symbols' table (tools/aprs-symbols/aprs_syms.h, made by tools/gen_aprs_syms.py) as the package
// the radio keeps at FLASH_SYMS (src/symdb.h). One packer for the installer's blob (tools/syms_dump.c), the PC
// simulator and the tests.
#pragma once
#include <stdint.h>
#include <string.h>
#include "aprs-symbols/aprs_syms.h"
#define SYMDB_PACK_LEN (4096u + (unsigned)APRS_SYMS * 336u)
static inline uint32_t symdb_crc32(const uint8_t *p, uint32_t n)
{
	uint32_t c = 0xFFFFFFFFu;
	while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1))); }
	return ~c;
}
static inline uint32_t symdb_pack(uint8_t *o)	// o: SYMDB_PACK_LEN bytes; returns that length
{
	memset(o, 0xFF, SYMDB_PACK_LEN);
	memcpy(o + 16, aprs_sym_index, 3 * 94);
	for (unsigned i = 0; i < APRS_SYMS; i++) {
		uint8_t *r = o + 4096 + 336u * i; const aprs_symbol_t *s = &aprs_symbols[i];
		for (int k = 0; k < 16; k++) { r[2 * k] = (uint8_t)s->c[k]; r[2 * k + 1] = (uint8_t)(s->c[k] >> 8); r[32 + k] = s->a[k]; }
		memcpy(r + 48, s->px, sizeof s->px);
	}
	uint32_t len = SYMDB_PACK_LEN - 16u, crc = symdb_crc32(o + 16, len);
	memcpy(o, "WXSY", 4); o[4] = 1; o[5] = APRS_SYM_N; o[6] = (uint8_t)APRS_SYMS; o[7] = 0;
	for (int k = 0; k < 4; k++) { o[8 + k] = (uint8_t)(crc >> (8 * k)); o[12 + k] = (uint8_t)(len >> (8 * k)); }
	return SYMDB_PACK_LEN;
}
