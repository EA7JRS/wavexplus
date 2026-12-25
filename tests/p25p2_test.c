// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// WAVE-X+ (EA7JRS): RadioFoundry / M17Forge's tests/host/p25p2Test.c (MIT), run here on the files taken from it and on
// this firmware's own framer (src/p25p2/p25p2_frm.c) and demodulator (src/p25p2/p25p2_dem.c) in place of theirs: the
// last test, the modeled H-DQPSK signal, goes through p25p2_dem at 8 kHz, as the radio's receive copy gives it
// P25 Phase 2 outbound receive (core/p25/p25p2*.c): the I-ISCH code against the standard's generator matrix, the
// sync patterns against its symbol lists, the DUID code, the scrambler's register against the standard's 2^43-step
// matrix, the RS codes against an encoder built from the standard's generator polynomial, CRC-12 against a plain
// long division, the voice frame's place in the burst, MAC PDUs, and whole channels built here (both slots, ISCH,
// scrambling, voice, ESS, signaling) through the framer into the engine: calls, voice in order, late entry, every
// reason for silence. Voice frames are made-up parameter bits through the vocoder's FEC.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "p25p2/p25p2.h"
#include "p25p2/p25p2_rx.h"
#include "p25p2/p25p2_frm.h"
#include "p25p2/p25p2_dem.h"
#include "p25p2/air_syms.h"
#include "p25p2/rs63.h"
#include "p25p2/gf64.h"
#define ambeFecEncode(bits, frame) ambe_encode(bits, frame)	// (WAVE-X+: src/ambe.c)
// WAVE-X+: the radio's side of it (src/p25p2r.c) with the vocoder and the speaker stood in for
#include "p25p2r.h"
#include "p25.h"
#include "codec.h"
#include "voice.h"
p25_state_t p25;
static int glue_frames, glue_right, glue_out;
static uint8_t glue_want[400][49]; static int glue_nwant, glue_next;
int codec_ready(void) { return 1; }
void codec_decode(const uint8_t bits[49], int16_t pcm[CODEC_FRAME])
{
	memset(pcm, 0, CODEC_FRAME * sizeof pcm[0]);
	glue_frames++;
	for (int k = glue_next; k < glue_nwant && k < glue_next + 16; k++) if (!memcmp(bits, glue_want[k], 49)) { glue_right++; glue_next = k + 1; break; }
}
int voice_room(void) { return 1; }
void voice_out(const int16_t *pcm) { (void)pcm; glue_out++; }
void voice_idle_check(void) {}

static int failures, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint32_t rng_state = 0x25F2;
static uint32_t rng(void)
{
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 17;
	rng_state ^= rng_state << 5;
	return rng_state;
}

static int pop64(uint64_t x)
{
	int n = 0;

	for (; x; x &= x - 1)
		n++;
	return n;
}

// Symbol levels, first on air first, to the packed dibits' value (01 = +3, 00 = +1, 10 = -1, 11 = -3)
static uint64_t levels_to_bits(const int *lv, int n)
{
	uint64_t v = 0;

	for (int i = 0; i < n; i++)
		v = v << 2 | (lv[i] == 3 ? 1u : lv[i] == 1 ? 0u : lv[i] == -1 ? 2u : 3u);
	return v;
}

// ── Syncs: BBAC-1 table 5-1 ──
static void testSyncs(void)
{
	static const int s_isch[20] = { 3, 3, 3, -3, 3, 3, -3, 3, 3, 3, 3, -3, -3, -3, 3, -3, -3, -3, -3, -3 };
	static const int s_isch_cch[20] = { -3, -3, -3, -3, -3, 3, -3, -3, -3, 3, 3, 3, 3, -3, 3, 3, -3, 3, 3, 3 };
	static const int s_oemi[21] = { -3, -3, -3, -3, 3, 3, 3, 3, 3, -3, 3, -3, 3, -3, -3, 3, 3, -3, -3, 3, 3 };
	uint64_t pat = 0;

	CHECK(levels_to_bits(s_isch, 20) == P25P2_S_ISCH, "S-ISCH");
	CHECK(levels_to_bits(s_isch_cch, 20) == P25P2_S_ISCH_CCH, "S-ISCH (control channel)");
	CHECK(levels_to_bits(s_oemi, 21) == P25P2_S_OEMI_SYNC, "S-OEMI sync");
	(void)pat;	// (WAVE-X+: this firmware's framer takes the two patterns from p25p2.h itself)
}

// ── I-ISCH: BBAC table 5-4 and the offset C0 ──
static void testIsch(void)
{
	static const char *g[9] = {
		"1000100000010110110011100011011011010111", "0010000000011101111111010100111101100100",
		"0001000000001111010010110001011101011000", "0000110000000000110111101101000110001110",
		"0000001000001000000001111111011111111111", "0000100100000100100011011001101101110010",
		"0000000010011101101000111010000101110001", "0000000001011000110010111010101001001110",
		"0000000000110100001111011000010110010111",
	};
	static const char *c0 = "0001100001000010001010011101010001100001";
	uint64_t row[9], off = strtoull(c0, NULL, 2), cw[512];
	int dmin = 41, bad = 0, wrong = 0;

	for (int i = 0; i < 9; i++)
		row[i] = strtoull(g[i], NULL, 2);
	for (int v = 0; v < 512; v++) {
		uint64_t w = off;

		for (int i = 0; i < 9; i++)
			if (v & (0x100 >> i))
				w ^= row[i];
		cw[v] = w;
		if (p25p2_isch_encode((uint16_t)v) != w)
			bad++;
	}
	CHECK(!bad, "%d I-ISCH codewords differ from the generator matrix", bad);
	for (int a = 0; a < 512; a++)
		for (int b = a + 1; b < 512; b++) {
			int d = pop64(cw[a] ^ cw[b]);

			dmin = d < dmin ? d : dmin;
		}
	CHECK(dmin == 16, "I-ISCH minimum distance %d", dmin);
	for (int a = 0; a < 512; a++) {
		CHECK(pop64(cw[a] ^ P25P2_S_ISCH) >= 14 && pop64(cw[a] ^ P25P2_S_ISCH_CCH) >= 14, "S-ISCH near %d", a);
	}
	// Every word with up to six errors decodes to its own information; the S-ISCH with as many is a sync
	for (int t = 0; t < 4000; t++) {
		uint16_t v = (uint16_t)(rng() & 511), info = 0xFFFF;
		uint64_t w = cw[v];
		uint8_t errs = 0;
		int ne = (int)(rng() % 7);

		for (int e = 0; e < ne; e++)
			w ^= 1ull << (rng() % 40);
		if (p25p2_isch_decode(w, &info, &errs) != P25P2_ISCH_INFO || info != v)
			wrong++;
		w = (t & 1 ? P25P2_S_ISCH : P25P2_S_ISCH_CCH);
		for (int e = 0; e < ne; e++)
			w ^= 1ull << (rng() % 40);
		if (p25p2_isch_decode(w, &info, &errs) != P25P2_ISCH_SYNC)
			wrong++;
	}
	CHECK(!wrong, "%d ISCH decodes wrong", wrong);
	// Positions: the I-ISCH opens bursts 0, 1, 4, 5, 8 and 9
	CHECK(p25p2_isch_pos(0 << 5 | 0 << 3) == 0 && p25p2_isch_pos(1 << 5 | 0 << 3) == 1 &&
	      p25p2_isch_pos(0 << 5 | 1 << 3) == 4 && p25p2_isch_pos(1 << 5 | 2 << 3) == 9, "ISCH positions");
	CHECK(p25p2_isch_pos(2 << 5) < 0 && p25p2_isch_pos(3 << 3) < 0, "reserved ISCH values");
	CHECK(p25p2_lch_of(10) == 1 && p25p2_lch_of(11) == 0 && p25p2_lch_of(4) == 0 && p25p2_lch_of(7) == 1,
	      "inverted bursts");
	printf("  ISCH: 512 codewords, distance 16, up to 6 errors decoded\n");
}

