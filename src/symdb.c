// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the APRS symbols' pictures, read from the data flash when one is drawn (symdb.h). Two bytes of RAM.
#include <string.h>
#include "symdb.h"
#include "flash.h"
static uint8_t state, count;	// state: 0 not looked yet, 1 there, 2 missing
int symdb_have(void)
{
	if (!state) {
		uint8_t h[16];
		state = 2;
		if (flash_read(FLASH_SYMS, h, sizeof h) && !memcmp(h, "WXSY", 4) && h[4] == SYMDB_FORMAT && h[5] == APRS_SYM_N && h[6] && h[6] < 255 &&
		    4096u + (uint32_t)h[6] * SYMDB_REC <= FLASH_SYMS_END - FLASH_SYMS) { count = h[6]; state = 1; }
	}
	return state == 1;
}
void symdb_reset(void) { state = 0; }
int symdb_index(int table, char c)
{
	uint8_t v;
	if (table < 0 || table > 2 || c < '!' || c > '~' || !symdb_have()) return -1;
	if (!flash_read(FLASH_SYMS + 16u + 94u * (uint32_t)table + (uint32_t)(c - '!'), &v, 1) || v >= count) return -1;
	return v;
}
int symdb_get(int index, symdb_sym_t *out)
{
	if (index < 0 || !symdb_have() || index >= count) return 0;
	return flash_read(FLASH_SYMS + 4096u + (uint32_t)index * SYMDB_REC, out, SYMDB_REC);
}
