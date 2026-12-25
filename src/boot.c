// SPDX-License-Identifier: GPL-3.0-or-later
// Modifications Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the start-up picture and jingle (the WaveX ones, as the UV-32 has them: the antenna, three waves going
// out with four rising notes, the name), and the little message chime. Sound through the modem's prompt FIFO (the
// path digital voice takes), sine notes made here at 8 kHz.
#include "boot.h"
#include "gfx.h"
#include "voice.h"
#include "board.h"
// EA7JRS: the three fonts the start-up screen uses are ui.c's (fonts.h's are static: including it here put a second
// copy of the big, medium and tiny fonts in flash, about 39 KB)
#include "gfx.h"
extern const font_t *const ui_font_big, *const ui_font_med, *const ui_font_tiny, *const ui_font_small;
#define f_small (*ui_font_small)
#define f_big (*ui_font_big)
#define f_med (*ui_font_med)
#define f_tiny (*ui_font_tiny)
#include "version.h"

static const int8_t sn[64] = { 0,12,25,37,49,60,71,81,90,98,106,112,117,122,125,127,127,127,125,122,117,112,106,98,90,
	81,71,60,49,37,25,12,0,-12,-25,-37,-49,-60,-71,-81,-90,-98,-106,-112,-117,-122,-125,-127,-127,-127,-125,-122,-117,
	-112,-106,-98,-90,-81,-71,-60,-49,-37,-25,-12 };

static void note(uint32_t hz, uint32_t ms, int vol)	// one note (0 Hz: a rest), soft at both ends
{
	static int16_t buf[160];
	uint32_t n = ms * 8, i = 0, ph = 0, step = hz * 2097u;	// phase in 2^24 turns: 2^24 / 8000 = 2097
	while (i < n) {
		for (int k = 0; k < 160; k++, i++) {
			int env = i < 160 ? (int)i : (n - i < 320 ? (int)((n - i) / 2) : 160);
			if (i >= n) env = 0;
			buf[k] = hz ? (int16_t)(sn[(ph >> 18) & 63] * env * vol / 160) : 0;
			ph += step;
		}
		uint32_t t0 = board_ticks();
		while (!voice_room() && board_ticks() - t0 < 100u * TICK_MS) {}
		voice_tone(buf);
	}
}
static const int16_t z[160];	// silence (EA7JRS: one for finish and beep_quick, it was two)
static void finish(void)		// let the queue play out, then the speaker off
{
	for (int i = 0; i < 6; i++) { uint32_t t0 = board_ticks(); while (!voice_room() && board_ticks() - t0 < 100u * TICK_MS) {} voice_tone(z); }
	delay_ms(260);
	voice_stop();
}

#define CX (SAFE_W / 2)
#define CY 120
#define EY 98		// (EA7JRS: the start-up emblem's centre: the dot)
// a ring: the top half of a disc in a colour with the inside cleared (the waves over the antenna)
static void half_disc(int cx, int cy, int r, color_t c)
{
	for (int dy = 0; dy <= r; dy++) {
		int dx = 0; while ((dx + 1) * (dx + 1) + dy * dy <= r * r) dx++;
		gfx_fill(cx - dx, cy - dy, 2 * dx + 1, 1, c);
	}
}
static void dot(void) { half_disc(CX, CY, 8, C_YELLOW); for (int dy = 1; dy <= 8; dy++) { int dx = 0; while ((dx + 1) * (dx + 1) + dy * dy <= 64) dx++; gfx_fill(CX - dx, CY + dy, 2 * dx + 1, 1, C_YELLOW); } }
static void wave(int r, color_t c) { half_disc(CX, CY, r, c); half_disc(CX, CY, r - 6, C_BG); dot(); }

