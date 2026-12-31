// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// The Morse decoder (analog.c) at every pitch of Settings > CW pitch (300 to 1000 Hz, by 50): each needs its tones in
// coef's table, or the decoder listens somewhere else. "CQ EA7JRS" at 20 WPM, clean.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "../src/analog.h"
uint32_t board_ticks(void) { return 0; }
int il_pos(void) { return 0; }
static double ph; static int hz;
static void emit(int dots, int on)
{
	int16_t b[480];		// 60 ms: a dot at 20 WPM
	while (dots--) { for (int i = 0; i < 480; i++) { ph += 2 * M_PI * hz / 8000; b[i] = (int16_t)(on ? 8000 * sin(ph) : 0); } an_samples(b, 480); }
}
int main(void)
{
	int fails = 0;
	for (hz = 300; hz <= 1000; hz += 50) {
		an_clear(); an_cw_pitch(hz); emit(10, 0);
		for (const char *p = "-.-. --.- / . .- --... .--- .-. ... /"; *p; p++)
			if (*p == ' ') emit(2, 0); else if (*p == '/') emit(4, 0); else { emit(*p == '-' ? 3 : 1, 1); emit(1, 0); }
		int ok = strstr(an_heard.cw, "CQ EA7JRS") != 0;
		printf("%s   CW pitch %d Hz: \"%s\"\n", ok ? "ok" : "FAIL", hz, an_heard.cw); fails += !ok;
	}
	// The speed changing from one station to the next: the text from the second word on, and the WPM shown (it read three
	// times the speed, and T TT TTT, under half the speed of the station before)
	static const int spd[] = { 30, 11, 25, 9, 20, 7, 35, 5, 15, 12 };
	hz = 700; an_clear(); an_cw_pitch(hz);
	for (unsigned k = 0; k < sizeof spd / sizeof *spd; k++) {
		int d = 1200 * 8 / spd[k]; an_heard.cw[0] = 0;
		for (int r = 0; r < 2; r++) for (const char *p = "-.-. --.- / . .- --... .--- .-. ... / .--. .- .-. .. ... / "; *p; p++) {
			int on = *p == '-' ? 3 : *p == '.', off = *p == ' ' || *p == '/' ? 2 : 1;
			for (int part = 0; part < 2; part++) for (int n = (part ? off : on) * d; n > 0; n--) { int16_t x; ph += 2 * M_PI * hz / 8000; x = (int16_t)(part ? 0 : 8000 * sin(ph)); an_samples(&x, 1); }
		}
		int w = an_heard.cw_wpm, ok = strstr(an_heard.cw, "PARIS CQ EA7JRS PARIS") && w * 100 >= spd[k] * 84 && w * 100 <= spd[k] * 116;
		printf("%s   CW at %d WPM after another speed: %d WPM \"%s\"\n", ok ? "ok" : "FAIL", spd[k], w, an_heard.cw); fails += !ok;
	}
	printf("cwpitch_test: %d failed\n", fails);
	return fails != 0;
}
