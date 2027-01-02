// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: SELCALL 5-tone core test (encode -> synthesize 8 kHz -> decode).
#include "selcall.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

#define FS 8000
static int pass, fail;
static void ok(int c, const char *m) { if (c) pass++; else { fail++; printf("FAIL %s\n", m); } }

// synthesize a tone plan into 8 kHz PCM, with optional white noise (amp 0..32767) and trailing silence
static int synth(const uint16_t *f, const uint16_t *d, int tones, int16_t *pcm, int max, double amp, double noise)
{
	int o = 0;
	for (int t = 0; t < tones; t++) {
		int ns = FS * d[t] / 1000;
		for (int i = 0; i < ns && o < max; i++) {
			double v = amp * sin(2.0 * M_PI * f[t] * i / FS);
			if (noise > 0) v += noise * ((rand() / (double)RAND_MAX) - 0.5) * 2.0;
			if (v > 32767) v = 32767;
			if (v < -32767) v = -32767;
			pcm[o++] = (int16_t)v;
		}
	}
	for (int i = 0; i < FS * 150 / 1000 && o < max; i++) pcm[o++] = 0;	// 150 ms silence terminates the message
	return o;
}

static int roundtrip(int std, const char *digits, double amp, double noise)
{
	uint16_t f[SELCALL_MAXLEN], d[SELCALL_MAXLEN];
	int n = selcall_encode(std, digits, f, d, SELCALL_MAXLEN);
	if (n < 0) return 0;
	static int16_t pcm[8 * FS];
	int ns = synth(f, d, n, pcm, sizeof pcm / sizeof pcm[0], amp, noise);
	selcall_rx_t rx; selcall_rx_init(&rx, std);
	int got = 0;
	for (int i = 0; i < ns; i += 80) {
		int blk = ns - i < 80 ? ns - i : 80;
		if (selcall_rx_samples(&rx, pcm + i, blk)) got = 1;
	}
	return got && strcmp(rx.out, digits) == 0;
}

int main(void)
{
	srand(1);
	// encode: a repeated digit becomes the repeat tone
	uint16_t f[SELCALL_MAXLEN], d[SELCALL_MAXLEN];
	int n = selcall_encode(SELCALL_CCIR, "112", f, d, SELCALL_MAXLEN);
	ok(n == 3, "CCIR 112 three tones");
	ok(f[0] == selcall_std[SELCALL_CCIR].freq[1], "CCIR first tone = 1");
	ok(f[1] == selcall_std[SELCALL_CCIR].freq[selcall_std[SELCALL_CCIR].repeat], "CCIR second tone = repeat");
	ok(f[2] == selcall_std[SELCALL_CCIR].freq[2], "CCIR third tone = 2");
	ok(selcall_encode(SELCALL_CCIR, "12G", f, d, SELCALL_MAXLEN) == -1, "bad char rejected");
	ok(selcall_encode(SELCALL_CCIR, "1E2", f, d, SELCALL_MAXLEN) == -1, "repeat digit as data rejected (CCIR E)");
	ok(selcall_encode(SELCALL_CCIR, "333", f, d, SELCALL_MAXLEN) == -1, "triple identical rejected");

	// known interop frequencies (0-9)
	ok(selcall_std[SELCALL_CCIR].freq[0] == 1981, "CCIR 0 = 1981");
	ok(selcall_std[SELCALL_ZVEI1].freq[0] == 2400, "ZVEI1 0 = 2400");
	ok(selcall_std[SELCALL_EIA].freq[0] == 600, "EIA 0 = 600");

	// clean round-trip, every standard (no 3-in-a-row; no digit that maps to the repeat tone)
	const char *seqs[] = { "12345", "09876", "4711", "1234567890", "91672", "80081", "15051" };
	const char *names[] = { "CCIR", "EEA", "ZVEI1", "ZVEI2", "EIA", "CCITT", "EURO" };
	for (int s = 0; s < SELCALL_NSTD; s++)
		for (int q = 0; q < (int)(sizeof seqs / sizeof seqs[0]); q++) {
			char m[64]; snprintf(m, sizeof m, "%s clean %s", names[s], seqs[q]);
			ok(roundtrip(s, seqs[q], 24000, 0), m);
		}

	// repeated-digit cases told apart by the repeat tone
	ok(roundtrip(SELCALL_CCIR, "1122", 24000, 0), "CCIR 1122 repeats");
	ok(roundtrip(SELCALL_ZVEI1, "7007", 24000, 0), "ZVEI1 7007 repeats");

	// moderate noise
	ok(roundtrip(SELCALL_CCIR, "12345", 24000, 3000), "CCIR 12345 with noise");
	ok(roundtrip(SELCALL_EEA, "4711", 24000, 3000), "EEA 4711 with noise");

	// three calls in a row, one second apart with a little noise: three reports of that call and nothing else
	for (int s = 0; s < SELCALL_NSTD; s++) {
		static int16_t pcm[8 * FS]; uint16_t fq[8], du[8]; int nt = selcall_encode(s, "91672", fq, du, 8), at = 0, calls = 0, good = 0;
		for (int r = 0; r < 3; r++) { at += synth(fq, du, nt, pcm + at, FS, 20000, 200); for (int i = 0; i < FS; i++) pcm[at++] = (int16_t)(rand() % 401 - 200); }
		selcall_rx_t rx; selcall_rx_init(&rx, s);
		for (int i = 0; i + 80 <= at; i += 80) if (selcall_rx_samples(&rx, pcm + i, 80)) { calls++; good += !strcmp(rx.out, "91672"); }
		char m[64]; snprintf(m, sizeof m, "%s: three calls, three reports (%d, %d good)", names[s], calls, good);
		ok(calls == 3 && good == 3, m);
	}
	ok(selcall_encode(SELCALL_EURO, "1A", f, d, SELCALL_MAXLEN) == -1, "EURO has no A");
	ok(!roundtrip(SELCALL_CCIR, "12", 24000, 0), "two digits are not reported");

	printf("selcall: %d passed, %d failed\n", pass, fail);
	return fail ? 1 : 0;
}