// ── DUID: BBAC table 5-2 ──
static void testDuid(void)
{
	static const uint8_t g[4] = { 0x8D, 0x4B, 0x2E, 0x17 };	// rows 1000 1101, 0100 1011, 0010 1110, 0001 0111
	static const uint8_t defined[6] = { 0, 3, 6, 9, 12, 15 };
	uint8_t burst[P25P2_BURST_BYTES];

	for (int d = 0; d < 16; d++) {
		uint8_t w = 0;

		for (int i = 0; i < 4; i++)
			if (d & (8 >> i))
				w ^= g[i];
		CHECK(p25p2_duid_encode((uint8_t)d) == w, "DUID %d codeword", d);
	}
	for (int i = 0; i < 6; i++) {
		uint8_t w = p25p2_duid_encode(defined[i]);

		CHECK(p25p2_duid_decode(w) == defined[i], "DUID %u", defined[i]);
		for (int b = 0; b < 8; b++) {
			CHECK(p25p2_duid_decode(w ^ (1u << b)) == defined[i], "DUID %u, bit %d", defined[i], b);
			for (int c = b + 1; c < 8; c++)
				CHECK(p25p2_duid_decode(w ^ (1u << b) ^ (1u << c)) == -1, "DUID %u, two errors", defined[i]);
		}
	}
	CHECK(p25p2_duid_decode(p25p2_duid_encode(1)) == -1 && p25p2_duid_decode(p25p2_duid_encode(14)) == -1,
	      "reserved DUIDs");
	// Its dibits: symbols 10, 47, 132, 169, the most significant first
	memset(burst, 0, sizeof burst);
	p25p2_duid_put(burst, P25P2_DUID_FACCH_S);
	CHECK(air_sym_get(burst, 10) == (p25p2_duid_encode(9) >> 6) && air_sym_get(burst, 169) == (p25p2_duid_encode(9) & 3)
	      && p25p2_duid_get(burst) == P25P2_DUID_FACCH_S, "DUID placement");
}

// ── Scrambler: BBAC-1 7.2.5, figure 7-4 (SH: the register advanced by 2^43 steps, row i the image of bit 43 - i) ──
static const uint64_t sh_rows[44] = {
	0x4C9B2492485ULL, 0xA64D9249242ULL, 0xD326C924921ULL, 0x69936492490ULL, 0xB4C9B249248ULL, 0xDA64D924924ULL,
	0x6D326C92492ULL, 0xB6993649249ULL, 0xDB4C9B24924ULL, 0x6DA64D92492ULL, 0x7A48025B6CCULL, 0xBD24012DB66ULL,
	0xDE920096DB3ULL, 0x6F49004B6D9ULL, 0xB7A48025B6CULL, 0xDBD24012DB6ULL, 0x6DE920096DBULL, 0xB6F49004B6DULL,
	0xDB7A48025B6ULL, 0x6DBD24012DBULL, 0xB6DE920096DULL, 0x5B6F49004B6ULL, 0xADB7A48025BULL, 0xD6DBD24012DULL,
	0x27F6CDB2413ULL, 0x13FB66D9209ULL, 0x09FDB36C904ULL, 0x84FED9B6482ULL, 0x427F6CDB241ULL, 0x6DA492FFDA5ULL,
	0x36D2497FED2ULL, 0x9B6924BFF69ULL, 0x4DB4925FFB4ULL, 0xA6DA492FFDAULL, 0xD36D2497FEDULL, 0xA52DB6D9B73ULL,
	0x5296DB6CDB9ULL, 0x294B6DB66DCULL, 0x14A5B6DB36EULL, 0x0A52DB6D9B7ULL, 0xC9B2492485EULL, 0x64D9249242FULL,
	0x326C9249217ULL, 0x9936492490BULL,
};

static uint64_t lin_apply(const uint64_t m[44], uint64_t x)
{
	uint64_t y = 0;

	for (int b = 0; b < 44; b++)
		if (x >> b & 1)
			y ^= m[b];
	return y;
}

static void testScrambler(void)
{
	uint64_t m[44], t[44], mask = (1ull << 44) - 1;
	int bad = 0;
	uint8_t burst[P25P2_BURST_BYTES], copy[P25P2_BURST_BYTES];

	// The register's step as a linear map (m[b]: the state after one step from bit b alone), squared 43 times
	for (int b = 0; b < 44; b++) {
		uint64_t s = 1ull << b;

		p25p2_lfsr_next(&s);
		m[b] = s;
	}
	for (int k = 0; k < 43; k++) {
		for (int b = 0; b < 44; b++)
			t[b] = lin_apply(m, lin_apply(m, 1ull << b));
		memcpy(m, t, sizeof m);
	}
	for (int i = 0; i < 44; i++)
		if (m[43 - i] != sh_rows[i])
			bad++;
	CHECK(!bad, "%d rows of the 2^43-step matrix differ", bad);
	// The output is bit 43
	{
		uint64_t s = 1ull << 43, z = 0;

		CHECK(p25p2_lfsr_next(&s) == 1 && p25p2_lfsr_next(&z) == 0, "output bit");
	}
	CHECK(p25p2_seed(0xBEE00, 0x123, 0x293) == (0xBEE00ull << 24 | 0x123ull << 12 | 0x293), "seed");
	CHECK(p25p2_seed(0, 0, 0) == mask, "zero seed");
	// Burst n takes the sequence from bit 360 n; ISCH, DUID and a FACCH's sync stay
	for (int n = 0; n < 2 * P25P2_SF_BURSTS; n++) {
		uint8_t pos = (uint8_t)(n / 2);
		bool sync = n & 1;
		uint64_t s = 0x123456789ABull;
		int diff = 0, kept = 0;

		memset(burst, 0, sizeof burst);
		p25p2_scramble(burst, s, pos, sync);
		for (int i = 0; i < pos * 360; i++)
			p25p2_lfsr_next(&s);
		for (uint16_t j = 0; j < 360; j++) {
			uint8_t b = p25p2_lfsr_next(&s);
			uint16_t sym = j / 2;
			bool clear = sym < 10 || sym >= 170 || sym == 10 || sym == 47 || sym == 132 || sym == 169 ||
				     (sync && sym >= 79 && sym <= 99);

			if (clear)
				kept += air_bit_get(burst, j) == 0;
			else
				diff += air_bit_get(burst, j) != b;
		}
		CHECK(!diff && kept == 2 * (20 + 4 + (sync ? 21 : 0)),
		      "burst %d, sync %d: %d scrambled bits wrong, %d kept clear",
		      pos, sync, diff, kept);
	}
	for (int i = 0; i < P25P2_BURST_BYTES; i++)
		burst[i] = (uint8_t)rng();
	memcpy(copy, burst, sizeof copy);
	p25p2_scramble(burst, 77, 11, false);
	p25p2_scramble(burst, 77, 11, false);
	CHECK(!memcmp(burst, copy, sizeof copy), "scrambling twice");
	printf("  scrambler: the 2^43-step matrix matches\n");
}

// ── RS: g(x) from BBAC 5.6 (octal, x^28 first), an encoder by long division of its own ──
static const uint8_t g_oct[29] = {
	001, 026, 055, 065, 012, 051, 067, 043, 012, 026, 035, 027, 015, 075, 055, 042, 067, 050, 045, 056, 061, 042,
	051, 011, 053, 007, 024, 013, 034,
};

// Systematic: data d[0..k-1] (the first at x^(n-1)), parity out p[0..27] (x^27 first)
static void rs_ref_encode(const uint8_t *d, int k, uint8_t *p)
{
	uint8_t r[28];

	memset(r, 0, sizeof r);
	for (int i = 0; i < k; i++) {
		uint8_t fb = d[i] ^ r[0];

		memmove(r, r + 1, 27);
		r[27] = 0;
		if (fb)
			for (int j = 0; j < 28; j++)
				r[j] ^= fec_gf64_mul(fb, g_oct[j + 1]);
	}
	memcpy(p, r, 28);
}

static void testRs(void)
{
	static const struct { fec_rs_code_t code; uint8_t n, k, punct; } c[3] = {
		{ FEC_RS_44_16_29, 44, 16, 0 }, { FEC_RS_54_26_29, 54, 26, 9 }, { FEC_RS_58_30_29, 58, 30, 6 },
	};
	int bad_enc = 0, bad_dec = 0, beyond = 0;

	for (int ci = 0; ci < 3; ci++) {
		CHECK(fec_rs63_n(c[ci].code) == c[ci].n && fec_rs63_k(c[ci].code) == c[ci].k, "code %d size", ci);
		for (int t = 0; t < 300; t++) {
			uint8_t cw[FEC_RS_MAX_N], ref[28], rx[FEC_RS_MAX_N], era[28];
			int n = c[ci].n, k = c[ci].k, pu = c[ci].punct, cap = (28 - pu) / 2;
			int ne = t < 250 ? (int)(rng() % (cap + 1)) : cap + 1 + (int)(rng() % 3);
			int r;

			for (int i = 0; i < k; i++)
				cw[i] = (uint8_t)(rng() & 63);
			fec_rs63_encode(c[ci].code, cw);
			rs_ref_encode(cw, k, ref);
			if (memcmp(cw + k, ref, 28))
				bad_enc++;
			memcpy(rx, cw, n);
			for (int i = 0; i < pu; i++) {
				era[i] = (uint8_t)(n - pu + i);
				rx[n - pu + i] = 0;
			}
			for (int e = 0; e < ne;) {
				int at = (int)(rng() % (n - pu));
				uint8_t v = (uint8_t)(1 + rng() % 63);

				if (rx[at] != cw[at])
					continue;
				rx[at] ^= v;
				e++;
			}
			r = fec_rs63_decode(c[ci].code, rx, era, (uint8_t)pu);
			if (ne <= cap && (r < 0 || memcmp(rx, cw, n)))
				bad_dec++;
			if (ne > cap && r >= 0 && memcmp(rx, cw, n))
				beyond++;	// a wrong codeword: possible past the capacity, counted
		}
	}
	CHECK(!bad_enc, "%d RS encodes differ from g(x)", bad_enc);
	CHECK(!bad_dec, "%d RS decodes within capacity failed", bad_dec);
	printf("  RS (44,16,29), (45,26,20) and (52,30,23): encoder matches g(x); corrects 14, 9, 11 (%d miscorrected past it)\n",
	       beyond);
}

