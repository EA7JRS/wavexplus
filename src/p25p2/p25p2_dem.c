// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: P25 Phase 2 receive, from the FM discriminator at 8 kHz to symbols (p25p2_dem.h).
#include <string.h>
#include "p25p2_dem.h"

// 8 kHz to 48 kHz: a windowed sinc cut at 4 kHz, 8 taps a phase, each phase adding up to 1 (Q14). Output 6n + p is the
// sum over k of up[p][k] x[n - k]
static const int16_t up[P25P2_DEM_UP][P25P2_DEM_TAPS] = {
	{    -28,    102,   -392,   1299,  16205,  -1044,    320,    -78 },
	{    -83,    359,  -1303,   4534,  14659,  -2330,    712,   -164 },
	{   -136,    624,  -2159,   8238,  11823,  -2618,    784,   -172 },
	{   -172,    784,  -2618,  11823,   8238,  -2159,    624,   -136 },
	{   -164,    712,  -2330,  14659,   4534,  -1303,    359,    -83 },
	{    -78,    320,  -1044,  16205,   1299,   -392,    102,    -28 }
};

#define COMPARE 48	// symbols between two looks at the instants

void p25p2_dem_init(p25p2_dem_t *d, int invert, p25p2_sym_fn out, void *ctx)
{
	memset(d, 0, sizeof *d);
	d->out = out; d->ctx = ctx; d->invert = (int8_t)(invert ? 1 : 0);
	d->w[P25P2_DEM_EQ_TAPS / 2] = 4096;
}
void p25p2_dem_train(p25p2_dem_t *d, int on)
{
	if (!on && d->train) { memset(d->w, 0, sizeof d->w); d->w[P25P2_DEM_EQ_TAPS / 2] = 4096; }
	d->train = (uint8_t)(on != 0);
}
// how far a step is from the nearest level, and that level's dibit
static inline int32_t off_level(int32_t v, int32_t unit, uint8_t *dibit)
{
	int32_t a = v < 0 ? -v : v, outer = a >= 2 * unit, t = outer ? 3 * unit : unit, e = a - t;
	if (dibit) *dibit = (uint8_t)(v >= 0 ? (outer ? 1 : 0) : (outer ? 3 : 2));	// +3 01, +1 00, -1 10, -3 11
	return e < 0 ? -e : e;
}
static void sample48(p25p2_dem_t *d, int32_t y)
{
	d->sum += y - d->ring[d->ring_at]; d->ring[d->ring_at] = y; d->ring_at = (uint8_t)((d->ring_at + 1) & (P25P2_DEM_SPS - 1));
	uint8_t m = d->m; d->m = (uint8_t)((m + 1) & (P25P2_DEM_SPS - 1));
	if (d->since < 255) d->since++;
	d->sums[d->sums_at] = d->sum; d->sums_at = (uint8_t)((d->sums_at + 1) & (P25P2_DEM_EQ_SPAN - 1));
	int32_t v = d->sum * 16 - d->dc;			// this instant's step
	int32_t u = d->unit;
	if (u > 0) d->err[m] += (uint32_t)off_level(v, u, 0) >> 4;
	if (m != (uint8_t)((d->phase + 2 * P25P2_DEM_SPS) & (P25P2_DEM_SPS - 1)) || d->since < P25P2_DEM_SPS - 2) return;
	d->since = 0;
	// a symbol: the one whose instant was two symbols ago, so the equalizer has the sums either side of it
	#define SUM_AT(k) d->sums[(d->sums_at - 1 - 2 * P25P2_DEM_SPS + (k) * (P25P2_DEM_SPS / 2)) & (P25P2_DEM_EQ_SPAN - 1)]	/* k: -4..4 half symbols later */
	v = SUM_AT(0) * 16 - d->dc;
	{ int32_t a = v < 0 ? -v : v; d->absacc += (uint32_t)(a >> 4); if (++d->absn == 256) {	// equally likely levels: the mean size is 2 units
		int32_t nu = (int32_t)(d->absacc / 32); d->unit = d->started ? d->unit + (nu - d->unit) / 2 : nu; if (d->unit < 16) d->unit = 16; d->started = 1; d->absacc = 0; d->absn = 0; } }
	if (!d->started) { if (d->absn >= 32) { d->unit = (int32_t)(d->absacc * 16 / d->absn / 2); if (d->unit < 16) d->unit = 16; } }
	u = d->unit;
	if (u <= 0) return;
	// through the equalizer, in 1/256 of a unit
	int32_t in[P25P2_DEM_EQ_TAPS], q = 0;
	for (int k = 0; k < P25P2_DEM_EQ_TAPS; k++) {
		int32_t t = (SUM_AT(k - P25P2_DEM_EQ_TAPS / 2) * 16 - d->dc) * 16 / (u / 16 ? u / 16 : 1);	// (v / u) x 256
		if (t > 2047) t = 2047;
		if (t < -2047) t = -2047;
		in[k] = t; q += d->w[k] * t;
	}
	q >>= 12;
	uint8_t dibit; int32_t e = off_level(q, 256, &dibit);
	static const int8_t lvl[4] = { 1, 3, -1, -3 };
	e = q - lvl[dibit] * 256;
	d->dc += e * (u / 256) / 64;				// what is left over is the carrier's offset
	if (d->train)						// least mean squares: each tap against the error it helped make
		for (int k = 0; k < P25P2_DEM_EQ_TAPS; k++) {
			int32_t nw = d->w[k] - ((e * in[k] + 8192) >> 14);
			d->w[k] = (int16_t)(nw > 16000 ? 16000 : nw < -16000 ? -16000 : nw);
		}
	d->out(dibit, d->ctx);
	if (++d->nsym >= COMPARE) {				// the instants compared: one step towards a better neighbour
		uint8_t p = d->phase, lo = (uint8_t)((p + P25P2_DEM_SPS - 1) & (P25P2_DEM_SPS - 1)), hi = (uint8_t)((p + 1) & (P25P2_DEM_SPS - 1));
		uint32_t best = d->err[p]; uint8_t to = p, all = p;
		for (uint8_t i = 0; i < P25P2_DEM_SPS; i++) if (d->err[i] + d->err[i] / 8 < d->err[all]) all = i;
		if (d->err[lo] + d->err[lo] / 8 < best) { best = d->err[lo]; to = lo; }
		if (d->err[hi] + d->err[hi] / 8 < best) { best = d->err[hi]; to = hi; }
		// a better instant further away than a neighbour: taken at once while no signal has been followed yet, else
		// only after it stayed better for a while (a jump can lose or repeat a symbol; a step to a neighbour never does)
		if (all != p && all != lo && all != hi) { if (!d->tracking || ++d->far >= 6) { to = all; d->far = 0; d->tracking = 0; } }
		else { d->far = 0; if (to == p && d->started && d->settled < 255 && ++d->settled >= 3) d->tracking = 1; }
		if (to != p) d->settled = 0;
		// noise sits about half a unit from the levels on average, a clean signal next to none
		{ uint32_t mean = d->err[to] / COMPARE, full = (uint32_t)u / 16 / 2; d->quality = (uint16_t)(mean >= full ? 0 : 100 - 100 * mean / (full ? full : 1)); }
		d->phase = to; d->nsym = 0; memset(d->err, 0, sizeof d->err);
	}
}
void p25p2_dem_samples(p25p2_dem_t *d, const int16_t *x, int n)
{
	for (int i = 0; i < n; i++) {
		int32_t s = d->invert ? -x[i] : x[i];
		if (d->eq_n) {					// the board's equalizer, at 8 kHz
			d->eqh[d->eq_at] = (int16_t)s; d->eq_at = (uint8_t)((d->eq_at + 1) & 15);
			int32_t acc = 0;
			for (int k = 0; k < d->eq_n; k++) acc += d->eq[k] * d->eqh[(d->eq_at - 1 - k) & 15];
			s = acc >> 14; if (s > 32767) s = 32767; if (s < -32768) s = -32768;
		}
		d->hist[d->hist_at] = (int16_t)s; d->hist_at = (uint8_t)((d->hist_at + 1) & (P25P2_DEM_TAPS - 1));
		for (int p = 0; p < P25P2_DEM_UP; p++) {
			int32_t acc = 0;
			for (int k = 0; k < P25P2_DEM_TAPS; k++) acc += up[p][k] * d->hist[(d->hist_at - 1 - k) & (P25P2_DEM_TAPS - 1)];
			sample48(d, acc >> 14);
		}
	}
}
