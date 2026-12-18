// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: Marine VHF channels (CH 01..28, CH 60..88) on VFO A with Dual Watch target on VFO B
// (CH 16, DSC Ch 70, EPIRB 406 MHz, AIS/SART). Included by ui.c.

#define NMAR_CH 57		// ITU Marine VHF: 01..28 (28) + 60..88 (29)
static int mar_sel = 15;	// default to CH 16 (index 15)
static uint8_t mar_b_mode;	// VFO B watch: 0 CH 16, 1 DSC 70, 2 EPIRB 406, 3 AIS/SART
static uint8_t mar_lock[2];	// 1 = rotary Up/Down steps by ITU Marine CH number on side A (0) / B (1)

static const struct { const char *name; uint32_t hz; } mar_b_opts[4] = {
	{ "CH 16",     156800000u },
	{ "DSC 70",    156525000u },
	{ "EPIRB 406", 406031000u },
	{ "AIS/SART",  161975000u },
};

static int mar_ch_of_idx(int i) { return i < 28 ? i + 1 : 60 + (i - 28); }
static int mar_idx_of_hz(uint32_t hz)
{
	for (int i = 0; i < NMAR_CH; i++) if (dsc_ch_hz(mar_ch_of_idx(i)) == hz) return i;
	return -1;
}
static const char *mar_role(int ch)
{
	switch (ch) {
	case 6:  return "Safety";
	case 9:  return "Call";
	case 13: return "Bridge";
	case 16: return "Distress";
	case 67: return "Safety";
	case 70: return "DSC";
	case 72: return "Ship-Ship";
	case 77: return "Ship-Ship";
	case 87: return "AIS-1";
	case 88: return "AIS-2";
	}
	return 0;
}
// Friendly Marine label for VFO A / VFO B on the home screen (CH 01..CH 88, CH 70 DSC, EPIRB 406, AIS/SART)
static int marine_hz_label(uint32_t hz, char *out)
{
	if (hz >= 406020000u && hz <= 406045000u) { put_s(out, "EPIRB 406"); return 1; }
	if (hz == 161975000u) { put_s(out, "AIS-1 SART"); return 1; }
	if (hz == 162025000u) { put_s(out, "AIS-2 SART"); return 1; }
	int idx = mar_idx_of_hz(hz);
	if (idx < 0) return 0;
	int ch = mar_ch_of_idx(idx);
	char *p = put_s(out, "CH ");
	p = put_u(p, (uint32_t)ch, 2, '0');
	if (ch == 70) put_s(p, " DSC");
	else if (ch == 16) put_s(p, " DISTR");
	return 1;
}
static void marvfo_row(int i, char *a, char *b)
{
	int ch = mar_ch_of_idx(i);
	uint32_t hz = dsc_ch_hz(ch);
	char *p = put_s(a, "CH "); p = put_u(p, (uint32_t)ch, 2, '0');
	const char *r = mar_role(ch);
	if (r) { p = put_s(p, " "); put_s(p, r); }
	put_freq(b, hz, 3);
}
static void marvfo_draw(void)
{
	char hint[48], *p = put_s(hint, "B:");
	p = put_s(p, mar_b_opts[mar_b_mode].name);
	put_s(p, radio_marine_low(-1) ? "  #:1W  OK:tune" : "  #:5W  OK:tune");	// (EA7JRS: # Low 1 W / 5 W; channels 15 and 17 always 1 W)
	list_draw("Marine CH", hint);
}
static void marvfo_open(void)
{
	int cur = mar_idx_of_hz(rv.hz);
	if (cur >= 0) mar_sel = cur;
	list_set(NMAR_CH, mar_sel, marvfo_row);
	lst_small = 1;
	marvfo_draw();
}
static void marvfo_apply(void)
{
	int ch = mar_ch_of_idx(mar_sel);
	uint32_t hz_a = dsc_ch_hz(ch);
	uint32_t hz_b = mar_b_opts[mar_b_mode].hz;
	settings[SET_MODE].v = 0; *slot(SET_MODE) = 0;
	radio_marine_vfo(hz_a, hz_b, hz_a != hz_b);
	mar_lock[0] = 1;
	mar_lock[1] = (uint8_t)(mar_b_mode == 0 || mar_b_mode == 1);
	screen = S_HOME;
	home_draw();
	char t[48], *p = put_s(t, "A:CH "); p = put_u(p, (uint32_t)ch, 2, '0');
	p = put_s(p, "  B:"); put_s(p, mar_b_opts[mar_b_mode].name);
	toast(t);
}
static int marine_step(int dir)
{
	if (rv.dual == 2) return 0;	// do not step or unlock while dual watch is peeking the other side
	int side = side_b_now() ? 1 : 0;
	if (!mar_lock[side]) return 0;
	if (!radio_is_vfo()) { mar_lock[side] = 0; return 0; }
	int cur = mar_idx_of_hz(rv.hz);
	if (cur < 0) { mar_lock[side] = 0; return 0; }
	int next = (cur + (dir > 0 ? 1 : NMAR_CH - 1)) % NMAR_CH;
	mar_sel = next;
	radio_vfo(dsc_ch_hz(mar_ch_of_idx(next)));
	home_live();
	return 1;
}
static void marvfo_key(int k)
{
	if (list_key(k)) { mar_sel = lst_i; marvfo_draw(); return; }
	mar_sel = lst_i;
	if (k == K_HASH) { radio_marine_low(!radio_marine_low(-1)); marvfo_draw(); return; }	// EA7JRS: Low 1 W / 5 W
	if (k == K_P1 || k == K_P2 || k == K_STAR) {
		mar_b_mode = (uint8_t)((mar_b_mode + ((k == K_P1 || k == K_STAR) ? 3 : 1)) % 4);
		marvfo_draw();
		return;
	}
	if (k >= K_1 && k <= K_4) { mar_b_mode = (uint8_t)(k - K_1); marvfo_draw(); return; }
	if (k == K_OK) marvfo_apply();
}
