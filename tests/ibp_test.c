// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// IBP (ibp.c): the schedule against the APRS LoRa+ app's (SelfTest.kt) and the dash meter on synthetic slots
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "ibp_meter.h"

static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL %s (line %d)\n", what, __LINE__); } } while (0)

static const char *morse(char c)
{
	static const char *const az[26] = { ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-", ".-..", "--",
		"-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--.." };
	static const char *const d[10] = { "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----." };
	return c >= 'A' && c <= 'Z' ? az[c - 'A'] : c >= '0' && c <= '9' ? d[c - '0'] : "";
}
static unsigned rnd = 12345;
static double noise(double sd) { double s = 0; for (int i = 0; i < 12; i++) { rnd = rnd * 1103515245u + 12345u; s += (rnd >> 8 & 0xFFFF) / 65536.0; } return (s - 6) * sd; }
// a slot at 1 ms resolution: the callsign at 22 WPM from lead ms, a 3-unit gap, the four dashes (gap ms between them),
// at peak dB (100 W) and 10 dB less each; noise floor fl; then averaged into 100 ms bins as a level meter would
static void slot(ibp_meter_t *m, const char *call, int lead, int gap, double peak, double fl, double sd)
{
	static double s[10000];
	for (int i = 0; i < 10000; i++) s[i] = -1e9;
	const double u = 1200.0 / 22; double t = lead;
	for (const char *c = call; *c; c++) {
		for (const char *e = morse(*c); *e; e++) { const double len = (*e == '-' ? 3 : 1) * u; for (int i = (int)t; i < (int)(t + len) && i < 10000; i++) s[i] = peak; t += len + u; }
		t += 2 * u;
	}
	for (int k = 0; k < 4; k++) { for (int i = (int)t; i < (int)t + 1000 && i < 10000; i++) s[i] = peak - 10 * k; t += 1000 + gap; }
	ibp_meter_clear(m);
	for (int b = 0; b < IBP_BINS; b++) {
		double pw = 0;      // power sum of signal and noise over the bin, as dB
		for (int i = b * 100; i < b * 100 + 100; i++) { double x = s[i] > -1e8 ? s[i] : -1e9; pw += __builtin_pow(10, x / 10) + __builtin_pow(10, fl / 10); }
		double db = 10 * __builtin_log10(pw / 100) + noise(sd);
		ibp_meter_put(m, b, (int)(db < 0 ? db - 0.5 : db + 0.5));
	}
}

int main(int argc, char **argv)
{
	(void)argc; (void)argv;
	// the schedule: the same cases as the app's SelfTest.kt (Date0 = UTC midnight)
	CHECK(ibp_slot(0) == 0 && ibp_slot(35) == 3 && ibp_slot(180) == 0 && ibp_slot(86399) == 17, "slot");
	CHECK(!strcmp(ibp_beacons[ibp_on_air(0, 5)].call, "4U1UN") && !strcmp(ibp_beacons[ibp_on_air(1, 5)].call, "YV5B") && !strcmp(ibp_beacons[ibp_on_air(4, 5)].call, "CS3B"), "20 m 4U1UN, 17 m YV5B, 10 m CS3B at slot 0");
	CHECK(!strcmp(ibp_beacons[ibp_on_air(1, 15)].call, "4U1UN"), "4U1UN on 17 m in slot 1");
	CHECK(ibp_wait(0, 0, 5) == 0 && ibp_wait(0, 1, 5) == 5 && ibp_wait(14, 0, 5) == 135 && ibp_wait(14, 4, 5) == 0, "seconds until");
	CHECK(ibp_band_of(0, 5) == 0 && ibp_band_of(0, 15) == 1 && ibp_band_of(0, 45) == 4 && ibp_band_of(0, 55) == -1, "4U1UN climbs a band a slot, then is off");
	{ int on = 0; for (int s = 0; s < 18; s++) on += ibp_band_of(13, (uint32_t)s * 10) >= 0; CHECK(on == 5, "a beacon is on the air 5 slots of 18"); }
	CHECK(ibp_band(14100000) == 0 && ibp_band(28200500) == 4 && ibp_band(14102000) == -1 && ibp_band(7000000) == -1, "band of a frequency");
	{ int32_t la, lo; CHECK(ibp_pos(14, &la, &lo) && la > 3279000 && la < 3282000 && lo > -1722000 && lo < -1719000, "CS3B IM12jt: 32.81 N 17.21 W");
	  CHECK(ibp_pos(0, &la, &lo) && la > 4075000 && la < 4080000 && lo > -7400000 && lo < -7390000, "4U1UN FN30as near 40.77 N 73.96 W"); }

	// the meter
	ibp_meter_t m; ibp_result_t r;
	slot(&m, "OH2B", 50, 0, -80, -110, 1); r = ibp_meter_read(&m);
	CHECK(r.heard && r.dashes == 3 && r.snr >= 25, "strong, contiguous dashes: 100 W, 10 W, 1 W over the noise, 100 mW at it");
	slot(&m, "VK6RBP", 50, 100, -80, -110, 1); r = ibp_meter_read(&m);
	CHECK(r.heard && r.dashes == 3, "the longest callsign and 0.1 s between dashes");
	slot(&m, "4U1UN", 300, 0, -70, -120, 1); r = ibp_meter_read(&m);
	CHECK(r.heard && r.dashes == 4, "very strong: all four");
	slot(&m, "JA2IGY", 0, 50, -102, -110, 1); r = ibp_meter_read(&m);
	CHECK(r.heard && r.dashes == 1, "weak: callsign and the 100 W dash");
	slot(&m, "ZS6DN", 0, 0, -200, -110, 1); r = ibp_meter_read(&m);
	CHECK(!r.heard && !r.dashes, "nothing on the air: noise only");
	{ int fa = 0; for (int i = 0; i < 200; i++) { slot(&m, "OH2B", 0, 0, -200, -110, 2); fa += ibp_meter_read(&m).heard; } CHECK(fa == 0, "200 noise slots, no beacon heard"); }
	{ int ok = 0; for (int i = 0; i < 200; i++) { slot(&m, "CS3B", 50, 0, -90, -110, 2); r = ibp_meter_read(&m); ok += r.heard && r.dashes == 2; } CHECK(ok >= 190, "200 slots at 20 dB: two dashes in 95 %");
	  printf("20 dB, two dashes: %d of 200\n", ok); }
	slot(&m, "KH6RS", 100, 200, -85, -110, 1); r = ibp_meter_read(&m);
	CHECK(r.heard && r.dashes == 3, "0.2 s between dashes");
	ibp_meter_clear(&m); for (int b = 0; b < IBP_BINS; b++) ibp_meter_put(&m, b, -80 + (b & 1)); r = ibp_meter_read(&m);
	CHECK(!r.heard, "a steady carrier is not a beacon");
	{ ibp_meter_clear(&m); for (int b = 0; b < IBP_BINS; b += 2) ibp_meter_put(&m, b, -110); r = ibp_meter_read(&m); CHECK(!r.heard, "half the bins missing, noise: nothing"); }

	ibp_grid_clear(); CHECK(ibp_grid[3][2].res == IBP_UNSEEN, "grid starts unseen");
	r.heard = 1; r.dashes = 2; r.snr = 20; ibp_grid_put(3, 2, r, 3661); CHECK(ibp_grid[3][2].res == 3 && ibp_grid[3][2].min == 61, "grid: 2 dashes at 01:01");

	printf("ibp: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
