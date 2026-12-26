// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: how the program flash is read (phase 4a-2 of the flash and RAM study).
// The program runs where it lies in the flash (0x0300C000 on). The Baofeng loader hands the radio over with the flash
// read one bit at a time at clock divider 4, and WaveX never changed that: whatever is not in the CPU's cache comes in
// at about 1 us a word. Read four bits at a time at divider 2 the same word takes a sixth of that. The registers and the
// measurement are RadioFoundry's (M17Forge docs/spec/hardware-dm32.md 1.1 and 1.3, gotchas.md 2.7; MIT); the code here
// is WAVE-X+'s own.
// The loader and the boot ROM can only read the flash the slow way: before any restart the slow mode goes back
// (xip_safe), or the radio stays dark until the power is taken off.
#pragma once
#include <stdint.h>

enum { XIP_FAST = 0, XIP_HELD, XIP_FAILED, XIP_QUICK, XIP_CRASH, XIP_ASKED };	// xip_t.why
typedef struct {
	uint8_t fast;		// four bits at divider 2 is on
	uint8_t why;		// XIP_FAST, or why it is not: SK2 held at power-on, the fast reads came back different, the last
				// start did not last 10 s, the last start ended in a crash, turned off by hand (Codec test)
	uint8_t cache_was_on;	// the loader left the CPU's cache on (it stays as the loader left it, on or off)
	uint8_t tried;		// times the fast mode was checked
	uint32_t quad0, div0, cache0, region0;	// the registers as the loader left them
} xip_t;

void xip_boot(int held);	// once, at power-on (held: SK2 is down: stay slow)
int xip_set(int fast);		// the fast or the slow mode; 1 if it is on now (the fast one only after its reads were checked)
void xip_safe(void);		// before any restart or power-off: slow mode, interrupts off for good
const xip_t *xip_state(void);