// ── CRC-12: M(x) x^12 mod g(x), inverted ──
static uint16_t crc_ref(const uint8_t *p, int bits)
{
	uint8_t m[200];

	memset(m, 0, sizeof m);
	for (int i = 0; i < bits; i++)
		m[i] = (uint8_t)((p[i / 8] >> (7 - i % 8)) & 1);
	// g = 1 1000 1001 0111 (x^12 + x^11 + x^7 + x^4 + x^2 + x + 1)
	static const uint8_t g[13] = { 1, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 1, 1 };
	for (int i = 0; i < bits; i++)
		if (m[i])
			for (int j = 0; j < 13; j++)
				m[i + j] ^= g[j];
	uint16_t r = 0;
	for (int i = 0; i < 12; i++)
		r = (uint16_t)(r << 1 | m[bits + i]);
	return r ^ 0xFFF;
}

static void testCrc(void)
{
	uint8_t pdu[P25P2_PDU_BYTES];
	int bad = 0;

	for (int t = 0; t < 200; t++) {
		for (int i = 0; i < P25P2_PDU_BYTES; i++)
			pdu[i] = (uint8_t)rng();
		if (p25p2_crc12(pdu, 144) != crc_ref(pdu, 144) || p25p2_crc12(pdu, 168) != crc_ref(pdu, 168))
			bad++;
		p25p2_pdu_crc_set(pdu, t & 1);
		if (!p25p2_pdu_crc_ok(pdu, t & 1))
			bad++;
		pdu[rng() % 18] ^= (uint8_t)(1u << (rng() % 8));
		if (p25p2_pdu_crc_ok(pdu, t & 1))
			bad++;
	}
	CHECK(!bad, "%d CRC-12 checks failed", bad);
}

// ── Voice: BBAC-1 table E-5 spot checks, and the frame's round trip ──
static void testVoice(void)
{
	uint8_t burst[P25P2_BURST_BYTES], frame[9], back[9];
	uint32_t c[4];
	int bad = 0;

	// One bit set in C0 bit 9 and C1 bit 14: in voice frame 3 (from symbol 96) they are symbol 124
	memset(burst, 0, sizeof burst);
	c[0] = 1u << 9;
	c[1] = 1u << 14;
	c[2] = c[3] = 0;
	ambeInterleave(c, frame);
	p25p2_voice_put(burst, 2, frame);
	CHECK(air_sym_get(burst, 124) == 3, "C0(9), C1(14) at symbol 124");
	for (uint16_t s = 0; s < 180; s++)
		if (s != 124 && air_sym_get(burst, s))
			bad++;
	// C1 bit 6 and C3 bit 13: symbol 57 (voice frame 2), as table E-5 has it
	memset(burst, 0, sizeof burst);
	c[0] = 0;
	c[1] = 1u << 6;
	c[3] = 1u << 13;
	ambeInterleave(c, frame);
	p25p2_voice_put(burst, 1, frame);
	CHECK(air_sym_get(burst, 57) == 3, "C1(6), C3(13) at symbol 57");
	// Every bit of every frame lands on its own place, inside the frame's symbols
	for (int n = 0; n < 4; n++)
		for (int i = 0; i < 72; i++) {
			memset(burst, 0, sizeof burst);
			memset(frame, 0, sizeof frame);
			frame[i / 8] = (uint8_t)(0x80 >> (i % 8));
			p25p2_voice_put(burst, (uint8_t)n, frame);
			p25p2_voice_get(burst, (uint8_t)n, back);
			if (memcmp(frame, back, 9))
				bad++;
		}
	CHECK(!bad, "%d voice bits misplaced", bad);
}

// ── A channel built here, both slots ──
#define SF_MAX		16
#define BURSTS_MAX	(SF_MAX * 12 + 2)
static uint8_t tx[BURSTS_MAX][P25P2_BURST_BYTES];
static int tx_n;
static uint64_t tx_seed;
static uint32_t tx_sf;			// superframe count of the next burst at position 0
static uint8_t tx_ess[44];		// the ESS codeword of the voice in progress, info then parity
static uint8_t tx_ess_n;

// Expected voice frames on slot 0, as sent
#define VOICE_MAX	400
static uint8_t exp_voice[VOICE_MAX][9];
static int exp_n;

static void ess_make(uint8_t algid, uint16_t kid)
{
	uint8_t info[12];

	info[0] = algid;
	info[1] = (uint8_t)(kid >> 8);
	info[2] = (uint8_t)kid;
	for (int i = 3; i < 12; i++)
		info[i] = (uint8_t)rng();
	for (int h = 0; h < 16; h++) {
		tx_ess[h] = 0;
		for (int b = 0; b < 6; b++)
			tx_ess[h] = (uint8_t)(tx_ess[h] << 1 | ((info[(h * 6 + b) / 8] >> (7 - (h * 6 + b) % 8)) & 1));
	}
	fec_rs63_encode(FEC_RS_44_16_29, tx_ess);
}

#if CONFIG_P25_AES
// AES-256 on the voice sent (T_PTT_AES and every 4V and 2V after it): the key stream of each group of four 4V bursts
// and a 2V from tx_mi, whose encryption sync names the next group's
static p25_aes_t tx_aes;
static bool tx_enc;
static uint64_t tx_mi;
static uint8_t tx_ks_n;
static const uint8_t test_key[32] = {	// made up for this test
	0x0f, 0x13, 0xc5, 0xfe, 0x00, 0x08, 0x2e, 0x38, 0xff, 0xe8, 0xec, 0x3b, 0x5b, 0x1c, 0x4c, 0x6c,
	0xf9, 0xfe, 0xf0, 0x0d, 0x5b, 0x0c, 0x3f, 0xbb, 0xa7, 0x8b, 0x59, 0x16, 0x80, 0xd9, 0x44, 0x36,
};

static void ess_make_mi(uint16_t kid, uint64_t mi)
{
	uint8_t info[12] = { P25_ALGID_AES256, (uint8_t)(kid >> 8), (uint8_t)kid };

	for (int i = 0; i < 8; i++)
		info[3 + i] = (uint8_t)(mi >> (56 - 8 * i));
	for (int h = 0; h < 16; h++) {
		tx_ess[h] = 0;
		for (int b = 0; b < 6; b++)
			tx_ess[h] = (uint8_t)(tx_ess[h] << 1 | ((info[(h * 6 + b) / 8] >> (7 - (h * 6 + b) % 8)) & 1));
	}
	fec_rs63_encode(FEC_RS_44_16_29, tx_ess);
}
#endif

static void pdu_ptt(uint8_t *pdu, uint8_t algid, uint32_t src, uint16_t grp)
{
	memset(pdu, 0, P25P2_PDU_BYTES);
	pdu[0] = P25P2_MAC_PTT << 5 | 1 << 2;
	for (int i = 1; i <= 9; i++)
		pdu[i] = (uint8_t)rng();
	pdu[10] = algid;
	pdu[11] = 0x12;
	pdu[12] = 0x34;
	pdu[13] = (uint8_t)(src >> 16);
	pdu[14] = (uint8_t)(src >> 8);
	pdu[15] = (uint8_t)src;
	pdu[16] = (uint8_t)(grp >> 8);
	pdu[17] = (uint8_t)grp;
}

static void pdu_simple(uint8_t *pdu, uint8_t opcode)
{
	memset(pdu, 0, P25P2_PDU_BYTES);
	pdu[0] = (uint8_t)(opcode << 5 | P25P2_OFFSET_NONE << 2);
	if (opcode == P25P2_MAC_END_PTT) {
		pdu[2] = 0x02;
		pdu[3] = 0x93;
		memset(pdu + 13, 0xFF, 3);
		pdu[16] = 0;
		pdu[17] = 100;
	}
}

// MAC_ACTIVE with a group voice channel user message, optionally a network status broadcast
static void pdu_active(uint8_t *pdu, uint8_t svc, uint32_t src, uint16_t grp, bool nsb, uint8_t opcode)
{
	uint8_t *m = pdu + 1;

	memset(pdu, 0, P25P2_PDU_BYTES);
	pdu[0] = (uint8_t)(opcode << 5);
	m[0] = P25P2_MSG_GRP_VCU;
	m[1] = svc;
	m[2] = (uint8_t)(grp >> 8);
	m[3] = (uint8_t)grp;
	m[4] = (uint8_t)(src >> 16);
	m[5] = (uint8_t)(src >> 8);
	m[6] = (uint8_t)src;
	m += 7;
	if (nsb) {	// WACN BEE00, system 123, color code 293
		m[0] = P25P2_MSG_NET_STS;
		m[1] = 0x01;
		m[2] = 0xBE;
		m[3] = 0xE0;
		m[4] = 0x01;
		m[5] = 0x23;
		m[9] = 0x02;
		m[10] = 0x93;
	}
}

