// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the Satellites app, as the SAT tab of the APRS LoRa+ project. The list sorted by the next pass with a
// countdown; three pages for a satellite: the figures (pass to the second, where it rises, peaks and sets, the two passes
// after it, the age of the orbit data), the sky (the path of the pass and where the satellite is now) and pointing (the
// APRS LoRa+ dial, course up while you walk, with the azimuth in amber). Doppler: the two links followed on every page,
// each one on its own (the 70 cm one moves three times as fast as the 2 m one), the shift shown, a trim for a satellite or
// a radio that is off frequency and the 74.4 Hz tone that arms SO-50. (ui.c: jd_now, obs_lat, obs_lon, put_local.)
#define SAT_TRK 13			// points of the path on the sky page
#define SAT_STEP 400			// Hz either link may drift before the radio is tuned again
#define SAT_OLD 14			// days after which the orbit data is called old
static int sat_view = -1, sat_tuned;	// the satellite on screen (its number, not its row)
static int sat_was_up;			// EA7JRS: the satellite has been above the horizon during this background track (so LOS ends it)
static int sat_moved, sat_pv, sat_pz, sat_pi; static uint32_t sat_ph;	// EA7JRS: the VFO/channel before tracking, to restore on leaving the app
static uint8_t sat_ord[MAXSATS], sat_page, sat_arm, sat_inv, sat_was_tx;	// sat_inv: 0 FM/RX trim, 1 inverting linear, 2 non-inverting linear
static int16_t sat_trim;		// Hz, on the downlink
static uint32_t sat_dn, sat_up;	// where the radio was left
static pass_t sat_nx[2];		// the two passes after the next one
static psearch_t sat_q;
static int8_t sat_nxi;			// which of them is being searched (2: done)
static int16_t trk_az[SAT_TRK]; static int8_t trk_el[SAT_TRK]; static uint8_t trk_n;
static double sat_base;		// the pass the path and the later passes belong to
static int sat_last = -1;

