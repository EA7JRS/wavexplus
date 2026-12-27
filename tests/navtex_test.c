// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// NAVTEX / SITOR-B: the CCIR 476 character set and round trip, the interleave, and a whole message modulated at 100 baud
// (1615 / 1785 Hz) and read back. The vectors match the app's SelfTest.kt (testNavtex).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "navtex.h"

static int fails, n;
static void check(const char *name, int ok) { n++; if (!ok) { printf("FAIL %s\n", name); fails++; } else printf("ok   %s\n", name); }

// modulate a code stream: 7 bits per code, least significant first, mark (1) = centre + 85 Hz, 8 kHz, continuous phase
static void send(const int *stream, int ns, double center, double sigma)
{
	static int16_t pcm[800000]; int np = 0;
	unsigned rnd = 12345; double ph = 0, spb = 80.0;	// 8000 / 100
	for (int i = 0; i < 1600; i++) { rnd = rnd * 1103515245u + 12345u; pcm[np++] = (int16_t)(sigma * 2000 * (((rnd >> 8 & 0xFFFF) / 65536.0) - 0.5)); }
	long total = (long)(ns * 7 * spb);
	for (long s = 0; s < total; s++) {
		int code = stream[(int)(s / spb) / 7];
		int mark = (code >> ((s / (long)spb) % 7)) & 1;
		ph += 2 * M_PI * (center + (mark ? 85 : -85)) / 8000;
		rnd = rnd * 1103515245u + 12345u;
		pcm[np++] = (int16_t)(2000 * (0.5 * sin(ph) + sigma * (((rnd >> 8 & 0xFFFF) / 65536.0) - 0.5)));
	}
	for (int i = 0; i < 1600; i++) pcm[np++] = 0;
	for (int i = 0; i < np; i += 256) navtex_samples(pcm + i, np - i < 256 ? np - i : 256);
}

int main(void)
{
	int valid = 0; for (int c = 0; c < 128; c++) if (navtex_valid(c)) valid++;
	check("ccir476: 35 valid codes", valid == 35);
	check("ccir476: 0x47 is A / -", navtex_char(0x47, 0) == 'A' && navtex_char(0x47, 1) == '-');

	int codes[400]; int nc = navtex_text_to_codes("ZCZC GA05\r\nGALE 8 AT 36-07.5N 005-21.2W\r\nNNNN\r\n", codes, 400);
	char back[400]; int bi = 0, figs = 0;
	for (int i = 0; i < nc; i++) { if (codes[i] == 0x5a) figs = 0; else if (codes[i] == 0x36) figs = 1; else back[bi++] = navtex_char(codes[i], figs); }
	back[bi] = 0;
	check("ccir476 round trip", !strcmp(back, "ZCZC GA05\r\nGALE 8 AT 36-07.5N 005-21.2W\r\nNNNN\r\n"));

	int two[2] = { 0x47, 0x4b }, il[64]; int nil = navtex_interleave(two, 2, il, 2, 1);
	check("sitor-b interleave", nil >= 12 && il[0] == 0x66 && il[1] == 0x0f && il[4] == 0x47 && il[9] == 0x47 && il[6] == 0x4b && il[11] == 0x4b);

	// a whole message, clean, decoded from audio
	navtex_start();
	const char *msg = "ZCZC GA05\r\nTARIFA NAVTEX NAV WARNING 123/26\r\nWRECK IN 36-07.5N 005-21.2W. VESSELS KEEP CLEAR 1 MILE.\r\nNNNN\r\n";
	nc = navtex_text_to_codes(msg, codes, 400);
	static int stream[1200]; int nstream = navtex_interleave(codes, nc, stream, 60, 30);
	navtex_tick_s(1);
	send(stream, nstream, 1700.0, 0.0);
	navtex_tick_s(2);
	check("navtex clean: one message", nnavtex == 1);
	if (nnavtex == 1) {
		check("  header G / A / 5, nothing lost", navtex_list[0].station == 'G' && navtex_list[0].subject == 'A' && navtex_list[0].number == 5 && !navtex_list[0].lost_header && !navtex_list[0].lost_trailer);
		check("  text starts with TARIFA", !strncmp(navtex_list[0].text, "TARIFA NAVTEX", 13));
	}

	// with noise and an audio offset (the AFC is not ported yet: standard tuning, centre 1700)
	navtex_start();
	send(stream, nstream, 1700.0, 0.12);
	navtex_tick_s(100);
	check("navtex with noise: read", nnavtex >= 1 && navtex_list[nnavtex - 1].station == 'G');

	printf(fails ? "navtex_test: %d of %d FAILED\n" : "navtex_test: all %d passed\n", fails ? fails : n, n);
	return fails != 0;
}