// EA7JRS: the start-up screen: WaveX's antenna and waves, drawn (emblem, below), the "WAVE-X+" word (a picture,
// src/logo_wavexplus.h, 7 KB) over the subtitle and the radio's model; the jingle goes without WaveX's waves (they would land on it)
#include "logo_wavexplus.h"
#include "logo_ea7jrs.h"	// EA7JRS: the brand logo for the start-up screen
static void logo_draw(int y0, int w, int h, const uint16_t *pal, const uint8_t *x0, const uint8_t *n, const uint8_t *px)
{
	color_t line[240];
	for (int y = 0; y < h; y++) {
		if (!n[y]) continue;
		for (int i = 0; i < n[y]; i++) line[i] = pal[*px++];
		gfx_row(CX - w / 2 + x0[y], y0 + y, line, n[y]);
	}
}
// EA7JRS: the emblem over the word: WaveX's own, the antenna and its three waves, as its logo has them (a white
// tapered mast on its foot, a red dot, the arcs in green, blue and light blue); drawn, not a picture (13 KB less flash)
static void arc(int cx, int ey, int r, int t, color_t c)
{
	for (int dy = 0; dy <= r; dy++) {
		int o = 0, in = 0, a = dy * 11 / 4;		// the arc ends 20 degrees over the horizon
		while ((o + 1) * (o + 1) + dy * dy <= r * r) o++;
		if (dy < r - t) while ((in + 1) * (in + 1) + dy * dy <= (r - t) * (r - t)) in++; else in = -1;
		if (a < o) o = a;
		if (o <= in) continue;
		if (in < 0) { gfx_fill(cx - o, ey - dy, 2 * o + 1, 1, c); continue; }
		gfx_fill(cx - o, ey - dy, o - in, 1, c); gfx_fill(cx + in + 1, ey - dy, o - in, 1, c);
	}
}
// (cx, ey): the dot's centre; pc: its size in per cent (100: the start-up screen's, 78 pixels to the outer wave)
void boot_emblem(int cx, int ey, int pc)
{
#define Z(v) ((v) * pc / 100)
	const color_t wh = RGB(0xF2, 0xF4, 0xF7);
	arc(cx, ey, Z(78), Z(8), RGB(0x66, 0xD0, 0xFF)); arc(cx, ey, Z(56), Z(8), RGB(0x0A, 0x84, 0xFF)); arc(cx, ey, Z(34), Z(8), RGB(0x34, 0xC7, 0x59));
	int h = Z(56), r = Z(9);
	for (int y = 0; y < h; y++) { int w = Z(5) + y * Z(9) / (h - 1); gfx_fill(cx - w, ey + r - 1 + y, 2 * w + 1, 1, wh); }	// the mast
	gfx_fill(cx - Z(19), ey + r - 1 + h, 2 * Z(19) + 1, Z(7), wh);	// its foot
	for (int dy = -r; dy <= r; dy++) { int dx = 0; while ((dx + 1) * (dx + 1) + dy * dy <= r * r) dx++; gfx_fill(cx - dx, ey + dy, 2 * dx + 1, 1, RGB(0xFF, 0x4B, 0x1F)); }	// the dot
#undef Z
}
void boot_word(int y) { logo_draw(y, WORD_W, WORD_H, word_pal, word_x0, word_n, word_px); }	// the "WAVE-X+" word, centred
void boot_mylogo(int y) { logo_draw(y, MY_W, MY_H, my_pal, my_x0, my_n, my_px); }	// EA7JRS: the brand logo, centred
void boot_mylogo_sm(int y) { logo_draw(y, MY_SM_W, MY_SM_H, my_sm_pal, my_sm_x0, my_sm_n, my_sm_px); }	// EA7JRS: the small brand logo (About)
void boot_logo(void)
{
	gfx_clear(C_BG);
	boot_mylogo(20);		// EA7JRS: the brand logo (was WaveX's antenna emblem)
	boot_word(186);
	{	// RADIO . APRS+ . DATA NETWORK, the brand sheet's subtitle, with its dots
		static const char *const w[3] = { "RADIO", "APRS+", "DATA NETWORK" };
		int gap = 12, tw = 2 * gap, x;
		for (int i = 0; i < 3; i++) tw += gfx_text_w(&f_tiny, w[i]);
		x = CX - tw / 2;
		for (int i = 0; i < 3; i++) {
			gfx_text(&f_tiny, x, 236, w[i], RGB(0xA8, 0xB4, 0xC4), C_BG); x += gfx_text_w(&f_tiny, w[i]);
			if (i < 2) { gfx_fill(x + gap / 2 - 1, 243, 3, 3, RGB(0xA8, 0xB4, 0xC4)); x += gap; }
		}
	}
	gfx_text_c(&f_small, CX, 262, "by EA7JRS", RGB(0x00, 0xE6, 0x76), C_BG);	// EA7JRS (was "DM-32")
	gfx_text_c(&f_tiny, CX, 286, WAVEXPLUS_VERSION, C_SEP, C_BG);
	gfx_fill(CX - 41, 303, 24, 4, RGB(0xFF, 0x1E, 0x6E));	// the brand's magenta, green and blue, apart
	gfx_fill(CX - 12, 303, 24, 4, RGB(0x00, 0xE6, 0x76));
	gfx_fill(CX + 17, 303, 24, 4, RGB(0x1E, 0x9B, 0xFF));
	backlight(1);
}

void boot_jingle(int sound, int waves)
{
	static const uint16_t nt[7][2] = { { 523, 160 }, { 0, 40 }, { 659, 170 }, { 0, 40 }, { 784, 190 }, { 0, 40 }, { 1047, 480 } };
	voice_init();
	for (int i = 0; i < 7; i++) {
		if (sound) note(nt[i][0], nt[i][1], 100);
		else delay_ms(nt[i][1]);
		if (!waves) continue;
		if (i == 1) wave(34, C_GREEN);			// the waves go out with the notes
		if (i == 3) wave(52, C_BLUE);
		if (i == 5) { wave(70, C_CYAN); wave(52, C_BLUE); wave(34, C_GREEN); }
	}
	if (sound) finish();
	delay_ms(300);
}

// single tones for Morse practice (0 Hz: a rest), then beep_done() lets them play out
void beep_tone(uint32_t hz, uint32_t ms) { voice_init(); note(hz, ms, 70); }
void beep_done(void) { finish(); }
void beep_quick(uint32_t hz, uint32_t ms) { voice_init(); note(hz, ms, 70); voice_out(z); voice_out(z); }

void chime(void)			// a new message: two quick rising notes, twice
{
	static const uint16_t nt[6][2] = { { 1319, 90 }, { 0, 30 }, { 1760, 140 }, { 0, 120 }, { 1319, 90 }, { 1760, 140 } };
	voice_init();
	for (int i = 0; i < 6; i++) note(nt[i][0], nt[i][1], 80);
	finish();
}
#ifdef WASM
void boot_demo(int s)	// the web build: the start-up screen step by step (0 the logo, 1-3 the waves going out)
{
	if (s == 0) boot_logo();			// (EA7JRS: the APRS+ logo, no waves over it)
}
#endif
