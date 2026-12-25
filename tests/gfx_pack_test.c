// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// The fonts and the icons, kept without their blank rows since 2.1.20 (gfx.h: glyph_t, icon_t), are the same pixels
// as before: every glyph and every icon is built back whole, as the firmware reads it (gfx_glyph_row, gfx_icon_px),
// and summed. The sums are those of the whole bitmaps of 2.1.19 (src/fonts.h and src/icons.h as they were).
#include <stdio.h>
#include <stdint.h>
#include "fonts.h"
#include "icons.h"
static uint32_t fnv(uint32_t h, const uint8_t *b, int n) { for (int i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u; return h; }
static uint32_t font_sum(const font_t *f)
{
	uint8_t z[64] = { 0 }, hd[4] = { f->h, f->asc, (uint8_t)f->n, 0 };
	uint32_t h = fnv(2166136261u, hd, 3);
	for (int i = 0; i < f->n; i++) {
		const glyph_t *g = &f->g[i];
		int st = (g->w + 1) / 2;
		hd[0] = g->ch; hd[1] = g->w; hd[2] = (uint8_t)g->x0; hd[3] = g->adv; h = fnv(h, hd, 4);
		for (int r = 0; r < f->h; r++) { const uint8_t *b = gfx_glyph_row(f, g, r); h = fnv(h, b ? b : z, st); }
	}
	return h;
}
static uint32_t icon_sum(const icon_t *t, int n, int size)
{
	uint32_t h = 2166136261u;
	for (int i = 0; i < n; i++)
		for (int r = 0; r < size; r++)
			for (int k = 0; k < size; k += 2) { uint8_t v = (uint8_t)(gfx_icon_px(t[i], k, r) << 4 | gfx_icon_px(t[i], k + 1, r)); h = fnv(h, &v, 1); }
	return h;
}
int main(void)
{
	int n = 0, bad = 0;
#define CHECK(c, what) do { n++; if (!(c)) { bad++; printf("FAIL %s\n", what); } else printf("ok   %s\n", what); } while (0)
	CHECK(font_sum(&f_tiny) == 0x78dbef19u, "f_tiny: the glyphs of 2.1.19");
	CHECK(font_sum(&f_small) == 0x5955900du, "f_small: the glyphs of 2.1.19");
	CHECK(font_sum(&f_pill) == 0xa6b48bbcu, "f_pill: the glyphs of 2.1.19");
	CHECK(font_sum(&f_med) == 0x2935943cu, "f_med: the glyphs of 2.1.19");
	CHECK(font_sum(&f_big) == 0x277e2060u, "f_big: the glyphs of 2.1.19");
	CHECK(font_sum(&f_freq) == 0xbbac5948u, "f_freq: the glyphs of 2.1.19");
	CHECK(icon_sum(icons, IC_COUNT, ICON_SIZE) == 0x98211f26u, "the 26 icons");
	CHECK(icon_sum(icons_small, IC_COUNT, ICON_SMALL) == 0xd0f2b982u, "the small icons");
	CHECK(sizeof(glyph_t) == 8, "a glyph is 8 bytes");
	{ int in = 1; for (int i = 0; i < f_big.n; i++) if (f_big.g[i].y0 + f_big.g[i].rows > f_big.h) in = 0; CHECK(in, "no glyph taller than its font"); }
	{ const glyph_t *g = 0; for (int i = 0; i < f_med.n; i++) if (f_med.g[i].ch == '.') g = &f_med.g[i];
	  CHECK(g && g->rows > 0 && g->rows < 8 && g->y0 > f_med.h / 2 && !gfx_glyph_row(&f_med, g, 0) && gfx_glyph_row(&f_med, g, g->y0), "a full stop: a few rows low down, blank above"); }
	{ const glyph_t *g = &f_med.g[0]; CHECK(g->ch == ' ' && g->rows == 0 && !gfx_glyph_row(&f_med, g, 5), "a space: no rows at all"); }
	printf("%d checks, %d failed\n", n, bad);
	return bad != 0;
}
