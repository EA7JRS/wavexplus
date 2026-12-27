// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// APRS 1200 con señal débil: el decodificador nuevo (afsk12.c, el de la RT-880G, 12 kHz y siete decisores) frente al
// viejo (afsk.c, 8 kHz y tres decisores), con el mismo audio y el mismo ruido. El audio se hace a 8 kHz (la toma del
// DM-32); a afsk12 se le remuestrea 8->12 igual que en aprs.c. Debe empatar sin ruido y leer MÁS tramas con ruido.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/afsk.h"
#include "../src/afsk12.h"
#include "../src/ax25.h"

static int cntA, cntB;
static void cbA(const uint8_t *f, int len, int kind, int fixed) { (void)f; (void)len; (void)kind; (void)fixed; cntA++; }
static void cbB(const uint8_t *f, int len, int fixed) { (void)f; (void)len; (void)fixed; cntB++; }

static uint32_t rng;
static double noise(void) { double s = 0; for (int i = 0; i < 12; i++) { rng = rng * 1664525u + 1013904223u; s += rng / 4294967296.0; } return s - 6; }

// modular una trama APRS como AFSK 1200 Bell 202 a 8 kHz, con ruido; devuelve el nº de muestras en buf
#define FS 8000
static uint8_t air[2048];
static double g_phase;
static int gen_frame(const char *tnc2, double level, double nse, int16_t *buf, int cap)
{
	uint8_t f[340];
	int flen = ax25_from_tnc2(tnc2, f, sizeof f);
	int bits = ax25_tx_bits(f, flen, FEC_AX25, 32, air, sizeof air);	// 32 flags de preámbulo
	int m = 0;
	double pos = 0;
	for (int lead = 0; lead < FS / 10 && m < cap; lead++) buf[m++] = (int16_t)(nse * noise());	// 100 ms de silencio con ruido
	for (int i = 0; i < bits; i++) {
		int tone = air[i >> 3] >> (7 - (i & 7)) & 1;	// 1 = 1200 Hz (mark), 0 = 2200 Hz (space)
		pos += (double)FS / 1200.0;
		for (; pos >= 1 && m < cap; pos -= 1) {
			g_phase += 2 * M_PI * (tone ? 1200.0 : 2200.0) / FS;
			double v = level * sin(g_phase) + nse * noise();
			buf[m++] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
		}
	}
	for (int tail = 0; tail < FS / 5 && m < cap; tail++) buf[m++] = (int16_t)(nse * noise());	// 200 ms de cola
	return m;
}

// remuestreador 8->12 kHz (idéntico a aprs.c) alimentando afsk12
static int16_t rs_prev; static uint32_t rs_frac;
static void feed12(const int16_t *x, int n)
{
	int16_t out[512]; int k = 0;
	const uint32_t step = (65536u * 2u) / 3u;
	int16_t a = rs_prev;
	for (int i = 0; i < n; i++) {
		int16_t b = x[i];
		while (rs_frac < 0x10000u) { out[k++] = (int16_t)(((int32_t)a * (int32_t)(0x10000u - rs_frac) + (int32_t)b * (int32_t)rs_frac) >> 16); if (k == 512) { afsk12_muestras(out, k); k = 0; } rs_frac += step; }
		rs_frac -= 0x10000u; a = b;
	}
	rs_prev = a;
	if (k) afsk12_muestras(out, k);
	afsk12_trabaja(n * 50);
}

#define T1 "EA7JRS-9>APLJRT,WIDE1-1,WIDE2-1:!3632.10N/00617.50W>090/036/A=000120 WAVE-X+"
int main(void)
{
	static int16_t buf[40000];
	const int N = 200;
	const double level = 6000;
	int fails = 0;
	printf("APRS 1200, %d tramas por nivel. Audio 8 kHz; afsk12 remuestreado 8->12.\n", N);
	printf("%-8s  %-14s  %-14s\n", "ruido", "afsk.c (viejo)", "afsk12 (nuevo)");
	double levels[] = { 0, 1500, 2000, 2500, 3000, 3500 };
	long a_sum = 0, b_sum = 0;
	for (int li = 0; li < 6; li++) {
		double nse = levels[li];
		// afsk.c (8 kHz directo)
		rng = 12345; g_phase = 0; cntA = 0; afsk_init(cbA);
		for (int i = 0; i < N; i++) { int m = gen_frame(T1, level, nse, buf, (int)(sizeof buf / sizeof buf[0])); afsk_samples(buf, m); }
		// afsk12 (mismo audio -> 8->12)
		rng = 12345; g_phase = 0; cntB = 0; rs_prev = 0; rs_frac = 0; afsk12_inicio(cbB);
		for (int i = 0; i < N; i++) { int m = gen_frame(T1, level, nse, buf, (int)(sizeof buf / sizeof buf[0])); feed12(buf, m); }
		printf("%-8.0f  %-14d  %-14d\n", nse, cntA, cntB);
		if (nse > 0) { a_sum += cntA; b_sum += cntB; }
		if (nse == 0 && (cntA < N - 2 || cntB < N - 2)) { printf("  FALLO: sin ruido deberian leerse casi todas\n"); fails++; }
	}
	// el nuevo debe leer mas con ruido (como mide docs/pruebas de la RT-880G)
	if (!(b_sum > a_sum)) { printf("  FALLO: afsk12 no supera a afsk.c en ruido (%ld vs %ld)\n", b_sum, a_sum); fails++; }
	else printf("ok: en ruido el nuevo lee %ld tramas y el viejo %ld (%+ld)\n", b_sum, a_sum, b_sum - a_sum);
	printf(fails ? "%d FAILED\n" : "all passed\n", fails);
	return fails;
}
