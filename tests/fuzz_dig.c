// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+ DM-32: the digital modes and the hotspot, given frames that are wrong. tests/fuzz_rx.c damages what the
// packet readers take; this does the same one floor up: a good M17, NXDN, YSF, D-STAR or P25 signal whose symbols are
// changed after they were made (a frame whose sync is right and whose inside is not, symbols lost or sent twice, a
// burst of anything), through the air tests' own channel into the receivers; and the MMDVM frames a host sends the
// hotspot, with bytes changed, cut and lost. Built with the sanitizers (tests/fuzz_dig.sh): nothing may read or write
// outside its buffers, whatever comes.
//   build/fuzz_air | fuzz_dstar | fuzz_p25 | fuzz_hotspot  [rounds] [seed]
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint64_t frs = 0x9E3779B97F4A7C15ull;
static uint32_t frnd(void) { frs ^= frs << 13; frs ^= frs >> 7; frs ^= frs << 17; return (uint32_t)(frs >> 16); }
static int frn(int n) { return n > 0 ? (int)(frnd() % (uint32_t)n) : 0; }
// n units of `unit` bytes each (a symbol or a bit a byte): a few stretches of it changed; returns the new count
static int damage(uint8_t *s, int n, int max, int levels)
{
	for (int k = 1 + frn(6); k > 0 && n > 64; k--) {
		int at = frn(n), l = 1 + frn(frn(3) ? 40 : 400); if (at + l > n) l = n - at;
		switch (frn(6)) {
		case 0: for (int i = 0; i < l; i++) s[at + i] = (uint8_t)frn(levels); break;		// anything
		case 1: for (int i = 0; i < l; i++) s[at + i] = (uint8_t)(levels - 1 - s[at + i]); break;	// upside down
		case 2: memset(s + at, frn(levels), (size_t)l); break;					// a steady level
		case 3: memmove(s + at, s + at + l, (size_t)(n - at - l)); n -= l; break;		// lost
		case 4: if (n + l <= max) { memmove(s + at + l, s + at, (size_t)(n - at)); n += l; } break;	// sent twice
		case 5: if (at + 2 * l <= n) for (int i = 0; i < l; i++) { uint8_t t = s[at + i]; s[at + i] = s[at + l + i]; s[at + l + i] = t; } break;	// out of order
		}
	}
	return n;
}

