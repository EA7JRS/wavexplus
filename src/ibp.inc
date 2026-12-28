// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- Tools > IBP beacons: the NCDXF / IARU International Beacon Project (ibp.c). The GPS clock says which of the 18
// beacons is on each of the five bands; the radio listens in CW and, from the signal level alone, says how many of the
// four dashes (100 W, 10 W, 1 W, 100 mW) came through. Two ways: follow one beacon up the bands (a new band every 10 s)
// or stay on one band and hear them all go by. *: the grid of what was heard (18 x 5). As the APRS LoRa+ app's IBP
// screen, the same table and schedule. Included by ui.c ----
static int ibp_moved, ibp_pv, ibp_pz, ibp_pi, ibp_pmode, ibp_grid_view, ibp_follow = -1, ibp_bnd, ibp_tuned = -1;
static uint32_t ibp_ph, ibp_slot_id = 0xFFFFFFFFu, ibp_draw_ms;
static uint8_t ibp_ok;          // the meter has the whole slot on the band it is for
static ibp_meter_t ibp_m;
static ibp_result_t ibp_last; static int ibp_last_b = -1, ibp_last_band;

static int ibp_time(uint32_t *sod, uint32_t *ms)
{
	if (!gps.tod_ok) return 0;
	*sod = (uint32_t)gps.hour * 3600u + (uint32_t)gps.minute * 60u + gps.second; *ms = gps_sub_ms();
	return 1;
}
static int ibp_band_now(uint32_t sod) { return ibp_follow >= 0 ? ibp_band_of(ibp_follow, sod) : ibp_bnd; }
static void ibp_set_mode(int m)
{
	settings[SET_MODE].v = (uint8_t)m; *slot(SET_MODE) = (uint8_t)m;
	radio_set_dmr(m, settings[SET_CC].v, settings[SET_TS].v + 1, TG_OF(settings[SET_TG].v));
}
static void ibp_tune(int band)
{
	if (band < 0 || band == ibp_tuned) return;
	ibp_tuned = band; radio_vfo(ibp_hz[band]);
}
static char *ibp_res(char *p, uint8_t res)
{
	if (res == IBP_UNSEEN) return put_s(p, "--");
	if (!res) return put_s(p, "not heard");
	if (res == 1) return put_s(p, "callsign");
	p = put_u(p, res - 1u, 1, ' '); return put_s(p, res == 2 ? " dash" : " dashes");
}
static char *ibp_where(char *p, int b)
{
	int32_t la, lo;
	if (!(gps.fix || gps.had_fix) || !ibp_pos(b, &la, &lo)) return put_s(p, ibp_beacons[b].grid);
	p = put_dist10(p, geo_metres_e5(gps.lat_e5, gps.lon_e5, la, lo) / 100u); *p++ = ' ';
	p = put_u(p, (uint32_t)geo_bearing_e5(gps.lat_e5, gps.lon_e5, la, lo), 3, '0'); return p;
}
static const char ibp_mark[] = "-c1234";
static void ibp_grid_draw(void)	// a fixed column per band: the font is proportional
{
	app_title("IBP heard");
	static const char *const hdr[IBP_NB] = { "20", "17", "15", "12", "10" };
	for (int k = 0; k < IBP_NB; k++) gfx_text_box(&f_tiny, 92 + k * 24, 46, 24, 14, 6, 0, hdr[k], C_DIM, C_BG);
	for (int i = 0; i < IBP_N; i++) {
		const int y = 60 + i * 12;
		gfx_text_box(&f_tiny, 0, y, 92, 12, 8, -1, ibp_beacons[i].call, i == ibp_follow ? C_CYAN : C_TEXT, C_BG);
		for (int k = 0; k < IBP_NB; k++) {
			const uint8_t r = ibp_grid[i][k].res; const char m[2] = { r == IBP_UNSEEN ? '.' : ibp_mark[r > 5 ? 5 : r], 0 };
			gfx_text_box(&f_tiny, 92 + k * 24, y, 24, 12, 9, -1, m, r == IBP_UNSEEN ? C_DIM : r >= 4 ? C_GREEN : r >= 2 ? C_YELLOW : C_TEXT, C_BG);
		}
	}
	gfx_text_c(&f_tiny, SAFE_W / 2, 278, ". unseen  - none  c call  1-4 dashes", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 294, "0: clear   *: back", C_DIM, C_BG);
}
static void ibp_live(int full)
{
	uint32_t sod, ms; char t[56], *p;
	if (full) app_title("IBP beacons");
	if (!ibp_time(&sod, &ms)) {
		gfx_text_box(&f_small, 0, 60, SAFE_W, 20, 10, 0, "Waiting for the GPS time", C_ORANGE, C_BG);
		return;
	}
	const int cur = ibp_band_now(sod);
	p = ibp_follow >= 0 ? put_s(t, "FOLLOW ") : put_s(t, "BAND ");
	p = put_s(p, ibp_follow >= 0 ? ibp_beacons[ibp_follow].call : ibp_band_name[ibp_bnd]);
	if (cur >= 0) { p = put_s(p, "  "); p = put_freq(p, ibp_hz[cur], 3); }
	else { p = put_s(p, "  next "); p = put_u(p, (uint32_t)ibp_wait(ibp_follow, 0, sod), 1, ' '); put_s(p, " s"); }
	gfx_text_box(&f_small, 0, 44, SAFE_W, 18, 6, 0, t, C_CYAN, C_BG);
	for (int k = 0; k < IBP_NB; k++) {      // on the air now, one row a band
		const int b = ibp_on_air(k, sod), y = 66 + k * 34;
		const color_t bg = k == cur ? C_CARD : C_BG;
		p = put_s(t, ibp_band_name[k]); p = put_s(p, "  "); put_s(p, ibp_beacons[b].call);
		gfx_text_box(&f_small, 0, y, SAFE_W, 18, 6, 0, t, k == cur ? C_TEXT : C_DIM, bg);
		p = put_s(t, ibp_beacons[b].where); p = put_s(p, "  "); ibp_where(p, b);
		gfx_text_box(&f_tiny, 0, y + 18, SAFE_W, 14, 6, 0, t, C_DIM, bg);
	}
	p = put_s(t, "left "); p = put_u(p, 10u - sod % 10u, 1, ' '); p = put_s(p, " s   ");
	p = put_s(p, rf.dbm < 0 ? "-" : ""); p = put_u(p, (uint32_t)(rf.dbm < 0 ? -rf.dbm : rf.dbm), 1, ' '); put_s(p, " dBm");
	gfx_text_box(&f_small, 0, 238, SAFE_W, 18, 6, 0, t, C_TEXT, C_BG);
	if (ibp_last_b >= 0) {
		p = put_s(t, ibp_beacons[ibp_last_b].call); *p++ = ' '; p = put_s(p, ibp_band_name[ibp_last_band]); p = put_s(p, ": ");
		p = ibp_res(p, (uint8_t)(ibp_last.heard ? 1 + ibp_last.dashes : 0));
		if (ibp_last.heard) { p = put_s(p, "  "); p = put_u(p, (uint32_t)ibp_last.snr, 1, ' '); put_s(p, " dB"); }
		gfx_text_box(&f_small, 0, 258, SAFE_W, 18, 6, 0, t, ibp_last.dashes >= 3 ? C_GREEN : ibp_last.heard ? C_YELLOW : C_DIM, C_BG);
	}
	if (full) gfx_text_c(&f_tiny, SAFE_W / 2, 290, "Up/Dn: beacon  #: follow/band  *: grid", C_DIM, C_BG);
}
static void ibp_draw(void) { if (ibp_grid_view) ibp_grid_draw(); else ibp_live(1); }
static void ibp_open(void)
{
	if (!ibp_moved) { ibp_moved = 1; ibp_pv = radio_is_vfo(); ibp_pz = radio_zone(); ibp_pi = radio_index(); ibp_ph = rv.hz; ibp_pmode = settings[SET_MODE].v; }
	static uint8_t init; if (!init) { init = 1; ibp_grid_clear(); }
	ibp_set_mode(11);       // CW: the beacons' tone, and the level the meter reads
	ibp_tuned = -1; ibp_ok = 0; ibp_slot_id = 0xFFFFFFFFu; ibp_grid_view = 0;
	uint32_t sod, ms; if (ibp_time(&sod, &ms)) ibp_tune(ibp_band_now(sod)); else ibp_tune(ibp_bnd);
	ibp_draw();
}
static void ibp_leave(void)
{
	if (!ibp_moved) return;
	ibp_moved = 0; ibp_set_mode(ibp_pmode);
	if (ibp_tuned < 0 || rf.hz != ibp_hz[ibp_tuned]) return;
	if (ibp_pv) radio_vfo(ibp_ph); else radio_select(ibp_pz, ibp_pi);
}
static void ibp_key(int k)
{
	if (k == K_STAR) { ibp_grid_view = !ibp_grid_view; ibp_draw(); return; }
	if (ibp_grid_view) { if (k == K_0) { ibp_grid_clear(); ibp_grid_draw(); toast("Grid cleared"); } return; }
	if (k == K_HASH) { ibp_follow = ibp_follow >= 0 ? -1 : 0; ibp_ok = 0; }
	else if (k == K_UP || k == K_DOWN || k == K_P1 || k == K_P2) {
		const int d = k == K_DOWN || k == K_P2 ? 1 : -1;
		if (ibp_follow >= 0) ibp_follow = (ibp_follow + d + IBP_N) % IBP_N; else ibp_bnd = (ibp_bnd + d + IBP_NB) % IBP_NB;
		ibp_ok = 0;
	} else if (k == K_OK && ibp_follow >= 0) {
		int32_t la, lo; if (ibp_pos(ibp_follow, &la, &lo)) { char nm[8]; strncpy(nm, ibp_beacons[ibp_follow].call, 7); nm[7] = 0; nav_goto(2, nm, la, lo); }
		return;
	} else return;
	uint32_t sod, ms; if (ibp_time(&sod, &ms)) ibp_tune(ibp_band_now(sod));
	ibp_live(1);
}
// every 100 ms with the app open: the level into its 100 ms bin; at each slot change the slot just gone is measured
static void ibp_tick(uint32_t ms_step)
{
	(void)ms_step;
	if (!(screen == S_APP && app_id == A_IBP)) return;
	uint32_t sod, ms;
	if (!ibp_time(&sod, &ms)) { if ((ibp_draw_ms += 100) >= 1000) { ibp_draw_ms = 0; if (!ibp_grid_view) ibp_live(0); } return; }
	const uint32_t id = sod / 10u;
	if (id != ibp_slot_id) {
		if (ibp_ok && ibp_tuned >= 0 && ibp_slot_id != 0xFFFFFFFFu) {
			const uint32_t was = ibp_slot_id * 10u;
			const int b = ibp_on_air(ibp_tuned, was);
			ibp_last = ibp_meter_read(&ibp_m); ibp_last_b = b; ibp_last_band = ibp_tuned;
			ibp_grid_put(b, ibp_tuned, ibp_last, was);
		}
		ibp_slot_id = id; ibp_meter_clear(&ibp_m);
		const int band = ibp_band_now(sod);
		ibp_tune(band);
		ibp_ok = band >= 0 && sod % 10u == 0 && ms < 300;       // a whole slot only from its start
		if (ibp_grid_view) ibp_grid_draw(); else ibp_live(0);
	}
	if (ibp_ok && ibp_tuned == ibp_band_now(sod)) ibp_meter_put(&ibp_m, (int)(sod % 10u * 10u + ms / 100u), rf.dbm);
	if ((ibp_draw_ms += 100) >= 500) { ibp_draw_ms = 0; if (!ibp_grid_view) ibp_live(0); }
}
