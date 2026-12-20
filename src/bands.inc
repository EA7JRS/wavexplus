// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: Amateur radio band selector with multi-mode Band Stacking (17m..23cm: CW, USB, FM, AM).
// Included by ui.c.

typedef struct { uint32_t hz; uint8_t mode, side; } band_slot_t;	// mode: Settings > Mode (0 FM, 9 SSB, 10 AM, 11 CW); side: 0 DSB, 1 USB, 2 LSB

typedef struct {
	const char *name;
	uint32_t lo, hi;
	uint8_t nsub;		// 1..3 band-stacking slots
	uint8_t def_sub;	// initial active slot
	uint8_t tx;		// 1: TX-capable band; 2 (EA7JRS): with Settings > TX range > Wide
	band_slot_t init[3];
	uint8_t svc;		// EA7JRS: a service with its own width, step and power cap (radio_svc_cap): 1 marine, 2 PMR446, 3 GMRS, 4 FRS
} band_def_t;

static const band_def_t band_defs[] = {
	{ "17m HF",    18068000u,  18168000u, 2, 1, 0, { {  18080000u, 11, 0 }, {  18130000u,  9, 1 }, { 0, 0, 0 } }, 0 },
	{ "15m HF",    21000000u,  21450000u, 2, 1, 0, { {  21050000u, 11, 0 }, {  21200000u,  9, 1 }, { 0, 0, 0 } }, 0 },
	{ "12m HF",    24890000u,  24990000u, 2, 1, 0, { {  24900000u, 11, 0 }, {  24940000u,  9, 1 }, { 0, 0, 0 } }, 0 },
	{ "11m CB",    26905000u,  27405000u, 3, 2, 0, { {  27005000u, 11, 0 }, {  27385000u,  9, 1 }, {  27185000u, 0, 0 } }, 0 },	// EA7JRS: lo 26.905 = UN-5 small-boat safety channels
	{ "10m HF",    28000000u,  29700000u, 3, 1, 0, { {  28050000u, 11, 0 }, {  28500000u,  9, 1 }, {  29600000u, 0, 0 } }, 0 },
	{ "8m",        40650000u,  40750000u, 2, 1, 0, { {  40675000u, 11, 0 }, {  40680000u,  9, 1 }, { 0, 0, 0 } }, 0 },	// EA7JRS: Spain's experimental 8 m amateur band 40.650-40.750 (URE/SETID, 100 W PEP fixed; RX only on this HW)
	{ "6m",        50000000u,  54000000u, 3, 1, 0, { {  50090000u, 11, 0 }, {  50150000u,  9, 1 }, {  51510000u, 0, 0 } }, 0 },
	{ "4m",        70000000u,  70500000u, 3, 1, 0, { {  70050000u, 11, 0 }, {  70200000u,  9, 1 }, {  70450000u, 0, 0 } }, 0 },
	{ "Air AM",   108000000u, 137000000u, 1, 0, 0, { { 121500000u, 10, 0 }, { 0, 0, 0 },           { 0, 0, 0 } }, 0 },
	{ "2m VHF",   144000000u, 148000000u, 3, 0, 1, { { 145500000u,  0, 0 }, { 144050000u, 11, 0 }, { 144300000u, 9, 1 } }, 0 },
	{ "Marine",   156000000u, 162025000u, 1, 0, 2, { { 156800000u,  0, 0 }, { 0, 0, 0 },           { 0, 0, 0 } }, 1 },
	{ "70cm UHF", 420000000u, 450000000u, 3, 0, 1, { { 433500000u,  0, 0 }, { 432050000u, 11, 0 }, { 432200000u, 9, 1 } }, 0 },
	{ "PMR446",   446000000u, 446200000u, 1, 0, 2, { { 446006250u,  0, 0 }, { 0, 0, 0 },           { 0, 0, 0 } }, 2 },
	{ "23cm",    1240000000u,1300000000u, 3, 1, 0, { {1296050000u, 11, 0 }, {1269000000u,  9, 1 }, {1297500000u, 0, 0 } }, 0 },
	// EA7JRS: GMRS and FRS share their channels (last, so the bands above keep their places): the one chosen sets the cap
	{ "GMRS",    462550000u, 467725000u, 1, 0, 2, { { 462562500u,  0, 0 }, { 0, 0, 0 },           { 0, 0, 0 } }, 3 },
	{ "FRS",     462550000u, 467725000u, 1, 0, 2, { { 462562500u,  0, 0 }, { 0, 0, 0 },           { 0, 0, 0 } }, 4 },
};
#define NBANDS ((int)(sizeof band_defs / sizeof band_defs[0]))