static double obs_alt(void) { return gps.fix && gps.alt_ok ? gps.alt_dm / 10000.0 : 0.05; }
static int sat_ready(void) { return gps.have_time && have_pos(); }
static int sat_class(int s, double now)	// 0 in a pass, 1 a pass to come, 2 searching, 3 none today
{
	const pass_t *p = &passes[s];
	if (p->state == 2) return p->set_jd <= now ? 2 : p->rise_jd <= now ? 0 : 1;
	return p->state == 3 ? 3 : 2;
}
static int sat_sort(void)		// the rows by what comes first; 1 when the order changed
{
	double now = sat_ready() ? jd_now() : 0;
	int moved = 0, sel = lst_i > 0 && lst_i < NSATS ? sat_ord[lst_i] : -1;	// (the top row stays the top row)
	for (int i = 1; i < NSATS; i++) {
		int s = sat_ord[i], c = sat_class(s, now), j = i;
		double k = c == 0 ? passes[s].set_jd : passes[s].rise_jd;
		while (j > 0) {
			int o = sat_ord[j - 1], oc = sat_class(o, now);
			double ok = oc == 0 ? passes[o].set_jd : passes[o].rise_jd;
			if (oc < c || (oc == c && (c > 1 || ok <= k))) break;
			sat_ord[j] = (uint8_t)o; j--; moved = 1;
		}
		sat_ord[j] = (uint8_t)s;
	}
	lst_dim = 0;
	for (int i = 0; i < NSATS; i++) {
		int s = sat_ord[i], c = sat_class(s, now);
		if (c == 3 || (c == 1 && passes[s].max_el < 10.0)) lst_dim |= 1u << i;	// a pass too low to work
		if (moved && s == sel) { lst_i = i; if (lst_i < lst_top || lst_i >= lst_top + LROWS) lst_top = lst_i >= LROWS ? lst_i - LROWS + 1 : 0; }
	}
	return moved;
}
static char *put_cd(char *p, double days)	// a countdown: 4:05, 1 h 23
{
	uint32_t s = days <= 0 ? 0 : (uint32_t)(days * 86400.0 + 0.5);
	if (s < 6000) { p = put_u(p, s / 60, 1, ' '); *p++ = ':'; return put_u(p, s % 60, 2, '0'); }
	p = put_u(p, s / 3600, 1, ' '); p = put_s(p, " h "); return put_u(p, s / 60 % 60, 2, '0');
}
static char *put_shift(char *p, uint32_t now, uint32_t nominal)	// the Doppler shift: +9.8k
{
	int32_t d = (int32_t)(now - nominal), a = d < 0 ? -d : d;
	*p++ = d < 0 ? '-' : '+';
	p = put_u(p, (uint32_t)(a + 50) / 1000, 1, ' '); *p++ = '.'; p = put_u(p, (uint32_t)(a + 50) / 100 % 10, 1, '0'); *p++ = 'k'; *p = 0;
	return p;
}
static char *put_deg(char *p, double el) { int e = (int)(el + 0.5); p = put_u(p, (uint32_t)(e < 0 ? 0 : e), 1, ' '); return put_s(p, " deg"); }
static void sat_row(int i, char *a, char *b)
{
	int s = sat_ord[i];
	strcpy(a, satdefs[s].name);
	if (!sat_ready()) { put_s(b, "needs GPS"); return; }
	double now = jd_now();
	const pass_t *ps = &passes[s];
	char *p = b;
	switch (sat_class(s, now)) {
	case 0: {
		look_t L;
		look(&sats[s], now, obs_lat(), obs_lon(), obs_alt(), &L);
		p = put_s(p, "UP "); p = put_u(p, (uint32_t)(L.el < 0 ? 0 : L.el), 1, ' '); p = put_s(p, "  "); p = put_cd(p, ps->set_jd - now); put_s(p, " left");
		return; }
	case 1:
		if (ps->rise_jd - now < 100.0 / 1440) { p = put_u(p, (uint32_t)((ps->rise_jd - now) * 1440.0 + 0.5), 1, ' '); p = put_s(p, " min"); }
		else p = put_local(p, ps->rise_jd);
		p = put_s(p, "  "); put_deg(p, ps->max_el);
		return;
	case 3: put_s(p, "none today"); return;
	default: put_s(p, "..."); return;
	}
}
static void sats_open(int sel)
{
	if (sat_view < 0 && lst_row != sat_row) for (int i = 0; i < MAXSATS; i++) sat_ord[i] = (uint8_t)i;
	list_set(NSATS, sel, sat_row); lst_small = 1;
	sat_sort();
}
static void sat_hint(void)		// under the list: what OK does, or that the orbit data is old
{
	char t[40], *p;
	int old = 0, y = LIST_Y + LROWS * LROW_H + 8;
	if (gps.have_time) for (int i = 0; i < NSATS; i++) { int a = sats_age_days(i, jd_now()); if (a > old) old = a; }
	gfx_fill(0, y, SAFE_W, 14, C_BG);
	if (!NSATS) gfx_text_c(&f_tiny, SAFE_W / 2, y, "No satellites: download a list in the WebUI", C_ORANGE, C_BG);	// EA7JRS: no factory satellites
	else if (old > SAT_OLD) { p = put_s(t, "Orbit data "); p = put_u(p, (uint32_t)old, 1, ' '); put_s(p, " days old: update it"); gfx_text_c(&f_tiny, SAFE_W / 2, y, t, C_ORANGE, C_BG); }
	else gfx_text_c(&f_tiny, SAFE_W / 2, y, "OK: pass, sky and tuning", C_DIM, C_BG);
}

// ---- the work between ticks: the path of the pass, then the two passes after it, then everybody's next pass ----
static void sat_work(void)
{
	if (!sat_ready()) return;
	if (sat_view >= 0 && passes[sat_view].state == 2) {
		const pass_t *ps = &passes[sat_view];
		if (sat_base != ps->rise_jd) { sat_base = ps->rise_jd; trk_n = 0; sat_nxi = -1; sat_nx[0].state = sat_nx[1].state = 0; }
		if (trk_n < SAT_TRK) {
			look_t L;
			look(&sats[sat_view], ps->rise_jd + (ps->set_jd - ps->rise_jd) * trk_n / (SAT_TRK - 1), obs_lat(), obs_lon(), obs_alt(), &L);
			trk_az[trk_n] = (int16_t)L.az; trk_el[trk_n] = (int8_t)(L.el < 0 ? 0 : L.el); trk_n++;
			return;
		}
		if (sat_nxi < 2) {
			if (sat_nxi < 0) { sat_nxi = 0; pass_begin(&sat_q, &sats[sat_view], &sat_nx[0], ps->set_jd + 1.0 / 1440); return; }
			if (pass_step(&sat_q, obs_lat(), obs_lon())) {
				if (sat_nx[sat_nxi].state != 2 || ++sat_nxi >= 2) sat_nxi = 2;
				else pass_begin(&sat_q, &sats[sat_view], &sat_nx[1], sat_nx[0].set_jd + 1.0 / 1440);
			}
			return;
		}
	}
	sats_step(jd_now(), obs_lat(), obs_lon(), 1);
}

