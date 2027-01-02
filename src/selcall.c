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
	{ "CCITT", { 400,697,770,852,941,1209,1335,1477,1633,1800, 0,0,0,0,2300,0 }, 100, 14 },
	{ "EURO",  { 980,903,833,767,707,652,601,554,511,471, 0,0,0,0,1063,0 }, 100, 14 },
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
		if (!s->freq[tone]) return -1;			// a tone this standard does not have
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
	// angle = hz/FS of a full turn (0..180 degrees: hz below FS / 2), 64 steps a quarter and the line between two of them
	// (the nearest step alone is up to 16 Hz off: too much for EURO's tones, 40 Hz apart)
	uint32_t a = (uint32_t)hz * 65536u / FS;	// 1/256 of a step
	int neg = a > 64 * 256; if (neg) a = 128 * 256 - a;
	int i = (int)(a >> 8), fr = (int)(a & 255), c = i > 63 ? 0 : cos_q14[i] + (cos_q14[i + 1] - cos_q14[i]) * fr / 256;
	return neg ? -2 * c : 2 * c;	// 2*cos in Q14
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
	rx->quiet = 0; rx->cand = -1; rx->peak = 0; rx->done = 0;
	rx->n = 0;
	rx->out[0] = 0;
}

static void finish(selcall_rx_t *rx) { rx->last_tone = -1; rx->prev_digit = -1; rx->cand = -1; rx->peak = 0; rx->quiet = 0; rx->done = 1; }

static int process_window(selcall_rx_t *rx)
{
	const selcall_std_t *s = &selcall_std[rx->std];
	int64_t best = 0, second = 0, total = 1; int bi = -1;
	int32_t lev = 0; for (int i = 0; i < rx->win; i++) lev += rx->buf[i] < 0 ? -rx->buf[i] : rx->buf[i];
	lev /= rx->win;
	for (int i = 0; i < 16; i++) {
		if (!s->freq[i]) continue;
		int64_t p = goertzel(rx->buf, rx->win, rx->coeff[i]);
		total += p;
		if (p > best) { second = best; best = p; bi = i; }
		else if (p > second) second = p;
	}
	// a clean single tone dominates the window
	int tone = (bi >= 0 && best > second * 4 && best * 3 > total) ? bi : -1;
	if (lev < 16 || lev < rx->peak / 8) tone = -1;		// nothing there, or the noise behind a sequence that has ended
	int hop = rx->win / 3; if (hop < 1) hop = 1;
	int end_quiet = FS * 60 / 1000 / hop; if (end_quiet < 3) end_quiet = 3;	// ~60 ms of silence ends a message
	if (tone < 0) {					// quiet / noise
		// (last_tone stays: a standard sends its repeat tone for a repeated digit, so the same one again is the same one)
		rx->cand = -1;
		if (++rx->quiet < end_quiet || rx->done) return 0;
		int ok = rx->n >= SELCALL_MINLEN;
		rx->out[rx->n] = 0; finish(rx);
		if (!ok) { rx->n = 0; rx->out[0] = 0; }
		return ok;
	}
	rx->quiet = 0;
	if (lev > rx->peak) rx->peak = lev;
	if (tone == rx->last_tone) { rx->cand = tone; return 0; }	// same tone still sounding
	if (tone != rx->cand) { rx->cand = tone; return 0; }	// heard in one window only so far: the edge between two tones
	if (rx->done) { rx->done = 0; rx->n = 0; }		// the one before was handed over: a new sequence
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