static band_slot_t band_mem[NBANDS][3];
static uint8_t band_sub[NBANDS];
static uint8_t band_init_done;
static int band_sel;

static void band_init(void)
{
	if (band_init_done) return;
	band_init_done = 1;
	for (int i = 0; i < NBANDS; i++) {
		band_sub[i] = band_defs[i].def_sub;
		for (int s = 0; s < band_defs[i].nsub; s++) band_mem[i][s] = band_defs[i].init[s];
		if (i == 9 && ui_region() == 2) band_mem[i][0].hz = 146520000u;		// Region 2: 2m FM calling
		if (i == 11 && ui_region() == 2) band_mem[i][0].hz = 446000000u;	// Region 2: 70cm FM calling
	}
}
static int band_of_hz(uint32_t hz)
{
	for (int i = 0; i < NBANDS; i++) if (hz >= band_defs[i].lo && hz <= band_defs[i].hi) return i;
	return -1;
}
static int band_sub_match(int b, uint8_t mode)
{
	for (int s = 0; s < band_defs[b].nsub; s++) if (band_mem[b][s].mode == mode) return s;
	return band_sub[b];
}
static void band_save_cur(void)
{
	band_init();
	if (!radio_is_vfo()) return;
	int b = band_of_hz(rv.hz);
	if (b < 0) return;
	uint8_t m = settings[SET_MODE].v, side = (uint8_t)radio_ssb_side();
	int s = band_sub_match(b, m);
	band_sub[b] = (uint8_t)s;
	band_mem[b][s] = (band_slot_t){ rv.hz, m, side };
}
static const char *band_mode_lbl(uint8_t m, uint8_t side)
{
	if (m == 11) return "CW";
	if (m == 10) return "AM";
	if (m == 9) return side == 2 ? "LSB" : "USB";
	return mode_name(m);
}
static void band_apply(int b, int sub_override)
{
	band_init();
	if (b < 0 || b >= NBANDS) return;
	band_save_cur();
	int s = sub_override >= 0 ? (sub_override % band_defs[b].nsub) : (int)band_sub[b];
	band_sub[b] = (uint8_t)s;
	const band_slot_t *sl = &band_mem[b][s];
	if (sl->hz > rf_rx_max()) {
		settings[SET_WIDERX].v = 1; *slot(SET_WIDERX) = 1; settings_dirty(); settings_apply(SET_WIDERX);
	}
	vfo_clean();
	settings[SET_MODE].v = sl->mode; *slot(SET_MODE) = sl->mode;
	if (sl->mode == 9) radio_set_ssb_side(sl->side);
	radio_set_dmr(sl->mode, settings[SET_CC].v, settings[SET_TS].v + 1, TG_OF(settings[SET_TG].v));
	if (band_defs[b].svc) {		// EA7JRS: the service's width and step; GMRS or FRS for the power cap
		int w = band_defs[b].svc == 1 || band_defs[b].svc == 3, st = band_defs[b].svc == 1 ? 4 : 3;
		settings[SET_BW].v = (uint8_t)w; *slot(SET_BW) = (uint8_t)w; settings_apply(SET_BW);
		settings[SET_STEP].v = (uint8_t)st; *slot(SET_STEP) = (uint8_t)st; settings_apply(SET_STEP);
		if (band_defs[b].svc >= 3) radio_svc_gmrs(band_defs[b].svc == 3);
	}
	radio_vfo(sl->hz);
	if (screen == S_HOME) home_draw();
	char t[48], *p = put_s(t, band_defs[b].name);
	p = put_s(p, " "); p = put_s(p, band_mode_lbl(sl->mode, sl->side));
	p = put_s(p, " "); put_freq(p, sl->hz, 3);
	toast(t);
}
static void band_step_key(int dir)
{
	band_init();
	int cur = band_of_hz(rv.hz);
	int b = cur < 0 ? (dir > 0 ? 9 : 11) : (cur + dir + NBANDS) % NBANDS;
	// Skip 23cm on quick Band+/- unless Wide receive is already enabled
	if (band_defs[b].init[0].hz > rf_rx_max()) b = (b + dir + NBANDS) % NBANDS;
	band_apply(b, -1);
}
static void bands_row(int i, char *a, char *b)
{
	band_init();
	const band_def_t *d = &band_defs[i];
	const band_slot_t *sl = &band_mem[i][band_sub[i]];
	char *p = put_s(a, d->name);
	if (d->nsub > 1) { p = put_s(p, " ["); p = put_s(p, band_mode_lbl(sl->mode, sl->side)); *p++ = ']'; *p = 0; }
	else { p = put_s(p, " "); put_s(p, band_mode_lbl(sl->mode, sl->side)); }
	p = put_freq(b, sl->hz, 3);
	if (d->tx == 1 || (d->tx == 2 && settings[SET_TXRANGE].v && (d->svc < 3 || ui_region() == 2))) put_s(p, " TX");	// (GMRS / FRS: Region 2 only)
}
static void bands_draw(void)
{
	band_init();
	const band_def_t *d = &band_defs[band_sel < NBANDS ? band_sel : 0];
	char hint[48], *p = hint;
	if (d->nsub > 1) {
		p = put_s(p, "OK: tune  P1/2:");
		for (int s = 0; s < d->nsub; s++) {
			*p++ = s ? '/' : ' ';
			p = put_s(p, band_mode_lbl(band_mem[band_sel][s].mode, band_mem[band_sel][s].side));
		}
		put_s(p, d->nsub == 3 ? "  1-3" : "  1-2");
	} else {
		put_s(hint, d->tx == 1 ? "OK: tune VFO (TX/RX band)" : d->svc >= 3 && ui_region() != 2 ? "OK: tune (RX only outside R2)" : d->tx ? "OK: tune (TX: TX range Wide)" : "OK: tune VFO (RX only)");
	}
	list_draw("Bands", hint);
}
static void bands_open(void)
{
	band_init();
	int cur = band_of_hz(rv.hz);
	band_sel = cur >= 0 ? cur : 9;
	list_set(NBANDS, band_sel, bands_row);
	lst_small = 1;
	bands_draw();
}
static void bands_key(int k)
{
	if (list_key(k)) { band_sel = lst_i; bands_draw(); return; }
	band_sel = lst_i;
	const band_def_t *d = &band_defs[band_sel];
	if (d->nsub > 1 && (k == K_P1 || k == K_P2 || k == K_STAR || k == K_HASH)) {
		band_sub[band_sel] = (uint8_t)((band_sub[band_sel] + ((k == K_P1 || k == K_STAR) ? d->nsub - 1 : 1)) % d->nsub);
		list_row(band_sel);
		bands_draw();
		return;
	}
	if (d->nsub > 1 && k >= K_1 && k < K_1 + d->nsub) {
		screen = S_HOME;
		band_apply(band_sel, k - K_1);
		return;
	}
	if (k == K_OK) {
		int sub = -1;
		// Band-stacking: pressing OK again on the already-active band/slot cycles to the next mode slot
		if (d->nsub > 1 && radio_is_vfo() && band_of_hz(rv.hz) == band_sel) {
			int cur_sub = band_sub_match(band_sel, settings[SET_MODE].v);
			if ((int)band_sub[band_sel] == cur_sub) sub = (cur_sub + 1) % d->nsub;
		}
		screen = S_HOME;
		band_apply(band_sel, sub);
	}
}
