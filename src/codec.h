// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the AMBE+2 voice codec of the radio's own Baofeng firmware. The installer carves it from the owner's
// firmware file on their PC and writes it to the codec slot (0x030E8000); WaveX runs it from RAM. No codec bytes are
// part of WaveX itself.
#pragma once
#include <stdint.h>
#define CODEC_FRAME 160			// samples per 20 ms frame, 8 kHz
int codec_start(void);			// 1 if the slot holds a codec and it ran its self-test
int codec_ready(void);
int codec_selftest(void);		// runs the codec once each way (Radio check)
const char *codec_status(void);		// for Radio check
void codec_decode(const uint8_t bits[49], int16_t pcm[CODEC_FRAME]);	// 49 parameter bits, one per byte
void codec_encode(const int16_t pcm[CODEC_FRAME], uint8_t bits[49]);

// EA7JRS (phase 4 of the flash and RAM study): the codec run where it lies in the flash, measured against the RAM copy
typedef struct {
	uint8_t done, inplace, same;	// measured; the slot can run where it lies; both gave the same sound and bits
	uint16_t ram[4], flash[4];	// decode mean and worst frame, encode mean and worst, in tenths of a millisecond
	uint16_t code_diff, table_diff;	// after use: words of the RAM copy and bytes of the tables that differ from the slot
} codec_meas_t;
void codec_measure(codec_meas_t *m);
int codec_inplace(void);		// the slot was written to run where it lies
int codec_on_flash(void);		// the voice is on the flash copy
void codec_use_flash(int on);		// until the radio is switched off
