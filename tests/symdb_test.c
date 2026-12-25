// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the APRS symbols' pictures moved from the program to the data flash (src/symdb.c). The package the web
// installer writes (tools/syms_dump.c -> the file given) must hold every picture as the table it is made from, and
// the radio's reader must give them back the same; a radio without the package, or with one cut short, has none.
//   symdb_test build/aprs_syms.bin
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "flash.h"
#include "symdb.h"
#include "../tools/symdb_pack.h"	// (the table, aprs_sym_index and aprs_symbols, and the packer)
#define PKG_FNV 0x21aae63cu		// the package made from the pictures of 2.1.20 (tools/aprs-symbols/aprs_syms.h, unchanged since)
static uint8_t img[FLASH_SYMS_END - FLASH_SYMS];	// a fake data flash: the symbols' area
static long reads;
int flash_read(uint32_t addr, void *buf, uint32_t len)
{
	reads++;
	if (addr < FLASH_SYMS || addr + len > FLASH_SYMS_END) { memset(buf, 0xFF, len); return 1; }
	memcpy(buf, img + (addr - FLASH_SYMS), len);
	return 1;
}
static int checks, bad;
static void check(int ok, const char *what) { checks++; if (!ok) bad++; printf("%s %s\n", ok ? "ok  " : "FAIL", what); }
static uint32_t fnv(const uint8_t *p, size_t n) { uint32_t h = 2166136261u; while (n--) h = (h ^ *p++) * 16777619u; return h; }
static int same(int idx)	// the radio's reader against the table
{
	symdb_sym_t s; const aprs_symbol_t *t = &aprs_symbols[idx];
	if (!symdb_get(idx, &s)) return 0;
	for (int k = 0; k < 16; k++) if ((s.c[2 * k] | s.c[2 * k + 1] << 8) != t->c[k] || s.a[k] != t->a[k]) return 0;
	return !memcmp(s.px, t->px, sizeof t->px);
}
int main(int argc, char **argv)
{
	static uint8_t pkg[sizeof img]; long n = 0;
	FILE *f = argc > 1 ? fopen(argv[1], "rb") : 0; if (!f) { printf("FAIL no package\n"); return 1; }
	n = (long)fread(pkg, 1, sizeof pkg, f); fclose(f);
	static uint8_t ref[SYMDB_PACK_LEN];
	check(n == (long)symdb_pack(ref) && !memcmp(pkg, ref, (size_t)n), "the installer's package is the packer's, byte for byte");
	check(n <= (long)sizeof img && n == 4096 + APRS_SYMS * SYMDB_REC && sizeof(symdb_sym_t) == SYMDB_REC, "it fits its area of the data flash; a picture is 336 bytes");
	check(!memcmp(pkg, "WXSY", 4) && pkg[4] == SYMDB_FORMAT && pkg[5] == APRS_SYM_N && pkg[6] == APRS_SYMS, "header: format, side and count");
	{ uint32_t crc = pkg[8] | pkg[9] << 8 | (uint32_t)pkg[10] << 16 | (uint32_t)pkg[11] << 24, len = pkg[12] | pkg[13] << 8 | (uint32_t)pkg[14] << 16 | (uint32_t)pkg[15] << 24;
	  check(len == (uint32_t)n - 16 && crc == symdb_crc32(pkg + 16, len), "header: length and CRC-32 of the rest"); }
	printf("     package FNV %08x\n", fnv(pkg, (size_t)n));
	check(fnv(pkg, (size_t)n) == PKG_FNV, "the pictures are those of 2.1.20 (a new set: check them on the simulator, then set PKG_FNV)");

	memset(img, 0xFF, sizeof img); symdb_reset();
	check(!symdb_have() && symdb_index(0, '>') < 0 && !symdb_get(0, &(symdb_sym_t){ 0 }), "a radio without the package: no pictures");
	memcpy(img, pkg, (size_t)n);
	check(!symdb_have(), "(it does not look again by itself)");
	symdb_reset();
	check(symdb_have(), "after the installer wrote it: there");
	int ok = 1, pics = 0;
	for (int t = 0; t < 3; t++) for (int c = '!'; c <= '~'; c++) {
		int want = aprs_sym_index[t][c - '!'], got = symdb_index(t, (char)c);
		if (want == 255 ? got != -1 : got != want) ok = 0;
		if (got >= 0) { pics++; if (!same(got)) ok = 0; }
	}
	printf("     %d codes with a picture\n", pics); check(ok && pics >= APRS_SYMS, "every code of the three tables: the same picture as before, or none as before");
	ok = 1; for (int i = 0; i < APRS_SYMS; i++) if (!same(i)) ok = 0;
	check(ok, "all the pictures read back the same: colours, alphas and pixels");
	check(symdb_index(0, '>') >= 0 && symdb_index(1, '>') >= 0 && symdb_index(2, 'S') >= 0 && symdb_index(0, 'M') < 0 && symdb_index(1, 'K') < 0, "car, alternate car and overlay S have a picture; the brand logos (/M, \\K) have none");
	check(symdb_index(3, '>') < 0 && symdb_index(-1, '>') < 0 && symdb_index(0, ' ') < 0 && symdb_index(0, 127) < 0 && !symdb_get(APRS_SYMS, &(symdb_sym_t){ 0 }) && !symdb_get(-1, &(symdb_sym_t){ 0 }), "out of range: none");
	{ long r0 = reads; symdb_sym_t s; int i = symdb_index(0, '>'); symdb_get(i, &s); check(reads - r0 == 2, "one symbol costs two reads of the flash"); }

	memset(img, 0xFF, 4096); symdb_reset();		// the installer blanks the header first
	check(!symdb_have() && symdb_index(0, '>') < 0, "a write cut short (header blank): no pictures, no half set");
	memcpy(img, pkg, 4096); img[4] = 2; symdb_reset();
	check(!symdb_have(), "a package of another format: not used");
	img[4] = 1; img[6] = 255; symdb_reset();
	check(!symdb_have(), "a count that cannot be: not used");
	img[6] = APRS_SYMS; img[16 + ('>' - '!')] = (uint8_t)APRS_SYMS; symdb_reset();
	check(symdb_have() && symdb_index(0, '>') < 0, "an index past the count: no picture, nothing read outside");
	printf("%d checks, %d failed\n", checks, bad);
	return bad != 0;
}