enum { T_IDLE, T_PTT, T_V4, T_V2, T_ACTIVE, T_ACTIVE_NSB, T_END, T_HANG, T_PTT_ENC, T_ACTIVE_ENC, T_PTT2, T_PTT_AES };

// One burst at position pos: its content (ISCH left for later)
static void tx_burst(uint8_t *b, uint8_t pos, int type, bool scramble_sig)
{
	bool sacch = pos >= 10;
	uint8_t pdu[P25P2_PDU_BYTES];
	int duid;

	for (int i = 0; i < P25P2_BURST_BYTES; i++)
		b[i] = (uint8_t)rng();
	if (type == T_V4 || type == T_V2) {
		int nf = type == T_V4 ? 4 : 2;

#if CONFIG_P25_AES
		if (tx_enc && tx_ks_n == 0) {
			p25_aes_start(&tx_aes, tx_mi);
			tx_mi = p25_mi_next(tx_mi);
			ess_make_mi(0x1234, tx_mi);
		}
#endif
		for (int n = 0; n < nf; n++) {
			uint8_t bits[49], frame[9];

			for (int i = 0; i < 49; i++)
				bits[i] = (uint8_t)(rng() & 1);
			ambeFecEncode(bits, frame);
			if (p25p2_lch_of(pos) == 0 && exp_n < VOICE_MAX)
				memcpy(exp_voice[exp_n++], frame, 9);	// as a receiver with the key gives it back
#if CONFIG_P25_AES
			if (tx_enc) {
				p25_aes_p2_frame(&tx_aes, tx_ks_n++, bits);
				ambeFecEncode(bits, frame);
			}
#endif
			p25p2_voice_put(b, (uint8_t)n, frame);
		}
#if CONFIG_P25_AES
		if (type == T_V2)
			tx_ks_n = 0;
#endif
		if (type == T_V4) {
			p25p2_ess_b_put(b, tx_ess + 4 * (tx_ess_n & 3));
			tx_ess_n++;
		} else {
			p25p2_ess_a_put(b, tx_ess + 16);
			tx_ess_n = 0;
		}
		p25p2_scramble(b, tx_seed, pos, false);
		p25p2_duid_put(b, type == T_V4 ? P25P2_DUID_4V : P25P2_DUID_2V);
		return;
	}
	switch (type) {
	case T_PTT: pdu_ptt(pdu, P25_ALGID_CLEAR, 1234567, 100); break;
	case T_PTT_ENC: pdu_ptt(pdu, 0x84, 1234567, 100); break;
	case T_PTT2: pdu_ptt(pdu, P25_ALGID_CLEAR, 7654321, 100); break;
#if CONFIG_P25_AES
	case T_PTT_AES:
		pdu_ptt(pdu, P25_ALGID_AES256, 1234567, 100);
		for (int i = 0; i < 8; i++)
			pdu[1 + i] = (uint8_t)(tx_mi >> (56 - 8 * i));
		pdu[9] = 0;
		tx_enc = true;
		break;
#endif
	case T_ACTIVE: pdu_active(pdu, 0, 1234567, 100, false, P25P2_MAC_ACTIVE); break;
	case T_ACTIVE_ENC: pdu_active(pdu, P25_SVC_PROTECTED, 1234567, 100, false, P25P2_MAC_ACTIVE); break;
	case T_ACTIVE_NSB: pdu_active(pdu, 0, 1234567, 100, true, P25P2_MAC_ACTIVE); break;
	case T_HANG: pdu_active(pdu, 0, 1234567, 100, false, P25P2_MAC_HANGTIME); break;
	case T_END: pdu_simple(pdu, P25P2_MAC_END_PTT); break;
	default: pdu_simple(pdu, P25P2_MAC_IDLE); break;
	}
	p25p2_pdu_crc_set(pdu, !sacch);
	p25p2_oemi_encode(b, !sacch, pdu);
	if (!sacch)
		for (uint16_t i = 0; i < 21; i++)
			air_sym_put(b, (uint16_t)(79 + i), (uint8_t)(P25P2_S_OEMI_SYNC >> (40 - 2 * i)));
	// The network status broadcast and the end go out clear (BBAC-1 7.2.5)
	if (type == T_ACTIVE_NSB || type == T_END)
		scramble_sig = false;
	if (scramble_sig)
		p25p2_scramble(b, tx_seed, pos, !sacch);
	duid = sacch ? (scramble_sig ? P25P2_DUID_SACCH_S : P25P2_DUID_SACCH) :
		       (scramble_sig ? P25P2_DUID_FACCH_S : P25P2_DUID_FACCH);
	p25p2_duid_put(b, (uint8_t)duid);
}

// A superframe: slot 0's five non-SACCH bursts and its SACCH; slot 1 idle
static void tx_superframe(const int s0[6])
{
	static const uint8_t lch0[6] = { 0, 2, 4, 6, 8, 11 };
	int n0 = 0;

	for (uint8_t pos = 0; pos < 12 && tx_n < BURSTS_MAX; pos++) {
		if (p25p2_lch_of(pos) == 0) {
			CHECK(lch0[n0] == pos, "slot 0 order");
			tx_burst(tx[tx_n++], pos, s0[n0++], true);
		} else {
			tx_burst(tx[tx_n++], pos, T_IDLE, false);
		}
	}
	tx_sf++;
}

// The ISCHs between every pair of bursts: bursts 0, 1, 4, 5, 8, 9 open with an I-ISCH, the others with the S-ISCH
static void tx_isch(int first_pos)
{
	for (int i = 1; i < tx_n; i++) {
		int pos = (first_pos + i) % 12;
		uint64_t w = P25P2_S_ISCH;

		if (pos == 0 || pos == 1 || pos == 4 || pos == 5 || pos == 8 || pos == 9) {
			uint16_t info = (uint16_t)((pos & 3) << 5 | (pos / 4) << 3 | ((first_pos + i) / 12 & 3));

			w = p25p2_isch_encode(info);
		}
		for (int k = 0; k < 10; k++) {
			air_sym_put(tx[i - 1], (uint16_t)(170 + k), (uint8_t)(w >> (38 - 2 * k)));
			air_sym_put(tx[i], (uint16_t)k, (uint8_t)(w >> (18 - 2 * k)));
		}
	}
}

// ── What the engine says ──
static struct {
	int starts, updates, ends, msgs;
	int ends_none;		// ends of a call another talker replaced
	uint32_t start_src;	// the source the last call started with
	p25p2_why_t end_why;
	p25p2_call_t call;
	int voice;
	int voice_wrong;
	int voice_bits;		// bits off the frame each should be, the first one's closest sent frame its anchor
	int voice_far;		// frames too far off any to be the one they should be
	int voice_known;	// frames equal to one sent (wherever it is)
	int voice_skipped;	// (WAVE-X+, voice_loose) frames sent between two received that never came
	p25p2_why_t whys[64];
	int nwhy;
} got;

static void s_start(const p25p2_call_t *c, void *ctx) { (void)ctx; got.starts++; got.call = *c; got.start_src = c->src; }
static void s_update(const p25p2_call_t *c, void *ctx) { (void)ctx; got.updates++; got.call = *c; }
static void s_end(p25p2_why_t why, void *ctx) { (void)ctx; got.ends++; got.ends_none += why == P25P2_WHY_NONE; got.end_why = why; }
static void s_why(p25p2_why_t why, void *ctx) { (void)ctx; if (got.nwhy < 64) got.whys[got.nwhy++] = why; }
static void s_msg(const uint8_t *m, uint8_t len, void *ctx) { (void)ctx; (void)m; (void)len; got.msgs++; }

static int voice_dist(const uint8_t a[9], const uint8_t b[9])
{
	int d = 0;

	for (int i = 0; i < 9; i++)
		d += __builtin_popcount((unsigned)(a[i] ^ b[i]));
	return d;
}