// ---- Doppler: the radio follows both links while "tuned" ----
static uint16_t sat_tone(void) { const satdef_t *d = &satdefs[sat_view]; return sat_arm && d->tone ? 744 : d->tone; }
static int32_t sat_up_trim(void) { return sat_inv == 1 ? -sat_trim : sat_inv == 2 ? sat_trim : 0; }
// EA7JRS: an APRS satellite: a digipeater on 145.825, both ways (the ISS, SONATE-2, NO-44). While it is followed, APRS
// goes through it (radio_aprs_sat): what it repeats is decoded, and P2 sends your beacon up to it
static int sat_aprs(int s) { const satdef_t *d = &satdefs[s]; return d->up >= 145820000u && d->up <= 145830000u && d->down >= 145820000u && d->down <= 145830000u; }
static void sat_stop_track(void) { sat_tuned = 0; sat_was_tx = 0; sat_was_up = 0; sat_dn = sat_up = 0; radio_sat_clear(); radio_aprs_sat(0); }
static int sat_follow(const look_t *L, int force)
{
	if (sat_view < 0 || sat_view >= NSATS) { sat_stop_track(); return 0; }
	const satdef_t *d = &satdefs[sat_view];
	uint32_t dn = (uint32_t)((int32_t)doppler(d->down, L->rate_kms, 0) + sat_trim);
	uint32_t up = (uint32_t)((int32_t)doppler(d->up, L->rate_kms, 1) + sat_up_trim());
	if (!sat_tuned) { sat_was_tx = 0; return 0; }
	if (!d->down) return 0;		// EA7JRS: this satellite has no downlink frequency (bad or missing data): do not tune the VFO to ~0 Hz
	if (rv.tx) { sat_was_tx = 1; return 0; }
	// If the user switched to a memory channel or manually tuned >50 kHz away, release background tracking
	if (!force && sat_dn) {
		uint32_t drift = rv.hz > sat_dn ? rv.hz - sat_dn : sat_dn - rv.hz;
		if (!radio_is_vfo() || drift > 50000u) { sat_stop_track(); return 0; }
	}
	if (sat_was_tx) { sat_was_tx = 0; force = 1; }	// immediate Doppler re-center on TX->RX
	uint32_t step = (rv.mode == 9 || rv.mode == 11 || sat_inv) ? 50u : (uint32_t)SAT_STEP;
	uint32_t a = dn > sat_dn ? dn - sat_dn : sat_dn - dn, b = up > sat_up ? up - sat_up : sat_up - up;
	if (force || a >= step || b >= step) {
		if (!sat_moved) { sat_moved = 1; sat_pv = radio_is_vfo(); sat_pz = radio_zone(); sat_pi = radio_index(); sat_ph = rv.hz; }	// EA7JRS: remember the VFO before the first Doppler tune
		radio_sat_vfo(dn, up, sat_tone(), d->name);
		if (sat_aprs(sat_view)) radio_aprs_sat(up);	// (the beacons go up on the shifted frequency)
		sat_dn = dn; sat_up = up;
		return 1;
	}
	return 0;
}
// EA7JRS: leaving the SAT app: stop the Doppler tracking (so nothing keeps re-tuning the VFO in the background) and put
// the VFO / channel back where it was before tracking started.
static void sat_leave(void)
{
	sat_stop_track();
	if (sat_moved) { sat_moved = 0; if (sat_pv) radio_vfo(sat_ph); else radio_select(sat_pz, sat_pi); }
	radio_dual_clear();	// EA7JRS: clear VFO B (the satellite uplink) so it does not linger on side B after leaving the app
}
static void sat_bg_tick(void)	// background Doppler when outside the SAT app (VFO A=RX, VFO B=TX)
{
	if (!sat_tuned || sat_view < 0 || sat_view >= NSATS || !sat_ready()) return;
	look_t L; look(&sats[sat_view], jd_now(), obs_lat(), obs_lon(), obs_alt(), &L);
	if (L.el >= 0) sat_was_up = 1;			// EA7JRS: it rose during this background track
	else if (sat_was_up) {				// EA7JRS: the pass is over (LOS) -- release the background tracking so nothing lingers after you leave the app
		sat_stop_track();
		if (screen == S_HOME) { home_live(); home_side_b(); }
		toast("Satellite has set\nDoppler tracking off");
		return;
	}
	if (sat_follow(&L, 0) && screen == S_HOME && !entry[0] && !chn_entry[0]) { home_live(); home_side_b(); }
}
// EA7JRS: Doppler checked ~10x/s so a CW/SSB downlink stays on pitch. sat_follow still only re-tunes the radio when the
// drift reaches the 50 Hz step, so near TCA it re-tunes about 6x/s and far fewer away from it: smooth, without hammering
// the PLL. The screen keeps its 1 Hz refresh (this re-tunes the radio only, no redraw). Called from the 100 ms tick.
static void sat_track_fast(void)
{
	if (!sat_tuned || sat_view < 0 || sat_view >= NSATS || !sat_ready() || rv.tx) return;
	look_t L; look(&sats[sat_view], jd_now(), obs_lat(), obs_lon(), obs_alt(), &L);
	sat_follow(&L, 0);
}
static void sat_line(int y, const char *l, color_t lc, const char *r, color_t rc)
{
	gfx_fill(12, y, 198, 18, C_CARD);
	if (l) gfx_text(&f_small, 16, y, l, lc, C_CARD);
	if (r) gfx_text_r(&f_small, 204, y, r, rc, C_CARD);
}
static void sat_status(int y, color_t bg)	// what OK did, the trim and the tone
{
	char t[40], *p;
	if (bg == C_BG) gfx_fill(0, y, SAFE_W, 18, bg); else gfx_fill(12, y, 198, 18, bg);
	if (!satdefs[sat_view].down) { gfx_text_c(&f_small, SAFE_W / 2, y, "No frequency: pass tracking only", C_DIM, bg); return; }	// EA7JRS: a TLE with no known frequency
	if (!sat_tuned) { gfx_text_c(&f_small, SAFE_W / 2, y, "OK: tune the radio", C_ORANGE, bg); return; }
	p = put_s(t, sat_aprs(sat_view) ? "APRS on  P2: beacon" : "Following Doppler");
	if (sat_trim) { p = put_s(p, " "); *p++ = sat_trim < 0 ? '-' : '+'; p = put_u(p, (uint32_t)(sat_trim < 0 ? -sat_trim : sat_trim) / 1000, 1, ' '); *p++ = '.'; p = put_u(p, (uint32_t)(sat_trim < 0 ? -sat_trim : sat_trim) / 100 % 10, 1, '0'); *p++ = 'k'; *p = 0; }
	if (sat_inv) p = put_s(p, sat_inv == 1 ? " INV" : " LIN");
	if (sat_arm && satdefs[sat_view].tone) put_s(p, " T74.4");
	gfx_text_c(&f_small, SAFE_W / 2, y, t, C_GREEN, bg);
}
// when the pass begins or ends, for a corner or a line: label and countdown; 0 when there is no pass
static int sat_when(char *lab, char *val, double now)
{
	const pass_t *ps = &passes[sat_view];
	int c = sat_class(sat_view, now);
	if (c > 1) { put_s(lab, c == 3 ? "NO PASS" : "PASS"); put_s(val, c == 3 ? "today" : "..."); return 0; }
	put_s(lab, c ? "AOS IN" : "LOS IN"); *put_cd(val, (c ? ps->rise_jd : ps->set_jd) - now) = 0;
	return 1;
}
static void sat_page_data(int full, const look_t *L, double now)
{
	char t[48], r[24], *p;
	const satdef_t *d = &satdefs[sat_view];
	const pass_t *ps = &passes[sat_view];
	if (full) gfx_round(CARD_X, 52, CARD_W, 212, 14, C_CARD, C_BG);
	gfx_fill(12, 58, 198, 34, C_CARD);
	p = put_s(t, "Az "); p = put_u(p, (uint32_t)L->az, 1, ' '); p = put_s(p, "   El ");
	if (L->el < 0) { *p++ = '-'; p = put_u(p, (uint32_t)(-L->el), 1, ' '); } else p = put_u(p, (uint32_t)L->el, 1, ' ');
	gfx_text(&f_big, 16, 58, t, L->el > 0 ? C_GREEN : C_TEXT, C_CARD);
	p = put_u(t, (uint32_t)L->range_km, 1, ' '); put_s(p, " km");
	int rr = (int)(L->rate_kms * 1000); p = put_s(r, rr < 0 ? "-" : "+"); p = put_u(p, (uint32_t)(rr < 0 ? -rr : rr), 1, ' '); put_s(p, " m/s");
	sat_line(94, t, C_DIM, r, C_DIM);
	uint32_t dn = (uint32_t)((int32_t)doppler(d->down, L->rate_kms, 0) + sat_trim);
	uint32_t up = (uint32_t)((int32_t)doppler(d->up, L->rate_kms, 1) + sat_up_trim());
	gfx_fill(12, 114, 198, 50, C_CARD);
	if (d->down) {
		p = put_s(t, "RX "); put_freq(p, dn, 4); gfx_text(&f_med, 16, 114, t, C_TEXT, C_CARD);
		put_shift(r, dn, (uint32_t)((int32_t)d->down + sat_trim)); gfx_text_r(&f_small, 204, 118, r, C_CYAN, C_CARD);
		p = put_s(t, "TX "); put_freq(p, up, 4); gfx_text(&f_med, 16, 139, t, C_TEXT, C_CARD);
		put_shift(r, up, (uint32_t)((int32_t)d->up + sat_up_trim())); gfx_text_r(&f_small, 204, 143, r, C_CYAN, C_CARD);
	} else {		// EA7JRS: a raw TLE with no frequency: pass prediction only
		gfx_text(&f_med, 16, 114, "RX --", C_DIM, C_CARD); gfx_text(&f_med, 16, 139, "TX --", C_DIM, C_CARD);
	}
	int c = sat_class(sat_view, now);
	char lab[12], val[12];
	if (sat_when(lab, val, now)) {
		p = put_s(t, c ? "AOS in " : "LOS in "); put_s(p, val);
		p = put_s(r, "max "); put_deg(p, ps->max_el);
		sat_line(166, t, c ? C_CYAN : C_GREEN, r, ps->max_el < 10.0 ? C_DIM : C_TEXT);
		p = put_local(t, ps->rise_jd); p = put_s(p, " - "); p = put_local(p, ps->set_jd); *p = 0;
		p = put_u(r, (uint32_t)((ps->set_jd - ps->rise_jd) * 1440.0 + 0.5), 1, ' '); put_s(p, " min");
		sat_line(184, t, C_TEXT, r, C_DIM);
		p = put_s(t, "Az "); p = put_u(p, (uint32_t)ps->rise_az, 1, ' '); p = put_s(p, " > "); p = put_u(p, (uint32_t)ps->max_az, 1, ' '); p = put_s(p, " > "); *put_u(p, (uint32_t)ps->set_az, 1, ' ') = 0;
		sat_line(202, t, C_DIM, 0, 0);
		p = put_s(t, "Then ");
		for (int k = 0; k < 2; k++) if (sat_nx[k].state == 2) { p = put_local(p, sat_nx[k].rise_jd); *p++ = ' '; *p++ = '('; p = put_u(p, (uint32_t)(sat_nx[k].max_el + 0.5), 1, ' '); p = put_s(p, ")  "); }
		if (sat_nx[0].state != 2) put_s(p, sat_nxi >= 2 ? "no more today" : "...");
		sat_line(220, t, C_DIM, 0, 0);
	} else {
		sat_line(166, c == 3 ? "No pass in the next day" : "Looking for the pass...", C_DIM, 0, 0);
		gfx_fill(12, 184, 198, 54, C_CARD);
	}
	int age = sats_age_days(sat_view, now);
	p = put_s(r, "data "); p = put_u(p, (uint32_t)age, 1, ' '); put_s(p, " d");
	sat_line(240, d->note, C_DIM, r, age > SAT_OLD ? C_ORANGE : C_DIM);
	sat_status(268, C_BG);
}
// The sky: north up, the horizon on the rim, rings at 30 and 60 degrees; the path of the pass from green (rise) to red (set)
static void sat_sky_xy(int cx, int cy, int r, int az, int el, int *x, int *y) { nav_at(cx, cy, az, r * (90 - (el < 0 ? 0 : el)) / 90, 0, x, y); }
static void sat_sky(int cx, int cy, int r, const look_t *L, int pass)
{
	int x0, y0, x1, y1, x2, y2;
	circle(cx, cy, 2 * r + 4, NV_RIM, C_BG); circle(cx, cy, 2 * r, NV_FACE, NV_RIM);
	for (int a = 0; a < 360; a += 6) { nav_at(cx, cy, a, r / 3, 0, &x0, &y0); gfx_fill(x0, y0, 1, 1, NV_MIN); nav_at(cx, cy, a + 2, r * 2 / 3, 0, &x0, &y0); gfx_fill(x0, y0, 1, 1, NV_MIN); }
	for (int k = 4; k < r; k += 5) { gfx_fill(cx - k, cy, 1, 1, NV_RING); gfx_fill(cx + k, cy, 1, 1, NV_RING); gfx_fill(cx, cy - k, 1, 1, NV_RING); gfx_fill(cx, cy + k, 1, 1, NV_RING); }
	for (int a = 0; a < 360; a += 30) {
		nav_at(cx, cy, a, r - 2, 0, &x0, &y0); nav_at(cx, cy, a, r - (a % 90 ? 6 : 9), 0, &x1, &y1);
		line(x0, y0, x1, y1, a % 90 ? 1 : 2, a % 90 ? NV_MID : NV_MAJ);
	}
	static const char *const nesw[4] = { "N", "E", "S", "W" };
	for (int a = 0; a < 360; a += 90) { nav_at(cx, cy, a, r - 19, 0, &x0, &y0); gfx_text_c(&f_small, x0, y0 - 9, nesw[a / 90], a ? RGB(0xF1, 0xF5, 0xF9) : NV_N, NV_FACE); }
	nav_at(cx, cy, 135, r / 3 + 6, 0, &x0, &y0); tiny_num(x0 - 3, y0 - 2, "60", NV_MID);
	nav_at(cx, cy, 135, r * 2 / 3 + 6, 0, &x0, &y0); tiny_num(x0 - 3, y0 - 2, "30", NV_MID);
	if (pass && trk_n > 1) {
		for (int i = 1; i < trk_n; i++) {
			sat_sky_xy(cx, cy, r, trk_az[i - 1], trk_el[i - 1], &x0, &y0); sat_sky_xy(cx, cy, r, trk_az[i], trk_el[i], &x1, &y1);
			line(x0, y0, x1, y1, 2, NV_B1);
		}
		sat_sky_xy(cx, cy, r, trk_az[0], trk_el[0], &x0, &y0); circle(x0, y0, 9, C_GREEN, NV_FACE);
		if (trk_n == SAT_TRK) { sat_sky_xy(cx, cy, r, trk_az[trk_n - 1], trk_el[trk_n - 1], &x0, &y0); circle(x0, y0, 9, C_RED, NV_FACE); }
	}
	{				// EA7JRS: a needle from the centre pointing at the satellite being tracked (which way to aim)
		int nx, ny, bx0, by0, bx1, by1;
		if (L->el > 0) sat_sky_xy(cx, cy, r, (int)L->az, (int)L->el, &nx, &ny); else nav_at(cx, cy, (int)L->az, r - 10, 0, &nx, &ny);
		nav_at(cx, cy, (int)L->az, 0, -4, &bx0, &by0); nav_at(cx, cy, (int)L->az, 0, 4, &bx1, &by1);
		nav_tri(bx0, by0, nx, ny, cx, cy, NV_AMB); nav_tri(bx1, by1, nx, ny, cx, cy, NV_AMB);
		circle(cx, cy, 5, NV_AMB, NV_FACE);
	}
	if (L->el > 0) { sat_sky_xy(cx, cy, r, (int)L->az, (int)L->el, &x0, &y0); circle(x0, y0, 13, RGB(0x0F, 0x17, 0x2A), NV_FACE); circle(x0, y0, 9, NV_AMB, RGB(0x0F, 0x17, 0x2A)); }
	else {				// below the horizon: where it is, on the rim
		color_t c = gfx_blend(NV_AMB, NV_FACE, 7);
		nav_at(cx, cy, (int)L->az, r - 10, 0, &x0, &y0); nav_at(cx, cy, (int)L->az, r + 1, -5, &x1, &y1); nav_at(cx, cy, (int)L->az, r + 1, 5, &x2, &y2);
		nav_tri(x0, y0, x1, y1, x2, y2, c);
	}
}
static void sat_page_sky(int full, const look_t *L, double now)
{
	char t[40], lab[12], *p;
	const int cx = SAFE_W / 2, cy = 129, r = 72;
	const satdef_t *d = &satdefs[sat_view];
	const pass_t *ps = &passes[sat_view];
	int pass = sat_class(sat_view, now) < 2;
	if (full) { gfx_round(CARD_X, 211, CARD_W, 80, 14, C_CARD, C_BG); sat_last = -1; }
	int x, y;
	sat_sky_xy(cx, cy, r, (int)L->az, (int)L->el, &x, &y);
	int key = x | y << 9 | (L->el > 0) << 18 | trk_n << 19 | pass << 24;
	if (key != sat_last) { sat_last = key; sat_sky(cx, cy, r, L, pass); }
	*put_u(t, (uint32_t)L->az, 3, '0') = 0; nav_corner(0, "AZ", t, NV_AMB);
	p = t; if (L->el < 0) *p++ = '-'; *put_u(p, (uint32_t)(L->el < 0 ? -L->el : L->el), 1, ' ') = 0; nav_corner(1, "EL", t, L->el > 0 ? C_GREEN : C_DIM);
	int have = sat_when(lab, t, now);
	nav_corner(2, lab, t, !have ? C_DIM : lab[0] == 'L' ? C_GREEN : C_CYAN);
	if (have) *put_u(t, (uint32_t)(ps->max_el + 0.5), 1, ' ') = 0; else put_s(t, "--");
	nav_corner(3, "MAX EL", t, have && ps->max_el >= 10.0 ? C_TEXT : C_DIM);
	if (have) { p = put_local(t, ps->rise_jd); p = put_s(p, " - "); *put_local(p, ps->set_jd) = 0; } else put_s(t, "--");
	nav_row(0, "Pass", t, C_TEXT);
	uint32_t dn = (uint32_t)((int32_t)doppler(d->down, L->rate_kms, 0) + sat_trim);
	uint32_t up = (uint32_t)((int32_t)doppler(d->up, L->rate_kms, 1) + sat_up_trim());
	if (d->down) { p = put_freq(t, dn, 4); *p++ = ' '; put_shift(p, dn, (uint32_t)((int32_t)d->down + sat_trim)); nav_row(1, "RX", t, C_TEXT);
		p = put_freq(t, up, 4); *p++ = ' '; put_shift(p, up, (uint32_t)((int32_t)d->up + sat_up_trim())); nav_row(2, "TX", t, C_TEXT); }
	else { nav_row(1, "RX", "--", C_DIM); nav_row(2, "TX", "--", C_DIM); }	// EA7JRS: a raw TLE with no frequency
	sat_status(215 + 3 * 18, C_CARD);
}
static void sat_detail(int full)
{
	static const char *const hint[2] = { "Up Dn: sky view   * #: trim", "Up Dn: figures   * #: trim" };
	if (full) {
		app_title(satdefs[sat_view].name);
		gfx_fill(0, 48, SAFE_W, 246, C_BG);
	}
	if (!sat_ready()) { if (full) { gfx_round(CARD_X, 52, CARD_W, 212, 14, C_CARD, C_BG); gfx_text_c(&f_small, SAFE_W / 2, 120, "Needs a GPS fix once", C_DIM, C_CARD); } return; }
	if (full) gfx_text_c(&f_tiny, SAFE_W / 2, 294, sat_aprs(sat_view) ? "Up Dn: page  * #: trim  P2: beacon" : !sat_page && satdefs[sat_view].tone ? "Up Dn: sky  * #: trim  0: 74.4 Hz" : hint[sat_page], C_DIM, C_BG);
	look_t L;
	double now = jd_now();
	look(&sats[sat_view], now, obs_lat(), obs_lon(), obs_alt(), &L);
	sat_follow(&L, 0);
	if (sat_page == 1) sat_page_sky(full, &L, now); else sat_page_data(full, &L, now);
}
static void sats_draw(void)
{
	if (sat_view >= 0) { sat_detail(1); return; }
	sat_sort();
	list_draw("Satellites", "");
	sat_hint();
}
static void sats_refresh(void)		// every second or so
{
	if (sat_view >= NSATS) { sat_view = -1; sat_tuned = 0; sats_open(0); sats_draw(); return; }	// (a new list came from the website)
	if (sat_view >= 0) { sat_detail(0); return; }
	if (sat_sort()) { sats_draw(); return; }
	for (int i = lst_top; i < lst_top + LROWS && i < NSATS; i++) list_row(i);
}
static void sats_key(int k)
{
	if (sat_view < 0) {
		if (k == K_OK && NSATS) {
			sat_view = sat_ord[lst_i]; sat_stop_track(); sat_page = 0; sat_trim = 0; sat_arm = 0; sat_inv = satdefs[sat_view].type;	// EA7JRS: inverting/non-inverting set from the satellite, not always FM
			sat_base = 0; trk_n = 0; sat_nxi = -1; sat_nx[0].state = sat_nx[1].state = 0;
			sats_draw(); return;
		}
		if (list_key(k)) sats_draw();
		return;
	}
	look_t L;
	int force = 0;
	if (k == K_UP || k == K_DOWN) { sat_page = (uint8_t)((sat_page + 1) % 2); sat_detail(1); return; }	// EA7JRS: two pages now (figures and the combined sky view)
	if (k == K_OK) { if (sat_tuned) { sat_stop_track(); toast("Doppler tracking off"); sat_detail(0); return; }
		if (!satdefs[sat_view].down) { toast("No frequency for this satellite\nDownload a list with frequencies"); return; }	// EA7JRS: a raw TLE has none
		sat_tuned = 1; force = 1; toast(sat_aprs(sat_view) ? "APRS through the satellite\nP2 sends your beacon" : "A=RX  B=TX  Doppler on"); }
	else if (k == K_P2 && sat_aprs(sat_view)) {	// EA7JRS: your beacon through the satellite (path ARISS, aprs.c)
		if (!sat_tuned) { toast("OK first: follow the satellite"); return; }
		if (radio_aprs_off() || radio_aprs_fsk()) { toast("Settings > APRS > Modem:\nAFSK 1200 for the satellites"); return; }
		toast(beacon_send()); sat_detail(0); return;
	}
	else if (k == K_STAR || k == K_HASH) { int ts = (rv.mode == 9 || rv.mode == 11 || sat_inv) ? 50 : 500; int v = sat_trim + (k == K_HASH ? ts : -ts); sat_trim = (int16_t)(v > 5000 ? 5000 : v < -5000 ? -5000 : v); force = 1; }
	else if (k == K_1) { sat_inv = (uint8_t)((sat_inv + 1) % 3); force = 1; toast(sat_inv == 1 ? "Linear: inverting transponder" : sat_inv == 2 ? "Linear: non-inverting" : "FM: RX trim only"); }
	else if (k == K_0 && satdefs[sat_view].tone) { sat_arm = !sat_arm; force = 1; toast(sat_arm ? "Tone 74.4 Hz (arms SO-50)" : "The satellite's tone"); }
	else return;
	if (sat_ready()) { look(&sats[sat_view], jd_now(), obs_lat(), obs_lon(), obs_alt(), &L); sat_follow(&L, force); }
	sat_detail(0);
}
