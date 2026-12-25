// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: P25 Phase 2 (TDMA) receive on the radio: one slot of a two-slot voice channel the trunking follower was
// sent to. From the receive copy at 8 kHz (src/p25p2/p25p2_dem.c) through the framer and RadioFoundry's engine
// (src/p25p2/) to the half-rate vocoder, which is DMR's (codec.c: the owner's Baofeng codec). Receive only, no keys.
#pragma once
#include <stdint.h>

typedef struct {
	uint8_t open, slot;
	uint8_t active;			// voice came in the last 400 ms
	uint8_t ended;			// the call is over (the talker let go, the channel idle or released): back to the control channel
	uint8_t enc;			// the call is encrypted: nothing to hear
	uint8_t why;			// why there is no voice (p25p2_why_t), 0 while it plays
	uint8_t locked;			// the framer holds the channel's bursts
	uint32_t frames, bad;		// voice frames taken; of them the first code word beyond correction
	uint32_t calls;
} p25p2r_state_t;
extern p25p2r_state_t p25p2r;

// sys: the system's identity from the control channel (the scrambler's seed); 0 when not all known yet, then the
// channel's own network status broadcast gives it
void p25p2r_open(int slot, int sys, uint32_t wacn, uint16_t sysid, uint16_t nac);
void p25p2r_close(void);
void p25p2r_samples(const int16_t *x, int n);
void p25p2r_poll(uint32_t ms);	// queued voice to the speaker; the call's talk group and caller into p25 (the screen's)
