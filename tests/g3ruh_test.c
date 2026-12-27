// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// APRS FSK 4800 (G3RUH) de señal débil: el decodificador nuevo (afsk12.c g3ruh_*, 3 decisores + confianza/FEC, el de la
// RT-880G) frente al viejo (fsk48.c, un decisor), con la misma señal. Se codifica la línea G3RUH EXACTA del tracker
// APRS LoRa+ (revuelto x^17+x^12, NRZI, HDLC), se pasa por el discriminador del DM-32 a 24 kHz (shaping GFSK BT 0.5,
// ppm, ruido) y se decodifica con los dos. Debe: (1) leer la trama del tracker limpia (misma grafía APRS que el resto
// del ecosistema) y (2) leer MÁS tramas con ruido.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "fsk48.h"
#include "afsk12.h"
#include "ax25.h"

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

// callbacks: fsk48 (con kind) y g3ruh (sin kind); cada uno cuenta sus tramas
static char got[8][200]; static int ngot;
static void cb48(const uint8_t *f, int len, int kind, int fixed, void *ctx) { (void)kind; (void)fixed; (void)ctx; if (ngot < 8) ax25_to_tnc2(f, len, got[ngot++], 200); }
static void cbg3(const uint8_t *f, int len, int fixed) { (void)fixed; if (ngot < 8) ax25_to_tnc2(f, len, got[ngot++], 200); }

// ---- señal: símbolos (+1/-1) a 4800/s, como los da el discriminador a 24 kHz (de fsk48_test.c) ----
static double gauss_rand(void) { double u = (rand() + 1.0) / (RAND_MAX + 2.0), v = (rand() + 1.0) / (RAND_MAX + 2.0); return sqrt(-2 * log(u)) * cos(2 * M_PI * v); }
static double shape(double t, double bt) { if (bt <= 0) return (t >= 0 && t < 1) ? 1 : 0; double s = sqrt(log(2.0)) / (2 * M_PI * bt); return 0.5 * (erf(t / (sqrt(2.0) * s)) - erf((t - 1) / (sqrt(2.0) * s))); }
static int16_t sig[60000];
static int make_signal(const int8_t *sym, int nsym, double bt, double amp, double dc, double ppm, double noise, double phase, int pre)
{
	int n = 0;
	for (int i = 0; i < pre; i++) sig[n++] = (int16_t)(dc + noise * gauss_rand());
	double step = (1.0 + ppm * 1e-6) * FSK48_BAUD / FSK48_FS;
	for (double t = -phase; t < nsym + 2 && n < (int)(sizeof sig / sizeof sig[0]) - 2000; t += step) {
		double v = 0; int k0 = (int)floor(t) - 3;
		for (int k = k0; k <= k0 + 6; k++) if (k >= 0 && k < nsym) v += sym[k] * shape(t - k, bt);
		double s = dc + amp * v + noise * gauss_rand();
		sig[n++] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
	}
	for (int i = 0; i < 1200; i++) sig[n++] = (int16_t)(dc + noise * gauss_rand());
	return n;
}
static int8_t syms[20000];
// la línea del DM-32 (fsk48_tx_build/chunk): misma convención G3RUH que el tracker (probada bit a bit en fsk48_test.c)
static int our_symbols(const uint8_t *f, int len, int lead_ms)
{
	int q = fsk48_tx_build(f, len, FEC_AX25, lead_ms), n = 0; uint8_t c[36]; int r;
	while ((r = fsk48_chunk(c)) != 0) {
		for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) { int d = c[i] >> (6 - 2 * j) & 3; syms[n++] = (int8_t)(d == 1 ? 1 : d == 3 ? -1 : 0); }
		if (r == 2) break;
	}
	(void)q; return n;
}
// decodificar la misma señal con fsk48 (viejo) o g3ruh (nuevo)
static int dec_fsk48(int nsym, double noise)
{
	int n = make_signal(syms, nsym, 0.5, 6000, 0, 0, noise, 0.37, 2400);
	ngot = 0; fsk48_rx_start(0, cb48, 0);
	for (int i = 0; i < n; i += 240) fsk48_samples(sig + i, n - i < 240 ? n - i : 240);
	return ngot;
}
static int dec_g3ruh(int nsym, double noise)
{
	int n = make_signal(syms, nsym, 0.5, 6000, 0, 0, noise, 0.37, 2400);
	ngot = 0; g3ruh_inicio(cbg3);
	for (int i = 0; i < n; i += 240) g3ruh_muestras(sig + i, n - i < 240 ? n - i : 240);
	return ngot;
}

int main(void)
{
	const char *tnc2 = "EA7JRS-9>APLJRT,WIDE1-1,WIDE2-1:!3632.10N/00617.50W>090/036/A=000120 WAVE-X+";
	uint8_t f[340]; int len = ax25_from_tnc2(tnc2, f, sizeof f);
	int nsym = our_symbols(f, len, 150);	// 150 ms de banderas

	// (1) compatibilidad: la trama del tracker, limpia, por los dos
	srand(1); CHECK(dec_fsk48(nsym, 0) == 1 && strcmp(got[0], tnc2) == 0, "fsk48 lee la trama del tracker sin ruido");
	srand(1); CHECK(dec_g3ruh(nsym, 0) == 1 && strcmp(got[0], tnc2) == 0, "g3ruh lee la trama del tracker sin ruido");

	// (2) señal débil: 50 tramas por Eb/N0; el nuevo debe leer >= y, en el codo, mas
	printf("tramas de 50, Eb/N0 en dB (G3RUH 4800):\n%-6s  %-14s  %-14s\n", "Eb/N0", "fsk48 (viejo)", "g3ruh (nuevo)");
	long sum48 = 0, sumg3 = 0;
	double ebno[] = { 12, 10, 9, 8, 7, 6 };
	for (int e = 0; e < 6; e++) {
		double noise = 6000.0 * sqrt(5.0 / 2.0) / pow(10.0, ebno[e] / 20.0);	// Eb/N0 sobre las 5 muestras del bit
		int o48 = 0, og3 = 0;
		srand(100 + e); for (int i = 0; i < 50; i++) o48 += dec_fsk48(nsym, noise);
		srand(100 + e); for (int i = 0; i < 50; i++) og3 += dec_g3ruh(nsym, noise);
		printf("%-6.0f  %-14d  %-14d\n", ebno[e], o48, og3);
		sum48 += o48; sumg3 += og3;
		CHECK(og3 + 1 >= o48, "a %.0f dB g3ruh no empeora (%d vs %d)", ebno[e], og3, o48);
	}
	CHECK(sumg3 > sum48, "g3ruh lee mas tramas en total (%ld vs %ld)", sumg3, sum48);
	printf("en ruido el nuevo lee %ld tramas y el viejo %ld (%+ld)\n", sumg3, sum48, sumg3 - sum48);
	printf("%d checks, %d failed\n", checks, fails);
	return fails;
}
