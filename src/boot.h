// SPDX-License-Identifier: GPL-3.0-or-later
// Modifications Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the start-up picture and jingle, and the message chime
#pragma once
#include <stdint.h>
void boot_emblem(int cx, int ey, int pc);	// EA7JRS: WaveX's antenna and waves, drawn (pc: size in per cent)
void boot_word(int y);			// EA7JRS: the "WAVE-X+" word, centred, its top at y
void boot_mylogo(int y);		// EA7JRS: the brand logo (start-up), centred, its top at y
void boot_mylogo_sm(int y);		// EA7JRS: the small brand logo (About), centred, its top at y
void boot_logo(void);			// the WaveX picture (when the PC page put no picture of its own)
void boot_jingle(int sound, int waves);	// four rising notes; the waves go out with them over the WaveX picture
void chime(void);
void beep_tone(uint32_t hz, uint32_t ms);
void beep_done(void);			// a new message
void beep_quick(uint32_t hz, uint32_t ms);	// one short tone, not waited for (while transmitting)