#if defined(FUZZ_AIR)
#define main air_main
#include "dig_air_test.c"
#undef main
int main(int argc, char **argv)
{
	int rounds = argc > 1 ? atoi(argv[1]) : 6; if (argc > 2) frs ^= (uint64_t)atol(argv[2]) * 0x2545F4914F6CDD1Dull;
	sym = malloc(400000); uint8_t *good = malloc(400000);
	static const char *const nm[] = { "M17", "NXDN48", "NXDN96", "YSF" };
	for (int mode = 0; mode < 4; mode++) {
		make(mode); int gn = ns > 192 * 70 ? 192 * 70 : ns; memcpy(good, sym, (size_t)gn);	// (70 frames: a call's start and a second of it)
		for (int r = 0; r < rounds; r++) {
			memcpy(sym, good, (size_t)gn); ns = damage(sym, gn, 400000, 4);
			run(mode, frn(3) ? 30 : 8, 1000 + r, 1);
		}
		printf("ok   %s: %d damaged calls\n", nm[mode], rounds);
	}
	return 0;
}
#elif defined(FUZZ_DSTAR)
#define main air_main
#include "dstar_air_test.c"
#undef main
int main(int argc, char **argv)
{
	int rounds = argc > 1 ? atoi(argv[1]) : 6; if (argc > 2) frs ^= (uint64_t)atol(argv[2]) * 0x2545F4914F6CDD1Dull;
	bits = malloc(NF * 96 + 4096 + 65536); make();
	int gn = nb > 24000 ? 24000 : nb; uint8_t *good = malloc((size_t)gn); memcpy(good, bits, (size_t)gn);	// (the header and 5 s of voice)
	for (int r = 0; r < rounds; r++) {
		memcpy(bits, good, (size_t)gn); nb = damage(bits, gn, gn + 4096, 2);
		skip_bits = frn(4) ? 0 : frn(2000);
		run(frn(3) ? 30 : 8, 2000 + r, 1);
	}
	printf("ok   D-STAR: %d damaged calls\n", rounds);
	return 0;
}
#elif defined(FUZZ_P25)
#define main air_main
#include "p25_air_test.c"
#undef main
static void hurt(int8_t *s)		// an LDU's 864 symbols (+3 +1 -1 -3), its length kept
{
	static const int8_t lv[4] = { 3, 1, -1, -3 };
	if (!frn(3)) return;
	for (int k = 1 + frn(5); k > 0; k--) {
		int at = frn(864), l = 1 + frn(frn(3) ? 30 : 300); if (at + l > 864) l = 864 - at;
		switch (frn(4)) {
		case 0: for (int i = 0; i < l; i++) s[at + i] = lv[frn(4)]; break;
		case 1: for (int i = 0; i < l; i++) s[at + i] = (int8_t)-s[at + i]; break;
		case 2: memset(s + at, lv[frn(4)], (size_t)l); break;
		case 3: memmove(s + at, s + at + l, (size_t)(864 - at - l)); break;	// slipped: the rest comes early
		}
	}
}
int main(int argc, char **argv)
{
	int rounds = argc > 1 ? atoi(argv[1]) : 6; if (argc > 2) frs ^= (uint64_t)atol(argv[2]) * 0x2545F4914F6CDD1Dull;
	fec_init(); c4fm_make(); ldu_hook = hurt;
	for (int r = 0; r < rounds; r++) run(frn(3) ? 30 : 9, frn(4) ? 0 : 10, 4, 3000 + r);
	printf("ok   P25: %d damaged calls\n", rounds);
	return 0;
}
#elif defined(FUZZ_HOTSPOT)
// ---- the hotspot: what MMDVMHost sends down the cable, and what the radio hears to send up ----
#include "../src/hotspot.c"
static uint8_t line[4096]; static int ln, lp;
int port_getc(void) { return lp < ln ? line[lp++] : -1; }
void port_write(const uint8_t *p, int n) { volatile uint8_t x = 0; for (int i = 0; i < n; i++) x ^= p[i]; }	// (read: all of it must be there)
static uint32_t tk; uint32_t board_ticks(void) { return tk += 1000; }
int bandplan_ok(int region, uint32_t hz, int kind, int wide, int automatic, const char **why) { (void)region; (void)kind; (void)wide; (void)automatic; if (why) *why = "out"; return hz >= 430000000u && hz <= 440000000u; }
int tx_policy_ok(uint32_t hz, int digital) { (void)digital; return hz >= 430000000u && hz <= 440000000u; }
int radio_region(void) { return 1; }
int radio_power(void) { return 1; }
void radio_hotspot(int on, uint32_t hz, int cc) { (void)on; (void)hz; (void)cc; }
dmr_call_t dmr_call;
void (*dmr_raw_rx)(int kind, const volatile uint8_t *d, int crc_ok, int slot);
int dmr_raw_space(void) { return frn(9); }
int dmr_raw_push(int type, const uint8_t *d, int len) { (void)type; volatile uint8_t x = 0; for (int i = 0; i < len; i++) x ^= d[i]; return frn(8) != 0; }
int dmr_raw_begin(uint32_t hz, int power) { (void)hz; (void)power; return frn(8) != 0; }
void dmr_raw_end(int now) { (void)now; }
int dmr_transmitting(void) { return frn(3) == 0; }
void dmr_tx_cleanup(void) {}
static int put(uint8_t cmd, const uint8_t *p, int n, uint8_t *o) { o[0] = 0xE0; o[1] = (uint8_t)(n + 3); o[2] = cmd; if (n) memcpy(o + 3, p, (size_t)n); return n + 3; }
int main(int argc, char **argv)
{
	long rounds = argc > 1 ? atol(argv[1]) : 200000; if (argc > 2) frs ^= (uint64_t)atol(argv[2]) * 0x2545F4914F6CDD1Dull;
	static const uint8_t cmds[] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x0A, 0x18, 0x1A, 0x1A, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x20, 0x70, 0x7F };
	hotspot_enable(1);
	for (long r = 0; r < rounds; r++) {
		ln = lp = 0;
		for (int k = 1 + frn(4); k > 0 && ln < 3800; k--) {
			uint8_t pl[260], f[270]; int n = frn(5) ? frn(40) : frn(250);
			for (int i = 0; i < n; i++) pl[i] = (uint8_t)frnd();
			uint8_t cmd = cmds[frn((int)sizeof cmds)];
			if (cmd == 0x1A && frn(4)) { n = 34; pl[0] = (uint8_t)(frn(2) ? 0x40 | frn(16) : frn(2) ? 0x20 | frn(6) : frnd()); }	// a burst: its type, 33 bytes
			if (cmd == 0x02 && frn(3)) { n = 20 + frn(6); pl[1] = (uint8_t)(frn(2) ? 0x02 : frnd()); }	// SET_CONFIG with DMR on
			if (cmd == 0x03 && frn(3)) { n = 1; pl[0] = (uint8_t)frn(4); }
			if (cmd == 0x04 && frn(3)) { n = 9 + frn(4); uint32_t hz = frn(3) ? 433000000u + (uint32_t)frn(2000000) : frnd(); memcpy(pl + 1, &hz, 4); memcpy(pl + 5, &hz, 4); }
			int fl = put(cmd, pl, n, f);
			switch (frn(12)) {					// and the line's own faults
			case 0: f[1] = (uint8_t)frnd(); break;			// a length that lies
			case 1: memmove(f + 1, f + 2, (size_t)(fl - 2)); fl--; break;	// the length byte lost
			case 2: fl = frn(fl + 1); break;			// cut short
			case 3: f[frn(fl)] = (uint8_t)frnd(); break;
			case 4: f[0] = (uint8_t)frnd(); break;
			}
			memcpy(line + ln, f, (size_t)fl); ln += fl;
		}
		for (int g = 0; g < 6; g++) hotspot_poll();
		if (dmr_raw_rx && !frn(3)) {					// the radio hears a burst: up to the host
			uint8_t d[64]; for (int i = 0; i < 64; i++) d[i] = (uint8_t)frnd();
			dmr_raw_rx(frn(12), d, frn(3) != 0, frn(2) ? 2 : frn(4));
			hotspot_poll();
		}
		if (!frn(5000)) { hotspot_enable(0); hotspot_enable(1); }
		if (fn < 0 || fn > (int)sizeof fr) { fprintf(stderr, "hotspot: %d bytes in the frame buffer\n", fn); abort(); }
	}
	printf("ok   hotspot: %ld rounds of damaged frames\n", rounds);
	return 0;
}
#endif
