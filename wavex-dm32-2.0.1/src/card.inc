// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX+ DM-32: Contact QR (MECARD:) & ICE (In Case of Emergency) card UI.
// Included by src/ui.c. Uses semantic palette tokens via gfx_out(), integer-scaled QR with
// guaranteed >= 2-module quiet zone streamed via disp_window() + disp_push(), and read-only
// ICE mode when opened from a locked keypad (ICE on lock).
#include "qr.h"
#include "card.h"

static uint8_t card_tab;	// 0: Contact QR, 1: ICE card
static uint8_t card_qr_mode;	// 1: QR view, 0: readable details view
static uint8_t card_readonly;	// 1: opened while keypad was locked (ICE read-only)
static uint8_t card_edit_idx;	// active field in Settings > My card & ICE (0..8)

// Fast scanline-streamed QR rendering with integer module scale and >= 2-module white quiet zone
static void card_draw_qr(const qr_t *q, int x0, int y0, int box_w, int box_h)
{
	if (!q || !q->size) return;
	int qz = 2;				// minimum 2-module quiet zone on each side
	int total_mod = q->size + 2 * qz;
	int side = box_w < box_h ? box_w : box_h;
	int scale = side / total_mod;
	if (scale < 1) scale = 1;
	int px_w = total_mod * scale;
	int ox = x0 + (box_w - px_w) / 2;
	int oy = y0 + (box_h - px_w) / 2;

	color_t dark = gfx_out(RGB(0, 0, 0));
	color_t light = gfx_out(C_WHITE);
	color_t row[240];
	if (px_w > 240) px_w = 240;

	disp_window(ox, oy, px_w, px_w);
	for (int my = -qz; my < q->size + qz; my++) {
		int p = 0;
		for (int mx = -qz; mx < q->size + qz && p < px_w; mx++) {
			color_t c = qr_get(q, mx, my) ? dark : light;
			for (int s = 0; s < scale && p < px_w; s++) row[p++] = c;
		}
		for (int s = 0; s < scale; s++) disp_push(row, px_w);
	}
}

static void card_draw(void)
{
	card_t c;
	card_load(&c);
	gfx_fill(0, 0, DISP_W, DISP_H, C_BG);

	// Header bar (red accent for ICE, blue for Contact QR)
	color_t hdr = card_tab ? C_RED : C_BLUE;
	gfx_fill(0, 0, DISP_W, 24, hdr);
	gfx_text(&f_small, 8, 5, C_WHITE, card_tab ? (card_readonly ? tr("ICE CARD (LOCKED)") : tr("ICE EMERGENCY CARD")) : tr("CONTACT QR (MECARD)"));

	if (card_qr_mode) {
		char payload[136];
		int trunc = 0;
		if (card_tab) card_fmt_ice(&c, saved.call, payload, sizeof payload, &trunc);
		else          card_fmt_mecard(&c, saved.call, payload, sizeof payload, &trunc);
		qr_t q;
		if (qr_encode_str(&q, payload)) {
			card_draw_qr(&q, 4, 28, DISP_W - 8, DISP_H - 52);
		} else {
			gfx_text(&f_small, 12, 80, C_RED, "QR encode error");
		}
		gfx_text(&f_tiny, 6, DISP_H - 16, trunc ? C_ORANGE : C_DIM,
			trunc ? "Trimmed to 134B | OK:Text  P1/2:Tab" : tr("OK:Details  P1/P2:Tab  Back:Exit"));
		return;
	}

	// Readable high-contrast card view (default for ICE)
	int y = 30;
	if (card_tab) {
		gfx_fill(6, y, DISP_W - 12, 34, C_CARD);
		gfx_text(&f_tiny, 12, y + 3, C_RED, tr("EMERGENCY CONTACT"));
		gfx_text(&f_small, 12, y + 15, C_TEXT, c.ice_name[0] ? c.ice_name : tr("(Not set)"));
		y += 38;
		gfx_fill(6, y, DISP_W - 12, 34, C_CARD);
		gfx_text(&f_tiny, 12, y + 3, C_DIM, tr("PHONE"));
		gfx_text(&f_small, 12, y + 15, C_TEXT, c.ice_phone[0] ? c.ice_phone : tr("(Not set)"));
		y += 38;
		gfx_fill(6, y, DISP_W - 12, 34, C_CARD);
		gfx_text(&f_tiny, 12, y + 3, C_RED, tr("BLOOD / MEDICAL"));
		gfx_text(&f_tiny, 12, y + 16, C_TEXT, c.blood[0] ? c.blood : "-");
		if (c.med_note[0]) gfx_text(&f_tiny, 54, y + 16, C_TEXT, c.med_note);
		y += 38;
		gfx_text(&f_tiny, 10, y + 2, C_DIM, tr("OWNER:"));
		gfx_text(&f_tiny, 58, y + 2, C_TEXT, saved.call[0] ? saved.call : (c.name[0] ? c.name : "-"));
	} else {
		gfx_fill(6, y, DISP_W - 12, 34, C_CARD);
		gfx_text(&f_tiny, 12, y + 3, C_BLUE, tr("NAME / CALL"));
		gfx_text(&f_small, 12, y + 15, C_TEXT, c.name[0] ? c.name : (saved.call[0] ? saved.call : tr("(Not set)")));
		y += 38;
		gfx_fill(6, y, DISP_W - 12, 34, C_CARD);
		gfx_text(&f_tiny, 12, y + 3, C_DIM, tr("PHONE"));
		gfx_text(&f_small, 12, y + 15, C_TEXT, c.phone[0] ? c.phone : "-");
		y += 38;
		gfx_fill(6, y, DISP_W - 12, 34, C_CARD);
		gfx_text(&f_tiny, 12, y + 3, C_DIM, tr("EMAIL / QTH"));
		gfx_text(&f_tiny, 12, y + 16, C_TEXT, c.email[0] ? c.email : (c.qth[0] ? c.qth : "-"));
	}
	gfx_text(&f_tiny, 6, DISP_H - 16, C_DIM,
		card_readonly ? tr("OK:QR  Back:Lock") : tr("OK:QR  P1/P2:Tab  Back:Exit"));
}

static void card_open(int ice, int readonly)
{
	card_tab = (uint8_t)(ice ? 1 : 0);
	card_qr_mode = (uint8_t)(ice ? 0 : 1);	// ICE defaults to readable card; Contact defaults to QR
	card_readonly = (uint8_t)(readonly ? 1 : 0);
	card_draw();
}

static void card_key(int k)
{
	if (k == K_OK) { card_qr_mode = !card_qr_mode; card_draw(); return; }
	if (!card_readonly && (k == K_P1 || k == K_P2)) {
		card_tab = !card_tab;
		card_qr_mode = !card_tab;
		card_draw();
		return;
	}
	if (k == K_BACK) {
		card_readonly = 0;
		app_leave();
	}
}
