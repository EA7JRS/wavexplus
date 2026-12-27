// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// M17 end of transmission by the EOT burst (555D), the way MMDVMHost ends a stream through a hotspot / reflector:
// a run of voice frames that never set the frame-number's stop bit (0x8000), then the EOT burst, then no carrier
// (an FM receiver's noise). Before, the receiver had nothing to end the call: it drew the last syllable out into the
// noise after it until the 400 ms timeout. Now the EOT burst, sliced by fsk4 as a failed frame whose sync slot carries
// the 555D pattern, ends the call at once. Both polarities.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/m17.h"
static int vout;
int voice_room(void) { return 1; }
void voice_out(const int16_t *p) { (void)p; vout++; }
static uint32_t tk; uint32_t board_ticks(void) { return tk; }
extern uint32_t m17_eots;

// one M17 symbol -> its +-3/+-1 level, as m17tx packs the dibits (1 -> +3, 0 -> +1, 2 -> -1, 3 -> -3)
static double lvl(int d) { return d == 1 ? 3 : d == 0 ? 1 : d == 2 ? -1 : -3; }

int main(void)
{
	static uint8_t sym[200000];
	static int16_t au[400000];
	static int16_t pcm[160];
	int fails = 0;
	// the EOT burst: 555D tiled over a 192-symbol frame (the dibits of 555D are 01 01 01 01 01 01 11 01)
	static const uint8_t eot8[8] = { 1, 1, 1, 1, 1, 1, 3, 1 };

	for (int run = 0; run < 2; run++) {	// normal and inverted polarity
		int inv = run & 1;
		m17_start(); m17_eots = 0; vout = 0; tk += 840000u * 100;
		m17tx_start("EA7JRS", "@ALL", 0);
		int ns = 0;
		// ~0.8 s of voice; no m17tx_stop, so no stop-bit frame is sent (MMDVMHost's case)
		for (int f = 0; f < 40; f++) {
			for (int i = 0; i < 160; i++) pcm[i] = (int16_t)(6000 * sin(2 * M_PI * (300 + (f * 23) % 500) * (f * 160 + i) / 8000.0));
			m17tx_pcm(pcm, 160);
			m17tx_poll(); m17tx_poll();
			uint8_t c[36]; while (m17tx_chunk(c)) for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) sym[ns++] = (c[i] >> (6 - 2 * j)) & 3;
		}
		for (int k = 0; k < 4; k++) { m17tx_poll(); uint8_t c[36]; while (m17tx_chunk(c)) for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) sym[ns++] = (c[i] >> (6 - 2 * j)) & 3; }
		if (ns >= 192) ns -= 192;	// drop m17tx's final frame (it carries the stop bit); MMDVMHost leaves none
		int voice_syms = ns;		// the symbol where the voice ends and the EOT burst begins
		// the EOT burst: one frame (192 symbols) of the 555D pattern, aligned to the frame grid (m17tx emits whole frames)
		for (int r = 0; r < 24; r++) for (int i = 0; i < 8; i++) sym[ns++] = eot8[i];

		int na = (int)((double)ns * 8000 / 4800), nn = 16000; unsigned rnd = 7 + run;
		for (int n = 0; n < na + nn; n++) {		// RRC (0.5) shaping, as an M17 transmitter does; then no carrier
			double v;
			if (n < na) {
				double t = n * 4800.0 / 8000, acc = 0; int k0 = (int)t;
				for (int k = k0 - 6; k <= k0 + 6; k++) {
					if (k < 0 || k >= ns) continue;
					double x = t - k, a = 0.5, h;
					if (fabs(x) < 1e-6) h = 1 - a + 4 * a / M_PI;
					else if (fabs(fabs(x) - 0.5) < 1e-6) h = a / sqrt(2) * ((1 + 2 / M_PI) * sin(M_PI / 2) + (1 - 2 / M_PI) * cos(M_PI / 2));
					else h = (sin(M_PI * x * (1 - a)) + 4 * a * x * cos(M_PI * x * (1 + a))) / (M_PI * x * (1 - 16 * a * a * x * x));
					acc += lvl(sym[k]) * h;
				}
				v = acc;
			} else {
				rnd = rnd * 1103515245u + 12345u;
				v = ((int)(rnd >> 16) % 7001 - 3500) / 1000.0;	// as loud as the signal
			}
			if (inv) v = -v;
			rnd = rnd * 1103515245u + 12345u;
			au[n] = (int16_t)(v * 1800 + ((int)(rnd >> 16) % 600) - 300);
		}

		int na_voice = (int)((double)voice_syms * 8000 / 4800);
		unsigned v_at_eot = 0, v_during = 0; int heard = 0, active_after = 0;
		for (int n = 0; n < na + nn; n += 80) {
			m17_samples(au + n, na + nn - n < 80 ? na + nn - n : 80); tk += 840000; m17_poll();
			if (m17.active) heard = 1;
			if (n < na_voice) v_during = m17.voice;
			if (n < na_voice + 1200) v_at_eot = m17.voice;	// up to the EOT burst and a little past it
			if (n >= na + 1600 && m17.active) active_after++;	// still a call 200 ms after the carrier stopped
		}
		unsigned after_eot = m17.voice - v_at_eot;	// voice played from the noise after the EOT burst
		char m[220];
		snprintf(m, sizeof m, "%s: %u voice frames in the call, EOT ended it %s (%u burst%s), %u voice from the noise after it (<=2), call shown %s after",
			inv ? "inverted" : "normal", v_during, m17_eots ? "yes" : "NO", m17_eots, m17_eots == 1 ? "" : "s", after_eot,
			active_after ? "still" : "no more");
		int ok = heard && v_during >= 80 && m17_eots >= 1 && after_eot <= 2u && !active_after;
		printf("%s %s\n", ok ? "ok  " : "FAIL", m);
		if (!ok) fails++;
	}
	printf(fails ? "%d FAILED\n" : "all passed\n", fails);
	return fails;
}
