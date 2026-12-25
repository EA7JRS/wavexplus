// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// The IMBE decoder (src/imbe, P25 and YSF VW receive) gives the same speech as before the encoder half was left out
// of the firmware (the Makefile's sections for build/imbe.o, imbe_init without the encoder's state): 400 frames, a
// tone-like run, random ones and repeats, decoded and summed. The sum is the one main gave at 2.1.17.
#include <stdio.h>
#include <stdint.h>
#include "imbe/imbe_state.h"
void imbe_init(void); void imbe_decode(int16_t *frame_vector, int16_t *snd);

static uint32_t lcg = 12345;
static uint32_t rnd(void) { lcg = lcg * 1664525u + 1013904223u; return lcg >> 8; }
int main(void)
{
	static const int bits[8] = { 12, 12, 12, 12, 11, 11, 11, 7 };
	int16_t fv[8] = { 0 }, pcm[160];
	uint32_t sum = 0, energy = 0;
	imbe_init();
	for (int f = 0; f < 400; f++) {
		if (f < 100) { fv[0] = (int16_t)(0x400 + 8 * f); for (int i = 1; i < 8; i++) fv[i] = (int16_t)((f * 37 + i * 101) & ((1 << bits[i]) - 1)); }
		else if (f % 5) for (int i = 0; i < 8; i++) fv[i] = (int16_t)(rnd() & ((1u << bits[i]) - 1));	// (every fifth: the last one again)
		imbe_decode(fv, pcm);
		for (int i = 0; i < 160; i++) { sum = sum * 31 + (uint16_t)pcm[i]; energy += (uint32_t)(pcm[i] < 0 ? -pcm[i] : pcm[i]) >> 4; }
	}
	imbe_init();				// and again from the start: the same first frames
	uint32_t again = 0;
	for (int i = 0; i < 8; i++) fv[i] = (int16_t)((i * 101) & ((1 << bits[i]) - 1));
	fv[0] = 0x400; imbe_decode(fv, pcm);
	for (int i = 0; i < 160; i++) again = again * 31 + (uint16_t)pcm[i];
	printf("imbe decoder: sum %08x again %08x energy %u\n", sum, again, energy);
#ifdef IMBE_SUM
	int ok = sum == IMBE_SUM && again == IMBE_AGAIN && energy > 0;
	printf("%s\n", ok ? "1 checks, 0 failed" : "FAIL imbe decoder: not the speech of 2.1.17");
	return !ok;
#else
	return 0;
#endif
}