// The first frame handed on may be any sent one (the receiver came in late); every later one follows it
static int voice_first, voice_next, voice_loose;
static void s_voice(const uint8_t frame[9], uint8_t errs, void *ctx)
{
	(void)ctx;
	(void)errs;
	for (int k = 0; k < exp_n; k++)
		if (!memcmp(frame, exp_voice[k], 9)) {
			got.voice_known++;
			break;
		}
	if (!got.voice) {
		int best = 9 * 8 + 1;

		voice_first = exp_n;
		for (int k = 0; k < exp_n; k++) {
			int d = voice_dist(frame, exp_voice[k]);

			if (d < best) {
				best = d;
				voice_first = k;
			}
		}
	}
	if (voice_loose) {	// WAVE-X+: a receiver that may drop a burst and go on: the nearest of the next few frames sent
		int best = 9 * 8 + 1, at = voice_next;

		if (!got.voice)
			voice_next = voice_first;
		for (int k = voice_next; k < exp_n && k < voice_next + 16; k++) {
			int d = voice_dist(frame, exp_voice[k]);

			if (d < best) {
				best = d;
				at = k;
			}
		}
		if (best > 8) {
			got.voice_far++;
		} else {
			got.voice_bits += best;
			got.voice_skipped += at - voice_next;
			voice_next = at + 1;
		}
	} else if (voice_first + got.voice >= exp_n) {
		got.voice_wrong++;
		got.voice_far++;
	} else {
		int d = voice_dist(frame, exp_voice[voice_first + got.voice]);

		got.voice_wrong += d != 0;
		got.voice_far += d > 8;
		got.voice_bits += d;
	}
	got.voice++;
}

static const p25p2_sink_t sink = { s_start, s_update, s_voice, s_end, s_why, s_msg };

static bool saw_why(p25p2_why_t w)
{
	for (int i = 0; i < got.nwhy; i++)
		if (got.whys[i] == w)
			return true;
	return false;
}

static p25p2_rx_t rx;
static p25p2_frm_t fr;

// The bursts from `from` (symbol `skip` of it on) through the framer, after `noise` random symbols; then `tail`
// random symbols
static void run(int from, int skip, int noise, int tail)
{
	uint32_t total = (uint32_t)noise + (uint32_t)(tx_n - from) * P25P2_BURST_SYMS - (uint32_t)skip + (uint32_t)tail;

	for (uint32_t t = 0; t < total; t++) {
		uint8_t d;

		if (t < (uint32_t)noise || t >= total - (uint32_t)tail) {
			d = (uint8_t)(rng() & 3);
		} else {
			uint32_t k = t - (uint32_t)noise + (uint32_t)skip;

			d = air_sym_get(tx[from + k / P25P2_BURST_SYMS], (uint16_t)(k % P25P2_BURST_SYMS));
		}
		p25p2_frm_sym(&fr, d);
	}
}

#if CONFIG_P25_AES
static p25_aes_t *start_aes;	// the keys start_rx gives the receiver, before it opens (as the radio does)
#endif

static void start_rx(const p25p2_sys_t *sys)
{
	memset(&got, 0, sizeof got);
	p25p2_rx_init(&rx, &sink, NULL);
#if CONFIG_P25_AES
	rx.aes = start_aes;
#endif
	p25p2_frm_init(&fr, &rx);
	p25p2_rx_open(&rx, 0, sys);
}

static void new_channel(uint64_t seed)
{
	tx_n = 0;
	tx_sf = 0;
	exp_n = 0;
	tx_seed = seed;
	tx_ess_n = 0;
#if CONFIG_P25_AES
	tx_enc = false;
	tx_ks_n = 0;
#endif
}

static const p25p2_sys_t sys = { 0xBEE00, 0x123, 0x293 };

// A clear call from its PTT to its end, joined mid-superframe
static void testCall(void)
{
	static const int sf0[6] = { T_IDLE, T_IDLE, T_PTT, T_PTT, T_V4, T_ACTIVE };
	static const int sfv[6] = { T_V4, T_V4, T_V4, T_V2, T_V4, T_ACTIVE };
	static const int sfe[6] = { T_V4, T_V4, T_V2, T_END, T_END, T_IDLE };

	new_channel(p25p2_seed(sys.wacn, sys.sysid, sys.nac));
	ess_make(P25_ALGID_CLEAR, 0);
	tx_superframe(sf0);
	for (int i = 0; i < 3; i++)
		tx_superframe(sfv);
	tx_superframe(sfe);
	tx_isch(0);
	start_rx(&sys);
	run(1, 37, 500, 0);	// in from burst 1, symbol 37: the first S-ISCH locks at burst 2, the first I-ISCH at 4
	CHECK(got.starts == 1 && got.call.have_src && got.call.src == 1234567 && got.call.have_dst && got.call.dst == 100 &&
	      got.call.group && got.call.have_alg && got.call.algid == P25_ALGID_CLEAR, "call start: %d, src %u dst %u",
	      got.starts, got.call.src, got.call.dst);
	CHECK(got.voice == exp_n && !voice_first && !got.voice_wrong, "voice: %d of %d, %d wrong", got.voice, exp_n, got.voice_wrong);
	CHECK(got.ends == 1 && got.end_why == P25P2_WHY_END_PTT, "end: %d (%d)", got.ends, got.end_why);
	// The SACCH after the ends says the slot is idle
	CHECK(saw_why(P25P2_WHY_NONE) && saw_why(P25P2_WHY_END_PTT) && rx.why == P25P2_WHY_IDLE &&
	      !saw_why(P25P2_WHY_WEAK), "reasons");
	CHECK(rx.stats.ess >= 3 && !rx.stats.ess_fail && !rx.stats.rs_fail && !rx.stats.crc_fail && !rx.stats.duid_bad,
	      "ESS %u, failures %u %u %u %u", rx.stats.ess, rx.stats.ess_fail, rx.stats.rs_fail, rx.stats.crc_fail,
	      rx.stats.duid_bad);
	CHECK(rx.stats.why[P25P2_WHY_NONE] >= 1 && rx.stats.why[P25P2_WHY_END_PTT] == 1, "reason counters");
	CHECK(got.msgs > 0, "messages handed on");
	printf("  call: %d voice frames in order, %u PDUs, %u ESS\n", got.voice, rx.stats.pdus, rx.stats.ess);

	// The same channel at a random phase several times: every frame after the first readable burst
	for (int t = 0; t < 8; t++) {
		int sk = (int)(rng() % 180);

		start_rx(&sys);
		run(0, sk, (int)(rng() % 400), 0);
		CHECK(got.voice == exp_n && !voice_first && !got.voice_wrong && got.end_why == P25P2_WHY_END_PTT,
		      "phase %d: voice %d of %d, %d wrong", sk, got.voice, exp_n, got.voice_wrong);
	}
}

// No identity from the grant: no voice until the channel's own network status broadcast, then hang time
// Another talker's MAC_PTT with no end between: a new call on the channel, the old one ended without an end of the
// channel's own (P25P2_WHY_NONE), so the follower stays
static void testTalker(void)
{
	static const int sf0[6] = { T_IDLE, T_IDLE, T_PTT, T_PTT, T_V4, T_ACTIVE };
	static const int sfv[6] = { T_V4, T_V4, T_V4, T_V2, T_V4, T_ACTIVE };
	static const int sf2[6] = { T_PTT2, T_PTT2, T_V4, T_V2, T_V4, T_ACTIVE };
	static const int sfe[6] = { T_V4, T_V4, T_V2, T_END, T_END, T_IDLE };

	new_channel(p25p2_seed(sys.wacn, sys.sysid, sys.nac));
	ess_make(P25_ALGID_CLEAR, 0);
	tx_superframe(sf0);
	tx_superframe(sfv);
	tx_superframe(sf2);
	tx_superframe(sfv);
	tx_superframe(sfe);
	tx_isch(0);
	start_rx(&sys);
	run(0, 0, 300, 0);
	CHECK(got.starts == 2 && got.start_src == 7654321, "talker change: %d starts, src %u", got.starts, got.start_src);
	CHECK(got.ends == 2 && got.ends_none == 1 && got.end_why == P25P2_WHY_END_PTT, "talker change: %d ends, %d replaced",
	      got.ends, got.ends_none);
	CHECK(rx.stats.why[P25P2_WHY_END_PTT] == 1, "talker change: one END_PTT");
}

static void testSeed(void)
{
	static const int sfv[6] = { T_V4, T_V4, T_V4, T_V2, T_V4, T_ACTIVE_NSB };
	static const int sfh[6] = { T_V4, T_V4, T_V2, T_HANG, T_HANG, T_HANG };

	new_channel(p25p2_seed(sys.wacn, sys.sysid, sys.nac));
	ess_make(P25_ALGID_CLEAR, 0);
	for (int i = 0; i < 3; i++)
		tx_superframe(sfv);
	tx_superframe(sfh);
	tx_isch(0);
	start_rx(NULL);
	run(0, 0, 300, 0);
	CHECK(saw_why(P25P2_WHY_NO_SEED) && rx.stats.why[P25P2_WHY_NO_SEED] >= 1, "seed unknown first");
	CHECK(rx.have_seed && rx.seed == tx_seed && rx.stats.seeds >= 1, "seed learned from the channel");
	// Voice from the first superframe after the SACCH with the broadcast: 18 + 18 + 10 frames
	CHECK(got.voice == 46 && voice_first == 18 && !got.voice_wrong, "voice after the seed: %d from %d, %d wrong",
	      got.voice, voice_first, got.voice_wrong);
	CHECK(got.ends == 1 && got.end_why == P25P2_WHY_HANGTIME && rx.why == P25P2_WHY_HANGTIME, "hang time: %d %d",
	      got.ends, got.end_why);
	CHECK(got.call.have_src && got.call.src == 1234567, "the call's source from the voice channel user message");
}

