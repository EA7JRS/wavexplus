// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "flash.h"
#define tgs_db_find ref_find	// the original compiled-in search, as the reference
#include "tgs_db.inc"
#undef tgs_db_find
#include "tgdb.h"		// the flash-backed tgs_db_find (from tgdb.c)
static uint8_t *blob; static long blobsz;
int flash_read(uint32_t addr, void *buf, uint32_t len)	// a fake data flash holding the blob at FLASH_TGDB
{
	memset(buf, 0, len);
	if (addr < FLASH_TGDB) return 1;
	long a = (long)(addr - FLASH_TGDB);
	if (a >= blobsz) return 1;
	long c = blobsz - a; if ((long)len < c) c = len;
	memcpy(buf, blob + a, (size_t)c);
	return 1;
}
int main(int argc, char **argv)
{
	(void)argc;
	FILE *f = fopen(argv[1], "rb"); if (!f) { printf("no blob\n"); return 1; }
	fseek(f, 0, SEEK_END); blobsz = ftell(f); fseek(f, 0, SEEK_SET);
	blob = malloc((size_t)blobsz); if (fread(blob, 1, (size_t)blobsz, f) != (size_t)blobsz) return 1; fclose(f);
	int checks = 0, bad = 0;
	for (int i = 0; i < NTGS_DB; i++) {
		uint32_t id = tgs_db[i].id;
		const char *r = ref_find(id), *g = tgs_db_find(id);
		checks++;
		if (!r || !g || strcmp(r, g)) { bad++; if (bad <= 5) printf("MISMATCH id=%u ref='%s' got='%s'\n", id, r ? r : "(null)", g ? g : "(null)"); }
	}
	uint32_t miss[] = { 0, 4u, 999999u, 0xFFFFFFFFu };
	for (unsigned k = 0; k < sizeof miss / sizeof miss[0]; k++) { checks++; if ((ref_find(miss[k]) != 0) != (tgs_db_find(miss[k]) != 0)) { bad++; printf("MISS-MISMATCH id=%u\n", miss[k]); } }
	printf("tgdb_test: %d checks, %d mismatches\n", checks, bad);
	return bad ? 1 : 0;
}
