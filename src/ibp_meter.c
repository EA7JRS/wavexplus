// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the IBP dash meter and the grid (ibp_meter.h)
#include "ibp_meter.h"

const char *const ibp_where[IBP_N] = {
	"New York", "Inuvik", "Mt. Umunhum", "Maui", "Masterton", "Rolystone",
	"Mt. Asama", "Novosibirsk", "Hong Kong", "Colombo", "Pretoria", "Kimathi",
	"Tel Aviv", "Lohja", "Madeira", "Buenos Aires", "Lima", "Caracas",
};

void ibp_meter_clear(ibp_meter_t *m) { for (int i = 0; i < (int)sizeof m->got; i++) m->got[i] = 0; }
void ibp_meter_put(ibp_meter_t *m, int bin, int level_db)
{
	if (bin < 0 || bin >= IBP_BINS) return;
	m->lv[bin] = (int16_t)(level_db < -32000 ? -32000 : level_db > 32000 ? 32000 : level_db);
	m->got[bin >> 3] |= (uint8_t)(1u << (bin & 7));
}
static int has(const ibp_meter_t *m, int b) { return b >= 0 && b < IBP_BINS && (m->got[b >> 3] >> (b & 7) & 1); }
// dB <-> power without libm: whole dB are enough here
static float pw(int db) { float p = 1; if (db > 0) db = 0; if (db < -90) db = -90; while (db <= -10) { p *= 0.1f; db += 10; } while (db < 0) { p *= 0.7943282f; db++; } return p; }
static int db(float p) { int d = 0; if (p <= 0) return -99; while (p >= 10) { p *= 0.1f; d += 10; } while (p < 1) { p *= 10; d -= 10; } while (p >= 1.2589254f) { p *= 0.7943282f; d++; } return d; }
// mean power (relative to ref dB) of the bins lo..hi-1 that have a level; 0 if fewer than half
static float mean(const ibp_meter_t *m, int lo, int hi, int ref)
{
	float s = 0; int n = 0;
	for (int b = lo; b < hi; b++) if (has(m, b)) { s += pw(m->lv[b] - ref); n++; }
	return 2 * n < hi - lo ? 0 : s / (float)n;
}
// The level is read every 100 ms, so the callsign's elements (54 ms at 22 WPM) blur and its gaps do not show the
// noise. What does show is the first dash: the only full second at full power, with a 10 dB step down after it (or a
// fall to the noise). So the end of the first dash is where the second before it is (near) the loudest of the slot and
// the second after it drops the most. The four dashes are then read in their middle 0.6 s, each boundary found again
// within a few bins (a short gap between dashes). Their powers fall as 1, 1/10, 1/100, 1/1000 on top of the noise:
// a fit of p = S a + N (relative error) gives the signal and the noise, so a dash counts while it stands 3 dB over N.
ibp_result_t ibp_meter_read(const ibp_meter_t *m)
{
	ibp_result_t r = { 0, 0, 0 };
	int ref = -32768;
	for (int b = 0; b < IBP_BINS; b++) if (has(m, b) && m->lv[b] > ref) ref = m->lv[b];
	if (ref == -32768) return r;
	float best = 0, a[IBP_BINS + 1], am = 0;
	for (int t = 10; t <= IBP_BINS - 10; t++) { a[t] = mean(m, t - 10, t, ref); if (a[t] > am) am = a[t]; }
	int e = -1;     // the end of the first dash
	for (int t = 25; t <= IBP_BINS - 30; t++) {
		const float A = a[t], B = mean(m, t, t + 10, ref);
		if (A < am * 0.63f || A <= 0) continue;    // within 2 dB of the loudest second
		const float sc = B > 0 ? A / B : 1e6f;
		if (sc > best) { best = sc; e = t; }
	}
	if (e < 0 || best < 2) return r;                    // no step after the loudest second: no dash ladder
	float p[4]; int t0 = e - 10;         // where the dash being read starts
	for (int k = 0; k < 4; k++) {
		if (k) {    // the next boundary: the biggest drop within -1..+3 bins of where it should be
			int bt = t0 + 10; float bs = 0;
			for (int t = t0 + 9; t <= t0 + 13 && t + 10 <= IBP_BINS; t++) { const float A = mean(m, t - 10, t, ref), B = mean(m, t, t + 10, ref), sc = B > 0 ? A / B : 0; if (sc > bs) { bs = sc; bt = t; } }
			t0 = bt;
		}
		p[k] = t0 + 8 <= IBP_BINS ? mean(m, t0 + 2, t0 + 8, ref) : 0;
	}
	// weighted least squares: minimise sum ((S a_k + N - p_k) / p_k)^2
	static const float al[4] = { 1, 0.1f, 0.01f, 0.001f };
	float saa = 0, sa = 0, s1 = 0, sap = 0, sp = 0;
	for (int k = 0; k < 4; k++) { if (p[k] <= 0) continue; const float w = 1 / (p[k] * p[k]); saa += w * al[k] * al[k]; sa += w * al[k]; s1 += w; sap += w * al[k] * p[k]; sp += w * p[k]; }
	const float det = saa * s1 - sa * sa;
	if (det <= 0) return r;
	float S = (sap * s1 - sa * sp) / det, N = (saa * sp - sa * sap) / det;
	if (N < p[3] * 0.05f) N = p[3] * 0.05f;   // a floor: below that the fit is only rounding
	if (S <= 0) return r;
	const int snr = db(S / N);
	r.snr = (int8_t)(snr > 99 ? 99 : snr);
	if (snr < 6) return r;
	r.heard = 1;
	for (int k = 0; k < 4 && S * al[k] >= 2 * N; k++) r.dashes = (uint8_t)(k + 1);
	return r;
}

ibp_cell_t ibp_grid[IBP_N][IBP_NB];
void ibp_grid_clear(void)
{
	for (int i = 0; i < IBP_N; i++) for (int k = 0; k < IBP_NB; k++) { ibp_grid[i][k].res = IBP_UNSEEN; ibp_grid[i][k].snr = 0; ibp_grid[i][k].min = 0; }
}
void ibp_grid_put(int beacon, int band, ibp_result_t r, uint32_t sod)
{
	if (beacon < 0 || beacon >= IBP_N || band < 0 || band >= IBP_NB) return;
	ibp_cell_t *c = &ibp_grid[beacon][band];
	c->res = (uint8_t)(r.heard ? 1 + r.dashes : 0); c->snr = r.snr; c->min = (uint16_t)(sod % 86400u / 60u);
}