// Encrypted: by the PTT's algorithm, by the encryption sync on late entry, by the service options; then idle
static void testEncrypted(void)
{
	static const int sf0[6] = { T_IDLE, T_IDLE, T_PTT_ENC, T_PTT_ENC, T_V4, T_ACTIVE };
	static const int sfv[6] = { T_V4, T_V4, T_V4, T_V2, T_V4, T_ACTIVE };
	static const int sfi[6] = { T_IDLE, T_IDLE, T_IDLE, T_IDLE, T_IDLE, T_IDLE };

	new_channel(p25p2_seed(sys.wacn, sys.sysid, sys.nac));
	ess_make(0x84, 0x1234);
	tx_superframe(sf0);
	tx_superframe(sfv);
	tx_superframe(sfv);
	tx_superframe(sfi);
	tx_isch(0);
	start_rx(&sys);
	run(0, 0, 200, 0);
	CHECK(got.starts == 1 && got.call.have_alg && got.call.algid == 0x84 && p25p2_call_encrypted(&got.call),
	      "encrypted call start");
	CHECK(got.voice == 0, "no voice handed on: %d", got.voice);
	CHECK(saw_why(P25P2_WHY_ENCRYPTED) && !saw_why(P25P2_WHY_NONE), "reason: encrypted");
	CHECK(got.ends == 1 && got.end_why == P25P2_WHY_IDLE && rx.why == P25P2_WHY_IDLE, "idle ends it");

	// Late entry: the encryption sync behind the first whole group of four 4V bursts says so (the frames before
	// go out: nothing said otherwise yet)
	start_rx(&sys);
	run(4, 0, 200, 0);	// from the first 4V
	CHECK(got.call.have_alg && got.call.algid == 0x84 && got.call.kid == 0x1234 && rx.stats.ess >= 1,
	      "late entry: algorithm from the ESS (%02X, %u)", got.call.algid, rx.stats.ess);
	CHECK(saw_why(P25P2_WHY_ENCRYPTED) && got.voice <= 18, "late entry: encrypted after at most a superframe (%d)",
	      got.voice);

	// Service options alone (a clear algorithm nowhere): the voice channel user message
	{
		static const int sfa[6] = { T_V4, T_V4, T_V4, T_V2, T_V4, T_ACTIVE_ENC };

		new_channel(p25p2_seed(sys.wacn, sys.sysid, sys.nac));
		ess_make(P25_ALGID_CLEAR, 0);
		tx_superframe(sfa);
		tx_superframe(sfa);
		tx_isch(0);
		start_rx(&sys);
		run(0, 0, 200, 0);
		CHECK(got.call.have_svc && (got.call.svc & P25_SVC_PROTECTED) && rx.why == P25P2_WHY_ENCRYPTED,
		      "encrypted by service options");
	}
}

#if CONFIG_P25_AES
// Encrypted with AES-256 and the key held: from the PTT, late entry (from the encryption sync), a key ID not held
static void testDecrypted(void)
{
	static const int sf0[6] = { T_IDLE, T_IDLE, T_PTT_AES, T_PTT_AES, T_V4, T_ACTIVE };
	static const int sfv[6] = { T_V4, T_V4, T_V4, T_V2, T_V4, T_ACTIVE };
	static const int sfe[6] = { T_V4, T_V4, T_V2, T_END, T_END, T_IDLE };
	static p25_aes_t rx_aes;

	new_channel(p25p2_seed(sys.wacn, sys.sysid, sys.nac));
	p25_aes_clear(&tx_aes);
	p25_aes_add(&tx_aes, 0x1234, test_key);
	p25_aes_use(&tx_aes, 0x1234);
	tx_mi = 0x1234567890abcdefull;
	ess_make(P25_ALGID_CLEAR, 0);	// (until the first 4V)
	tx_superframe(sf0);
	for (int i = 0; i < 5; i++)
		tx_superframe(sfv);
	tx_superframe(sfe);
	tx_isch(0);

	p25_aes_clear(&rx_aes);
	p25_aes_add(&rx_aes, 0x1234, test_key);
	start_aes = &rx_aes;
	start_rx(&sys);
	run(0, 0, 200, 0);
	CHECK(got.starts == 1 && got.call.algid == P25_ALGID_AES256 && got.call.keyed, "keyed call start");
	CHECK(got.voice == exp_n && !voice_first && !got.voice_wrong, "decrypted: %d of %d, %d wrong", got.voice, exp_n,
	      got.voice_wrong);
	CHECK(!saw_why(P25P2_WHY_ENCRYPTED) && got.end_why == P25P2_WHY_END_PTT, "never silent for encryption");

	// Late entry: no PTT, so no MI until the first group's encryption sync; the groups after it play
	start_aes = &rx_aes;
	start_rx(&sys);
	run(4, 0, 200, 0);
	// (the first group's 4V frames, before its encryption sync says the call is encrypted, go out as clear ones do)
	CHECK(got.voice_known >= exp_n - P25_AES_P2_FRAMES && got.voice - got.voice_known <= 16,
	      "late entry: %d of %d decrypted, %d handed on", got.voice_known, exp_n, got.voice);

	// A key ID not held: silent as without a key
	p25_aes_clear(&rx_aes);
	p25_aes_add(&rx_aes, 0x4321, test_key);
	start_aes = &rx_aes;
	start_rx(&sys);
	run(0, 0, 200, 0);
	CHECK(got.voice == 0 && !got.call.keyed && saw_why(P25P2_WHY_ENCRYPTED), "other key ID: silent (%d)", got.voice);
	start_aes = NULL;
	printf("  AES-256: %d frames decrypted\n", exp_n);
}
#endif

// Garbled bursts, then the signal gone
static void testWeakAndLost(void)
{
	static const int sfv[6] = { T_V4, T_V4, T_V4, T_V2, T_V4, T_ACTIVE };

	new_channel(p25p2_seed(sys.wacn, sys.sysid, sys.nac));
	ess_make(P25_ALGID_CLEAR, 0);
	for (int i = 0; i < 6; i++)
		tx_superframe(sfv);
	tx_isch(0);
	// Slot 0's payload hit hard from the third superframe on; ISCHs, syncs and slot 1 intact
	for (int i = 24; i < tx_n; i++) {
		if (p25p2_lch_of((uint8_t)(i % 12)))
			continue;
		for (uint16_t s = 11; s < 169; s++)
			if (rng() % 2 == 0)
				air_sym_put(tx[i], s, (uint8_t)(rng() & 3));
	}
	start_rx(&sys);
	run(0, 0, 200, 2000);
	CHECK(saw_why(P25P2_WHY_NONE) && saw_why(P25P2_WHY_WEAK), "weak after good (%d %d; voice bad %u, rs %u, duid %u)",
	      saw_why(P25P2_WHY_NONE), saw_why(P25P2_WHY_WEAK), rx.stats.voice_bad, rx.stats.rs_fail, rx.stats.duid_bad);
	CHECK(rx.stats.voice_bad > 0 || rx.stats.rs_fail > 0, "failures counted");
	CHECK(got.ends == 1 && got.end_why == P25P2_WHY_NO_SIGNAL && rx.why == P25P2_WHY_NO_SIGNAL && rx.stats.lost == 1,
	      "lost: %d %d %u", got.ends, got.end_why, rx.stats.lost);
	// Closed: nothing more
	p25p2_rx_close(&rx);
	got.starts = 0;
	run(0, 0, 100, 0);
	CHECK(got.starts == 0 && got.voice >= 0, "closed engine quiet");
}

