// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+ (DM-32UV): 5-tone SELCALL core (selcall.h). Integer only; 8 kHz audio.
#include "selcall.h"

#define FS 8000

// 0-9 frequencies are the standard interop values. A-F and the repeat tone vary between radios: verify on air.
const selcall_std_t selcall_std[SELCALL_NSTD] = {
	{ "CCIR",  { 1981,1124,1197,1275,1358,1446,1540,1640,1747,1860, 2400,930,2247,991,2110,1055 }, 100, 14 },
	{ "EEA",   { 1981,1124,1197,1275,1358,1446,1540,1640,1747,1860, 1055,930,2400,991,2110,2247 },  40, 14 },
	{ "ZVEI1", { 2400,1060,1160,1270,1400,1530,1670,1830,2000,2200, 2800,810,970,885,2600,680 },    70, 14 },
	{ "ZVEI2", { 2400,1060,1160,1270,1400,1530,1670,1830,2000,2200, 970,810,2800,885,2600,680 },    70, 14 },
	{ "EIA",   { 600,741,882,1023,1164,1305,1446,1587,1728,1869, 2151,2292,459,1958,2433,2076 },    33, 15 },
};

static int digit_index(char c)
{
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	if (c >= 'a' && c <= 'f') return c - 'a' + 10;
	return -1;
}

int selcall_encode(int std, const char *digits, uint16_t *freq_hz, uint16_t *dur_ms, int max)
{
	if (std < 0 || std >= SELCALL_NSTD) return -1;
	const selcall_std_t *s = &selcall_std[std];
	int n = 0, prev = -1, prev_tone = -1;
	for (const char *p = digits; *p; p++) {
		int idx = digit_index(*p);
		if (idx < 0) return -1;
		if (idx == s->repeat) return -1;		// the repeat tone can't be a data digit (reserved)
		int tone = (idx == prev) ? s->repeat : idx;	// a repeated digit goes out as the repeat tone
		if (tone == prev_tone) return -1;		// two identical tones in a row are unsendable (e.g. 3 equal digits)
		if (n >= max) return -1;
		freq_hz[n] = s->freq[tone];
		dur_ms[n] = s->tone_ms;
		n++;
		prev = idx; prev_tone = tone;
	}
	return n;
}

// ---- integer Goertzel over one window ----
static int64_t goertzel(const int32_t *x, int n, int32_t coeff)
{
	int64_t s1 = 0, s2 = 0;
	for (int i = 0; i < n; i++) {
		int64_t s0 = x[i] + ((coeff * s1) >> 14) - s2;
		s2 = s1; s1 = s0;
	}
	int64_t p = s1 * s1 + s2 * s2 - ((coeff * s1) >> 14) * s2;
	return p < 0 ? -p : p;
}

static int32_t coeff_of(uint16_t hz)
{
	// 2*cos(2*pi*hz/FS) in Q14, from an integer cosine (no libm in the firmware)
	// cos via a small Taylor-free approximation table would add weight; use the identity with fmath if present.
	// Here: compute cos with a 1024-point angle using repeated doubling is overkill; use double only on the host
	// test. The firmware builds this file too, so keep it integer: a 256-entry quarter-cosine table in Q14.
	static const int16_t cos_q14[65] = {	// cos(0..90 deg) in Q14, 64 steps
		16384,16379,16364,16340,16305,16261,16207,16143,16069,15986,15893,15791,15679,15557,15426,15286,
		15137,14978,14811,14635,14449,14256,14053,13842,13623,13395,13160,12916,12665,12406,12140,11866,
		11585,11297,11003,10702,10394,10080,9760,9434,9102,8765,8423,8076,7723,7366,7005,6639,
		6270,5897,5520,5139,4756,4370,3981,3590,3196,2801,2404,2006,1606,1205,804,402,0
	};
	// angle = hz/FS of a full turn. Map to 0..256 (quarter = 64).
	uint32_t a = ((uint32_t)hz * 256u + FS / 2) / FS;	// 0..256 for 0..FS
	a &= 255;
	int q = a / 64, r = a % 64, c;
	switch (q) {
	case 0: c = cos_q14[r]; break;
	case 1: c = -cos_q14[64 - r]; break;
	case 2: c = -cos_q14[r]; break;
	default: c = cos_q14[64 - r]; break;
	}
	return 2 * c;	// 2*cos in Q14
}

