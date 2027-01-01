// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+ DM-32: the MDC-1200 decoder (src/analog.c) on the PC, with bursts made by the radio's own encoder
// (mdc_tones): every arrival time (the preamble gives the bit clock nothing to lock on: until 2.1.46 a clean burst
// was lost for some of them), a burst recorded very low, noise, a burst read once and not three times, and nothing
// decoded out of noise alone.
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include "analog.h"
#include "mdc_names.h"
unsigned board_ticks(void) { return 0; }
static int n_chk, bad;
static void chk(int ok, const char *what, int got) { n_chk++; if (!ok) { bad++; printf("FAIL %s (%d)\n", what, got); } }
static double gauss(void) { double u = (rand() + 1.0) / (RAND_MAX + 2.0), v = (rand() + 1.0) / (RAND_MAX + 2.0); return sqrt(-2 * log(u)) * cos(6.283185307 * v); }
static int16_t x[8000];
// a burst after `lead` samples of quiet; amp: its peak; snr_db > 90: no noise. Returns how many were reported
static int burst(uint8_t op, uint8_t arg, uint16_t unit, int lead, double amp, int snr_db)
{
	uint8_t t[26];
	mdc_tones(op, arg, unit, t);
	double ph = 0, sig = snr_db > 90 ? 0 : amp / sqrt(2) / pow(10, snr_db / 20.0) * sqrt(4000.0 / 3000.0);	// noise in 3 kHz
	int n = 0;
	for (int i = 0; i < lead; i++) x[n++] = (int16_t)(sig * gauss());
	for (int b = 0; b < 208; b++) {
		int f = (t[b >> 3] >> (b & 7)) & 1 ? 1200 : 1800, e = (int)((b + 1) * 8000.0 / 1200) - (int)(b * 8000.0 / 1200);
		for (int i = 0; i < e; i++) { ph += 6.283185307 * f / 8000; x[n++] = (int16_t)(amp * sin(ph) + sig * gauss()); }
	}
	for (int i = 0; i < 400; i++) x[n++] = (int16_t)(sig * gauss());
	uint32_t c0 = an_heard.mdc_count;
	an_samples(x, n);
	return (int)(an_heard.mdc_count - c0);
}
int main(void)
{
	srand(7);
	// every arrival time, no noise: all read, each once, with its ID and its argument
	int lost = 0, twice = 0, wrong = 0, total = 0;
	for (int lead = 400; lead < 414; lead++)
		for (int u = 1; u < 65536; u += 97) {
			uint8_t arg = (uint8_t)(u & 1 ? 0x80 : 0);
			int k = burst(0x01, arg, (uint16_t)u, lead, 6000, 99);
			total++;
			if (k == 0) lost++; else if (k > 1) twice++;
			if (k && (an_heard.mdc_unit != u || an_heard.mdc_op != 0x01 || an_heard.mdc_arg != arg)) wrong++;
		}
	chk(lost == 0, "clean bursts lost, any arrival time", lost);
	chk(twice == 0, "a burst reported more than once", twice);
	chk(wrong == 0, "a wrong ID", wrong);
	// the same burst again at once is the same burst (200 ms); after a pause it is a new one
	burst(0x01, 0x80, 0x1234, 400, 6000, 99);
	static int16_t quiet[4000];
	an_samples(quiet, 4000);
	chk(burst(0x01, 0x80, 0x1234, 400, 6000, 99) == 1, "the same ID again after half a second", 0);
	// recorded very low (a peak of 20 in 32768, as a recording from the air had it) and very high
	chk(burst(0x30, 0x01, 0x0001, 405, 20, 99) == 1 && an_heard.mdc_op == 0x30 && an_heard.mdc_unit == 1, "a burst at a peak of 20", an_heard.mdc_op);
	chk(burst(0x01, 0x00, 0x6522, 403, 32000, 99) == 1 && an_heard.mdc_unit == 0x6522, "a burst at full scale", an_heard.mdc_unit);
	// noise: how many of 300 are read with their ID (2.1.45 read 94 %, 76 % and 50 %)
	static const int snr[3] = { 14, 10, 8 }, least[3] = { 97, 85, 60 };
	for (int s = 0; s < 3; s++) {
		int ok = 0, bad_id = 0;
		for (int k = 0; k < 300; k++) {
			uint16_t u = (uint16_t)(rand() & 0xFFFF);
			if (burst(0x01, 0x80, u, 300 + rand() % 200, 6000, snr[s])) { if (an_heard.mdc_unit == u) ok++; else bad_id++; }
		}
		printf("  %2d dB: %d %% read\n", snr[s], ok / 3);
		chk(ok / 3 >= least[s], "read in noise, %", ok / 3);
		chk(bad_id == 0, "a wrong ID in noise", bad_id);
	}
	// noise alone, 20 minutes: nothing
	uint32_t c0 = an_heard.mdc_count;
	for (int k = 0; k < 1200; k++) { for (int i = 0; i < 8000; i++) x[i] = (int16_t)(3000 * gauss()); an_samples(x, 8000); }
	chk(an_heard.mdc_count == c0, "decoded out of noise", (int)(an_heard.mdc_count - c0));
	// the names on the screen (mdc_names.h)
	{
		static const struct { uint8_t op, arg; const char *n; } nm[] = {
			{ 0x01, 0x80, "PTT start" }, { 0x01, 0x00, "PTT end" }, { 0x00, 0x81, "Emergency" }, { 0x00, 0x00, "Emergency" },
			{ 0x20, 0x00, "Emerg. ack" }, { 0x11, 0x8A, "Monitor" }, { 0x22, 0x06, "Status req" }, { 0x2B, 0x0C, "Enable" },
			{ 0x2B, 0x00, "Disable" }, { 0x2B, 0x55, "op 2B/55" }, { 0x35, 0x89, "Call alert" }, { 0x63, 0x85, "Radio check" },
			{ 0x30, 0x01, "Check ack" }, { 0x46, 0x07, "Status 07" }, { 0x47, 0x1F, "Message 1F" }, { 0x7E, 0xA5, "op 7E/A5" },
		};
		int wrong = 0, lng = 0;
		for (unsigned i = 0; i < sizeof nm / sizeof nm[0]; i++) {
			char o[13]; mdc_name(nm[i].op, nm[i].arg, o);
			if (strcmp(o, nm[i].n)) { wrong++; printf("  name %02X/%02X: %s\n", nm[i].op, nm[i].arg, o); }
		}
		for (int op = 0; op < 256; op++) for (int a = 0; a < 256; a++) { char o[13]; mdc_name((uint8_t)op, (uint8_t)a, o); if (strlen(o) > 12 || !o[0]) lng++; }
		chk(wrong == 0, "operation names", wrong);
		chk(lng == 0, "a name too long or empty", lng);
	}
	printf("mdc: %d bursts at 14 arrival times; %d checks, %d failed\n", total, n_chk, bad);
	return bad != 0;
}
