// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: P25 Phase 2 receive, from the FM discriminator at 8 kHz to symbols. H-DQPSK at 6000 symbols a second: each
// symbol is a phase step of +3, +1, -1 or -3 quarters of pi (dibits 01, 00, 10, 11), and the discriminator gives
// frequency, so the sum of its output over one symbol, from one symbol's centre to the next, is that step.
// The samples are brought to 48 kHz (8 a symbol) with a fixed interpolator; the sum over 8 of them is read at one of
// the 8 instants of a symbol, the one whose values fall nearest the four levels. The level's size and the carrier's
// offset are followed from the signal.
#pragma once
#include <stdint.h>

#define P25P2_DEM_UP   6	// 8 kHz x 6 = 48 kHz
#define P25P2_DEM_TAPS 8	// input samples each output takes
#define P25P2_DEM_SPS  8	// 48 kHz samples a symbol
#define P25P2_DEM_EQ_TAPS 9	// half a symbol apart: two symbols each side
#define P25P2_DEM_EQ_SPAN 64	// sums kept (a power of two, more than 4 x 8 + 1)

typedef void (*p25p2_sym_fn)(uint8_t dibit, void *ctx);
typedef struct {
	p25p2_sym_fn out; void *ctx;
	int8_t invert;				// the discriminator upside down
	const int16_t *eq; uint8_t eq_n;	// the board's inverse of its receive copy (Q14 taps at 8 kHz), 0: none
	int16_t eqh[16]; uint8_t eq_at;
	int16_t hist[P25P2_DEM_TAPS]; uint8_t hist_at;
	int32_t ring[P25P2_DEM_SPS]; uint8_t ring_at;	// the last 8 samples at 48 kHz and their sum
	int32_t sum;
	uint8_t m;				// the instant within a symbol of the sample in hand (0..7)
	uint8_t phase;				// the instant the symbols are read at
	uint8_t since;				// 48 kHz samples since the last symbol went out
	uint16_t nsym;				// symbols since the phases were last compared
	uint32_t err[P25P2_DEM_SPS];		// each instant's distance from the levels, added up
	int32_t unit;				// one level step (the size of a +1), x 16
	int32_t dc;				// the carrier's offset as a step, x 16
	uint32_t absacc; uint16_t absn;		// to find the unit: the mean size of the steps
	uint8_t started, tracking, settled, far;	// the unit is known; an instant held three looks running; looks since; looks a far instant was better
	uint16_t quality;			// 0 (noise) .. 100: how near the levels the symbols fall
	// The equalizer: the copy's band ends below what 6000 symbols a second need, and its loss smears each symbol
	// over its neighbours. Nine taps half a symbol apart on the sums, set by the symbols decided (least mean squares)
	// while the framer holds a lock (train); the centre one starts at 1, the others at 0
	int32_t sums[P25P2_DEM_EQ_SPAN]; uint8_t sums_at;
	int16_t w[P25P2_DEM_EQ_TAPS];		// Q12
	uint8_t train;
} p25p2_dem_t;

void p25p2_dem_init(p25p2_dem_t *d, int invert, p25p2_sym_fn out, void *ctx);
void p25p2_dem_train(p25p2_dem_t *d, int on);	// the framer has a lock (1) or lost it (0: the taps start over)
void p25p2_dem_samples(p25p2_dem_t *d, const int16_t *x, int n);