// MAC messages and lengths
static void testMac(void)
{
	uint8_t pdu[P25P2_PDU_BYTES];
	p25p2_pdu_info_t in;
	static const uint8_t mfr[] = { 0x80 | 0x05, 0x90, 0x05, 0, 0 };

	pdu_active(pdu, 0x40, 0xABCDEF, 0x1234, true, P25P2_MAC_ACTIVE);
	p25p2_pdu_parse(pdu, false, &in, NULL, NULL);
	CHECK(in.have_src && in.src == 0xABCDEF && in.have_dst && in.dst == 0x1234 && in.group && in.have_svc &&
	      in.svc == 0x40, "group voice channel user");
	CHECK(in.have_sys && in.wacn == 0xBEE00 && in.sysid == 0x123 && in.cc == 0x293, "network status broadcast");
	CHECK(p25p2_msg_len(mfr, 10) == 5 && p25p2_msg_len(mfr, 4) == 0, "manufacturer's message length");
	{
		static const uint8_t page[2] = { 0x12, 0x02 }, nul[1] = { 0 }, unknown[1] = { 0x7F };

		CHECK(p25p2_msg_len(page, 20) == 11 && p25p2_msg_len(nul, 9) == 9 && p25p2_msg_len(unknown, 9) == 0,
		      "paging, null, unknown");
	}
	pdu_ptt(pdu, 0x80, 0x112233, 0);
	p25p2_pdu_parse(pdu, true, &in, NULL, NULL);
	CHECK(in.have_alg && in.algid == 0x80 && in.kid == 0x1234 && in.src == 0x112233 && !in.have_dst, "PTT, no group");
	pdu_simple(pdu, P25P2_MAC_END_PTT);
	p25p2_pdu_parse(pdu, true, &in, NULL, NULL);
	CHECK(in.cc == 0x293 && !in.have_src && in.dst == 100, "END_PTT");
	// The signaling payload's round trip, with errors up to the code's capacity
	for (int facch = 0; facch < 2; facch++) {
		int bad = 0;

		for (int t = 0; t < 100; t++) {
			uint8_t burst[P25P2_BURST_BYTES], out[P25P2_PDU_BYTES];
			int cap = facch ? 9 : 11, r;

			for (int i = 0; i < P25P2_PDU_BYTES; i++)
				pdu[i] = (uint8_t)rng();
			memset(pdu + (facch ? 18 : 21), 0, P25P2_PDU_BYTES - (facch ? 18 : 21));
			p25p2_pdu_crc_set(pdu, facch);
			memset(burst, 0, sizeof burst);
			p25p2_oemi_encode(burst, facch, pdu);
			// Hexbit errors: three symbols each, at hexbit boundaries of the payload
			for (int e = 0; e < cap; e++) {
				int h = (e * 7 + t) % (facch ? 45 : 52), k = 0;

				for (uint16_t s = 11; s <= 168; s++) {
					if (s == 47 || s == 132 || (facch && s >= 79 && s <= 99))
						continue;
					if (k / 3 == h)
						air_sym_put(burst, s, (uint8_t)(air_sym_get(burst, s) ^ 1));
					k++;
				}
			}
			r = p25p2_oemi_decode(burst, facch, out);
			if (r != cap || memcmp(out, pdu, facch ? 20 : 23) || !p25p2_pdu_crc_ok(out, facch))
				bad++;
		}
		CHECK(!bad, "%s payload with %d hexbit errors: %d bad", facch ? "FACCH" : "SACCH", facch ? 9 : 11, bad);
	}
}

// ── The soft modem on a modeled H-DQPSK signal: pi/4 phase steps through the raised cosine IQ filter, the FM
// discriminator's frequency at 48 kHz ──
#define FS_MOD		240000
#define OSR		(FS_MOD / P25P2_SYM_RATE)
#define FIR_HALF	(4 * OSR)
#define LP_N		961	// the 8 kHz copy's low-pass, taps at FS_MOD
// WAVE-X+ (EA7JRS): the modeled signal through this firmware's demodulator. The channel model is RadioFoundry's, unchanged: phase
// steps of pi/4 at each symbol, I and Q through the standard's filter (BBAB 4.2.1), the frequency from the phase
// difference, the 8 kHz copy's low-pass ahead of its sampling. Added here: noise on I and Q, a carrier offset, the
// discriminator upside down, and a copy whose band ends lower with the equalizer that lifts it back.
#define IF_N 385	// the channel filter, taps at FS_MOD
static p25p2_dem_t dm;
static int dem_eq = 1;	// 0: the equalizer left as it starts
static int glue_active, glue_ended_at;
static int dem_glue;	// 1: through the radio's side (p25p2r.c), 256 samples at a time as the modem hands them over
static double dem_roll;	// a copy that falls off slowly: two poles at this frequency (0: none) ahead of the band's edge
static void dem_sym(uint8_t dibit, void *ctx) { p25p2_frm_sym(ctx, dibit); p25p2_dem_train(&dm, dem_eq && p25p2_frm_locked(ctx)); }
static double gauss(void)
{
	double u = (rng() + 1.0) / 4294967297.0, v = rng() / 4294967296.0;
	return sqrt(-2 * log(u)) * cos(2 * M_PI * v);
}
// snr_db: of the carrier to the noise in 12.5 kHz (1000: none). off_hz: the carrier's offset. band_hz: the copy's
// -6 dB edge. scale: counts per kHz
static int demRun(double snr_db, double off_hz, double band_hz, int invert, double scale, const int16_t *eq, int eq_n, const char *what, int need)
{
	static double hi[FIR_HALF * 2 + 1];
	static int16_t samp[4096];
	static double lp[LP_N], lp_in[LP_N];
	static double ifl[IF_N], if_re[IF_N], if_im[IF_N];
	int lp_at = 0, if_at = 0;
	uint32_t nsym;
	int first = 2;
	double sigma = snr_db >= 999 ? 0 : sqrt(0.5 * pow(10, -snr_db / 10) * FS_MOD / 12500.0);	// per I or Q sample at FS_MOD

	{
		static const int sfv[6] = { T_V4, T_V4, T_V4, T_V2, T_V4, T_ACTIVE };

		new_channel(p25p2_seed(sys.wacn, sys.sysid, sys.nac));
		ess_make(P25_ALGID_CLEAR, 0);
		for (int i = 0; i < 8; i++)
			tx_superframe(sfv);
		if (dem_glue) {	// the talker lets go and the channel is released
			static const int end[6] = { T_END, T_IDLE, T_IDLE, T_IDLE, T_IDLE, T_IDLE };

			tx_superframe(end);
		}
		tx_isch(0);
	}
	nsym = (uint32_t)(tx_n - first) * P25P2_BURST_SYMS;
	{ double hs = 0;
	for (int i = -FIR_HALF; i <= FIR_HALF; i++) {
		double t = (double)i / FS_MOD, v = 0;

		for (double f = 0; f < 7200; f += 25)
			v += (1 + cos(M_PI * f / 7200)) / 2 * cos(2 * M_PI * f * t) * (f ? 2 : 1);
		hi[i + FIR_HALF] = v; hs += v;
	}
	for (int i = 0; i <= 2 * FIR_HALF; i++) hi[i] /= hs; }	// (a steady carrier comes out at 1, for the noise's level)
	memset(lp_in, 0, sizeof lp_in);
	memset(if_re, 0, sizeof if_re); memset(if_im, 0, sizeof if_im);
	for (int i = 0; i < IF_N; i++) {
		double x = i - (IF_N - 1) / 2.0, fc = 6250.0 / FS_MOD;

		ifl[i] = (x ? sin(2 * M_PI * fc * x) / (M_PI * x) : 2 * fc) * (0.54 - 0.46 * cos(2 * M_PI * i / (IF_N - 1)));
	}
	for (int i = 0; i < LP_N; i++) {
		double x = i - (LP_N - 1) / 2.0, fc = band_hz / FS_MOD;

		lp[i] = (x ? sin(2 * M_PI * fc * x) / (M_PI * x) : 2 * fc) * (0.54 - 0.46 * cos(2 * M_PI * i / (LP_N - 1)));
	}
	start_rx(&sys);
	voice_loose = 1;
	p25p2_dem_init(&dm, invert, dem_sym, &fr);
	dm.eq = eq; dm.eq_n = (uint8_t)eq_n;
	if (dem_glue) {
		glue_frames = glue_right = glue_out = glue_next = 0; glue_nwant = exp_n;
		for (int k = 0; k < exp_n; k++) ambe_decode(exp_voice[k], glue_want[k]);
		memset(&p25, 0, sizeof p25); p25.nac = sys.nac;
		p25p2r_open(0, 1, sys.wacn, sys.sysid, sys.nac);
	}
	{
		double phase = 0, prev_ang = 0, rot = 0, r1 = 0, r2 = 0;
		uint32_t total = (nsym + 8) * OSR, ns = 0;
		static double iq_re[OSR * 2 + 2 * FIR_HALF + 4], iq_im[OSR * 2 + 2 * FIR_HALF + 4];
		uint32_t ring = OSR * 2 + 2 * FIR_HALF + 4;
		double freq_acc = 0;
		int acc_n = 0;

		memset(iq_re, 0, sizeof iq_re); memset(iq_im, 0, sizeof iq_im);
		for (uint32_t j = 0; j < total + FIR_HALF; j++) {
			uint32_t k = j / OSR;

			if (j % OSR == 0 && k < nsym) {
				uint32_t b = (uint32_t)first + k / P25P2_BURST_SYMS;

				phase += air_sym_level(air_sym_get(tx[b], (uint16_t)(k % P25P2_BURST_SYMS))) * M_PI / 4;
			}
			iq_re[j % ring] = cos(phase);
			iq_im[j % ring] = sin(phase);
			if (j < 2 * FIR_HALF)
				continue;
			// The filtered sample centered FIR_HALF back
			double re = 0, im = 0;
			for (int i = -FIR_HALF; i <= FIR_HALF; i++) {
				uint32_t at = (j - FIR_HALF + (uint32_t)(i + 0) + ring) % ring;

				re += iq_re[(at + ring - FIR_HALF) % ring] * hi[i + FIR_HALF];
				im += iq_im[(at + ring - FIR_HALF) % ring] * hi[i + FIR_HALF];
			}
			rot += 2 * M_PI * off_hz / FS_MOD;
			{ double c = cos(rot), sn = sin(rot), r2 = re * c - im * sn, i2 = re * sn + im * c; re = r2; im = i2; }
			if (sigma > 0) {	// noise, then the receiver's 12.5 kHz channel filter ahead of its discriminator
				if_re[if_at] = re + sigma * gauss(); if_im[if_at] = im + sigma * gauss();
				if_at = (if_at + 1) % IF_N;
				re = im = 0;
				for (int i = 0; i < IF_N; i++) { re += ifl[i] * if_re[(if_at + i) % IF_N]; im += ifl[i] * if_im[(if_at + i) % IF_N]; }
			}
			double ang = atan2(im, re), d = ang - prev_ang;

			prev_ang = ang;
			while (d > M_PI)
				d -= 2 * M_PI;
			while (d < -M_PI)
				d += 2 * M_PI;
			double y = d * FS_MOD / (2 * M_PI);

			if (dem_roll > 0) { double a = 1 - exp(-2 * M_PI * dem_roll / FS_MOD); r1 += a * (y - r1); r2 += a * (r1 - r2); y = r2; }
			lp_in[lp_at] = y;
			lp_at = (lp_at + 1) % LP_N;
			y = 0;
			for (int i = 0; i < LP_N; i++)
				y += lp[i] * lp_in[(lp_at + i) % LP_N];
			freq_acc += y;
			if (++acc_n == FS_MOD / 8000) {
				double v = freq_acc / acc_n / 1000 * scale * (invert ? -1 : 1);
				samp[ns++] = (int16_t)lround(v > 32000 ? 32000 : v < -32000 ? -32000 : v);
				freq_acc = 0;
				acc_n = 0;
				if (dem_glue && ns == 256) {
					p25p2r_samples(samp, (int)ns); p25p2r_poll(32);
					if (p25p2r.active) glue_active++;
					if (p25p2r.ended && !glue_ended_at) glue_ended_at = (int)(j / OSR / P25P2_BURST_SYMS);
					ns = 0;
				} else if (ns == sizeof samp / sizeof samp[0]) {
					p25p2_dem_samples(&dm, samp, (int)ns);
					ns = 0;
				}
			}
		}
		if (ns && !dem_glue)
			p25p2_dem_samples(&dm, samp, (int)ns);
	}
	voice_loose = 0;
	if (dem_glue) return glue_right;
	{ int good = got.voice - got.voice_far;
	printf("  %-56s %3d of %3d voice frames right, %4d bits off in them, %3d wrong, %2u ESS, locks %u, slips %u, lost %u\n", what, good,
	       exp_n, got.voice_bits, got.voice_far, rx.stats.ess, fr.stats.locks, fr.stats.slips, fr.stats.lost);
	if (need >= 0)
		CHECK(good >= need && got.voice_far <= 2, "%s: %d of %d voice frames right (%d wanted), %d wrong", what, good, exp_n, need, got.voice_far);
	return good; }
}

