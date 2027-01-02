// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+ (DM-32UV): 5-tone sequential selective calling (SELCALL / Sel-5). Pure C, no hardware: the tones are played
// by the HR_C7000 tone generator (c7_tone, like the DTMF dialer) and decoded in software with an integer Goertzel
// bank over the 8 kHz receive audio (like tonefind.c). Standards: CCIR, EEA, ZVEI1, ZVEI2, EIA, CCITT, EURO. Digits '0'-'9' and
// 'A'-'F'; a digit repeated right after itself is sent as the standard's repeat tone (so the two are told apart).
// NOTE: the 0-9 frequencies are the well-agreed interop values; the A-F and repeat assignments vary between radios
// and must be verified on air against a reference set. Checked against real recordings: 9 1 6 7 2 of CCIR, EEA, EIA,
// CCITT and EURO. EURO as Midian's tone charts; CCITT's 0, 3, 4, 5, 8 and repeat are from memory.
#pragma once
#include <stdint.h>

enum { SELCALL_CCIR, SELCALL_EEA, SELCALL_ZVEI1, SELCALL_ZVEI2, SELCALL_EIA, SELCALL_CCITT, SELCALL_EURO, SELCALL_NSTD };
#define SELCALL_MAXLEN 20
#define SELCALL_MINLEN 3		// shorter than this is not reported: noise makes one or two digits now and then

typedef struct {
	const char *name;
	uint16_t freq[16];	// tones for digits 0-9 then A-F (Hz); 0: the standard has none (or it is not known)
	uint16_t tone_ms;	// per-tone duration
	uint8_t repeat;		// index whose tone replaces a digit repeated right after itself
} selcall_std_t;

extern const selcall_std_t selcall_std[SELCALL_NSTD];

// Build the tone plan for a digit string ('0'-'9','A'-'F', case-insensitive). Fills freq_hz[k]/dur_ms[k] for each
// tone; a digit equal to the one before it emits the repeat tone. Returns the tone count, or -1 on a bad character.
int selcall_encode(int std, const char *digits, uint16_t *freq_hz, uint16_t *dur_ms, int max);

// ---- decoder ----
typedef struct {
	uint8_t std;
	int32_t coeff[16];		// Q14 Goertzel coefficients for this standard
	int win;			// window length in samples (8 kHz)
	int32_t buf[400]; int fill;	// the current analysis window
	int last_tone;			// index of the last committed window tone (-1 none)
	int prev_digit;			// last real digit index (for the repeat tone)
	int quiet;			// consecutive quiet windows
	int cand;			// the tone of the last window: it counts when a second window has it too
	int32_t peak;			// the loudest window of this sequence (mean level)
	uint8_t done;			// out was handed over: the next digit starts a new one
	char out[SELCALL_MAXLEN + 1];	// the decoded string (valid after a return of 1)
	int n;
} selcall_rx_t;

void selcall_rx_init(selcall_rx_t *rx, int std);
// Feed 8 kHz mono samples. Returns 1 when a complete sequence has been decoded (silence after >=1 digit); the string
// is in rx->out (rx->n chars). Call again to keep decoding.
int selcall_rx_samples(selcall_rx_t *rx, const int16_t *s, int n);
