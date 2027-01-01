// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+ DM-32: the text with the UV-32s (wxtext.c), what it hands the transmitter. The symbols of a message, chunk
// by chunk, against those the code made when its queue held a symbol a byte (taken with that queue made large enough:
// with its 8192 a message of two packets, 10368 symbols, went over its own start). 2.1.43: the queue holds bits.
//   gcc -O1 -w -Isrc -o build/wxtext_test tests/wxtext_test.c src/inbox.c src/mini.c && build/wxtext_test
#include <stdio.h>
#include <stdint.h>
#include "../src/wxtext.c"
int flash_read(uint32_t a, void *b, uint32_t n) { (void)a; (void)b; (void)n; return 0; }
int flash_save(uint32_t a, const void *b, uint32_t n) { (void)a; (void)b; (void)n; return 1; }
static int fails, oks;
static void chk(const char *what, int ok) { if (ok) oks++; else { fails++; printf("FAIL %s\n", what); } }
int main(void)
{
	static const struct { int len, chunks; uint32_t hash, first; } want[] = {	// (in this order: the polarity turns with each message)
		{ 1, 36, 0xA82BF353u, 0xFFFFF555 }, { 10, 36, 0x0FBA9A71u, 0x55555FFF }, { 25, 36, 0xCDEDAD11u, 0xFFFFF555 },
		{ 26, 72, 0xFE57C2D5u, 0x55555FFF }, { 37, 72, 0xBECA9F41u, 0xFFFFF555 }, { 50, 72, 0xAF7A633Bu, 0x55555FFF },
	};
	wxtext_init(7);
	for (unsigned k = 0; k < sizeof want / sizeof want[0]; k++) {
		int len = want[k].len; char t[64], what[96];
		for (int i = 0; i < len; i++) t[i] = (char)('A' + (i * 7 + (int)k) % 26);
		t[len] = 0;
		wxt.sending = 0; wxtext_send(t);
		int go = 0; for (int j = 0; j < 200 && !go; j++) go = wxtext_poll(100, 0);
		uint32_t h = 2166136261u, first = 0; int n = 0, r; uint8_t o[36];
		while ((r = wxtext_chunk(o)) != 0) {
			if (!n) first = (uint32_t)o[0] << 24 | (uint32_t)o[1] << 16 | (uint32_t)o[2] << 8 | o[3];
			for (int i = 0; i < 36; i++) { h ^= o[i]; h *= 16777619u; }
			n++; if (r == 2) break;
		}
		snprintf(what, sizeof what, "%d characters: %d chunks (want %d), the same symbols as before", len, n, want[k].chunks);
		chk(what, go && n == want[k].chunks && h == want[k].hash);
		snprintf(what, sizeof what, "%d characters: it starts with its preamble (%08X)", len, first);
		chk(what, first == want[k].first);
		chk("nothing more once it is all sent", wxtext_chunk(o) == 0);
	}
	printf(fails ? "FAILED: %d\n" : "wxtext: %d checks, 0 failed\n", fails ? fails : oks);
	return fails != 0;
}