// WAVE-X+ (EA7JRS): the same signal through the radio's side: p25p2r.c, with the vocoder and the speaker stood in for
static void testRadioSide(void)
{
	uint8_t slot = 9;

	CHECK(p25t_type_slots(0) == 1 && p25t_type_slots(1) == 1 && p25t_type_slots(2) == 1 && p25t_type_slots(3) == 2 && p25t_type_slots(4) == 4 && p25t_type_slots(5) == 2, "TDMA channel types to slots");
	CHECK(p25t_chan_hz(0x1005, 851012500, 12500, 1, &slot) == 851075000 && slot == 255, "a Phase 1 channel number: the fifth channel, no slot");
	CHECK(p25t_chan_hz(0x1005, 851012500, 12500, 2, &slot) == 851037500 && slot == 1, "a two-slot channel number: the carrier is the number over two, the slot what is left");
	CHECK(p25t_chan_hz(0x1004, 851012500, 12500, 2, &slot) == 851037500 && slot == 0, "... its other slot, on the same carrier");
	CHECK(p25t_chan_hz(0x1005, 0, 12500, 2, &slot) == 0, "an identifier not heard yet: no frequency");
	dem_glue = 1; glue_active = glue_ended_at = 0;
	int right = demRun(18, 150, 3800, 0, 100, NULL, 0, "", -1);
	dem_glue = 0;
	printf("the radio's side (p25p2r.c), 18 dB and 150 Hz off: %d of %d frames reached the vocoder as sent (%d decoded, %d to the speaker); talk group %u from %u; ended at burst %d of %d\n",
	       right, glue_nwant, glue_frames, glue_out, p25.tg, (unsigned)p25.src, glue_ended_at, tx_n);
	CHECK(right >= 120 && glue_frames - right <= 2 && glue_out == glue_frames, "the voice reaches the vocoder: %d of %d as sent, %d decoded", right, glue_nwant, glue_frames);
	CHECK(p25.lc_ok && p25.group && p25.tg == 100 && p25.src == 1234567 && p25.alg == P25_ALGID_CLEAR, "the screen's talk group and caller: %u from %u", p25.tg, (unsigned)p25.src);
	CHECK(p25p2r.calls >= 1 && !p25p2r.enc && glue_active > 50, "a clear call, heard");
	CHECK(p25p2r.ended && glue_ended_at >= tx_n - 12, "over when the channel is released, not before: burst %d of %d", glue_ended_at, tx_n);
	CHECK(!p25p2r.active && !p25.active, "no voice after it");
	p25p2r_close();
	CHECK(!p25p2r.open, "closed");
}

static void testDemod(void)
{
	printf("the modeled H-DQPSK signal through p25p2_dem at 8 kHz (%d voice frames sent; the first bursts go to the search):\n", 8 * 18);
	demRun(1000, 0, 3800, 0, 100, NULL, 0, "clean, the copy's band to 3.8 kHz", 120);
	demRun(1000, 0, 3800, 1, 100, NULL, 0, "the discriminator upside down (told so)", 120);
	demRun(1000, 0, 3800, 0, 1000, NULL, 0, "ten times the level", 120);
	demRun(1000, 0, 3800, 0, 12, NULL, 0, "an eighth of the level", 120);
	demRun(1000, 300, 3800, 0, 100, NULL, 0, "the carrier 300 Hz off", 120);
	demRun(1000, -600, 3800, 0, 100, NULL, 0, "the carrier 600 Hz off the other way", 110);
	demRun(25, 0, 3800, 0, 100, NULL, 0, "25 dB of signal to noise in 12.5 kHz", 120);
	demRun(18, 0, 3800, 0, 100, NULL, 0, "18 dB", 100);
	demRun(14, 0, 3800, 0, 100, NULL, 0, "14 dB", -1);
	demRun(10, 0, 3800, 0, 100, NULL, 0, "10 dB", -1);
	demRun(1000, 0, 3400, 0, 100, NULL, 0, "the copy's band cut sharp at 3.4 kHz", 120);
	demRun(1000, 0, 3000, 0, 100, NULL, 0, "... at 3.0 kHz", 110);
	demRun(1000, 0, 2700, 0, 100, NULL, 0, "... at 2.7 kHz (below what 6000 symbols a second need)", -1);
	demRun(18, 200, 3000, 0, 100, NULL, 0, "3.0 kHz, 18 dB and 200 Hz off together", -1);
	dem_roll = 2700;	// (-6 dB at 2.7 kHz, -9 dB at 3.6 kHz)
	demRun(1000, 0, 3800, 0, 100, NULL, 0, "a copy that falls off slowly from 2.7 kHz", 100);
	demRun(18, 0, 3800, 0, 100, NULL, 0, "... at 18 dB", -1);
	dem_roll = 1800;
	demRun(1000, 0, 3800, 0, 100, NULL, 0, "... from 1.8 kHz", -1);
	dem_roll = 0;
	dem_eq = 0;
	demRun(1000, 0, 3000, 0, 100, NULL, 0, "(the equalizer off) the band cut sharp at 3.0 kHz", -1);
	demRun(14, 0, 3800, 0, 100, NULL, 0, "(the equalizer off) 14 dB", -1);
	dem_eq = 1;
}

int main(void)
{
	printf("p25p2Test\n");
	testSyncs();
	testIsch();
	testDuid();
	testScrambler();
	testRs();
	testCrc();
	testVoice();
	testMac();
	testCall();
	testTalker();
	testSeed();
	testEncrypted();
#if CONFIG_P25_AES
	testDecrypted();
#endif
	testWeakAndLost();
	testDemod();
	testRadioSide();
	printf("p25p2Test: %d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