void selcall_rx_init(selcall_rx_t *rx, int std)
{
	if (std < 0 || std >= SELCALL_NSTD) std = 0;
	rx->std = (uint8_t)std;
	const selcall_std_t *s = &selcall_std[std];
	for (int i = 0; i < 16; i++) rx->coeff[i] = coeff_of(s->freq[i]);
	// window: long enough to resolve the closest tones (~70 Hz for the CCIR/EEA set), short enough that a sliding
	// window still falls fully inside the shortest tone (EIA 33 ms). Sliding with 1/3 overlap (process every win/3).
	int w = FS * (int)s->tone_ms * 45 / 100 / 1000;	// ~45% of a tone
	if (w < 128) w = 128;
	int cap = FS * (int)s->tone_ms * 60 / 100 / 1000;	// never more than 60% of a tone
	if (cap >= 128 && w > cap) w = cap;
	if (w > (int)(sizeof rx->buf / sizeof rx->buf[0])) w = sizeof rx->buf / sizeof rx->buf[0];
	rx->win = w;
	rx->fill = 0;
	rx->last_tone = -1;
	rx->prev_digit = -1;
	rx->quiet = 0;
	rx->n = 0;
	rx->out[0] = 0;
}

static void finish(selcall_rx_t *rx) { rx->last_tone = -1; rx->prev_digit = -1; }

static int process_window(selcall_rx_t *rx)
{
	const selcall_std_t *s = &selcall_std[rx->std];
	int64_t best = 0, second = 0, total = 1; int bi = -1;
	for (int i = 0; i < 16; i++) {
		int64_t p = goertzel(rx->buf, rx->win, rx->coeff[i]);
		total += p;
		if (p > best) { second = best; best = p; bi = i; }
		else if (p > second) second = p;
	}
	// a clean single tone dominates the window
	int tone = (bi >= 0 && best > second * 4 && best * 3 > total) ? bi : -1;
	int hop = rx->win / 3; if (hop < 1) hop = 1;
	int end_quiet = FS * 60 / 1000 / hop; if (end_quiet < 3) end_quiet = 3;	// ~60 ms of silence ends a message
	if (tone < 0) {					// quiet / noise
		rx->last_tone = -1;
		if (++rx->quiet >= end_quiet && rx->n > 0) { rx->out[rx->n] = 0; finish(rx); rx->quiet = 0; return 1; }
		return 0;
	}
	rx->quiet = 0;
	if (tone == rx->last_tone) return 0;		// same tone still sounding
	rx->last_tone = tone;
	// a new tone: map the repeat tone back to the previous digit
	int digit = (tone == s->repeat && rx->prev_digit >= 0) ? rx->prev_digit : tone;
	if (tone != s->repeat) rx->prev_digit = tone;
	if (rx->n < SELCALL_MAXLEN) {
		rx->out[rx->n++] = (digit < 10) ? (char)('0' + digit) : (char)('A' + digit - 10);
		rx->out[rx->n] = 0;
	}
	return 0;
}

int selcall_rx_samples(selcall_rx_t *rx, const int16_t *s, int n)
{
	int ready = 0, hop = rx->win / 3; if (hop < 1) hop = 1;
	for (int i = 0; i < n; i++) {
		rx->buf[rx->fill++] = s[i] >> 2;		// headroom for the Goertzel accumulation
		if (rx->fill >= rx->win) {
			if (process_window(rx)) ready = 1;
			// slide: keep the last (win - hop) samples for the overlap
			for (int k = hop; k < rx->win; k++) rx->buf[k - hop] = rx->buf[k];
			rx->fill = rx->win - hop;
		}
	}
	return ready;
}
