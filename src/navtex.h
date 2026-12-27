// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// NAVTEX / SITOR-B (CCIR 476) receiver, 100 baud, 1615 / 1785 Hz FSK, 8 kHz audio. For an SSB / HF receiver (the SI4732
// in the RT-880G) on 490 / 518 / 4209.5 kHz. Ported from the APRS LoRa+ Android app's Navtex.kt, itself from fldigi's
// navtex.cxx (GPL-3). Receive only. The MF / HF DSC demodulator of dsc.c shares the band; this is the text (NAVTEX) side.
#ifndef NAVTEX_H
#define NAVTEX_H
#include <stdint.h>

#define NAVTEX_MAX 20			// messages kept (newest wins when full)
#define NAVTEX_TEXT 480			// characters of a message kept

typedef struct {
	char station, subject;		// B1 (transmitter), B2 (subject); '?' if the header was lost
	uint8_t number;			// B3B4
	char text[NAVTEX_TEXT];
	uint8_t lost_header, lost_trailer;
	uint32_t first_s;		// when first seen (seconds, from navtex_tick_s)
} navtex_msg_t;

extern navtex_msg_t navtex_list[NAVTEX_MAX];
extern int nnavtex;			// messages in the list
extern uint32_t navtex_msgs;		// messages emitted since start

void navtex_start(void);
void navtex_samples(const int16_t *x, int n);	// 8 kHz audio
void navtex_tick_s(uint32_t s);			// seconds, to end a message after ten minutes of silence
void navtex_reverse(int on);			// 1 for LSB (tones swapped)

int navtex_valid(int code);			// a CCIR 476 code: exactly four of seven bits are marks
char navtex_char(int code, int figs);		// the character for a code (0 if none), in letters or figures

#ifdef NAVTEX_TEST
int navtex_text_to_codes(const char *t, int *out, int max);		// codes with the shifts, for tests
int navtex_interleave(const int *codes, int nc, int *out, int phasing, int tail);	// SITOR-B time diversity, for tests
#endif
#endif
