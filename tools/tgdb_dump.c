// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: turn the compiled talkgroup table (src/tgs_db.inc) into the data-flash blob the radio reads from FLASH_TGDB.
// Blob: "WXTG"(4), count u32, pool_off u32, reserved u32, then count {id u32, name-off u32} sorted by id, then the pool.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "tgs_db.inc"
static void w32(FILE *f, uint32_t v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); fputc((v >> 16) & 255, f); fputc((v >> 24) & 255, f); }
int main(int argc, char **argv)
{
	(void)&tgs_db_find;		// (the .inc's search is unused here)
	if (argc < 2) return 1;
	FILE *f = fopen(argv[1], "wb"); if (!f) return 1;
	uint32_t n = (uint32_t)NTGS_DB, pool_off = 16u + n * 8u;
	fwrite("WXTG", 1, 4, f); w32(f, n); w32(f, pool_off); w32(f, 0);
	for (uint32_t i = 0; i < n; i++) { w32(f, tgs_db[i].id); w32(f, tgs_db[i].off); }
	fwrite(tgs_db_pool, 1, sizeof tgs_db_pool, f);
	fclose(f);
	fprintf(stderr, "tgdb: %u talkgroups, %u bytes\n", n, pool_off + (uint32_t)sizeof tgs_db_pool);
	return 0;
}
