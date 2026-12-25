// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: write the APRS symbols' package (tools/symdb_pack.h) to a file, for the web installer (tools/make_flasher.py).
#include <stdio.h>
#include "symdb_pack.h"
int main(int argc, char **argv)
{
	static uint8_t o[SYMDB_PACK_LEN];
	if (argc < 2) return 1;
	uint32_t n = symdb_pack(o);
	FILE *f = fopen(argv[1], "wb"); if (!f) return 1;
	fwrite(o, 1, n, f); fclose(f);
	fprintf(stderr, "symbols: %d, %u bytes\n", APRS_SYMS, n);
	return 0;
}
