// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the VHF air band (108-137 MHz, AM), to listen: its parts and the frequencies that are the same everywhere,
// on the VFO in AM with the step (25 or 8.33 kHz) and the AM filter chosen here. Never transmitted on (rf.c). The
// frequencies of each airport and control centre differ: tune them from here with the step. Included by ui.c.

#include "air_names.h"	// EA7JRS 2.1.50: the 8.33 channel names and what each frequency is for
static const struct { const char *name; uint32_t hz; uint8_t k25; } air_ch[] = {	// k25: stays at 25 kHz (EU 2023/1771, art. 3 septies)
	{ "Emergency",   121500000u, 1 },		// the guard frequency
	{ "SAR",         123100000u, 1 },		// search and rescue, auxiliary
	{ "Air to air",  123450000u, 0 },
	{ "NAV VOR/ILS", 108000000u, 1 },		// 108-117.975: beacons and landing aids (50 kHz apart)
	{ "COM tower",   118000000u, 0 },		// 118-137: voice
	{ "COM ground",  121700000u, 0 },
	{ "COM area",    127000000u, 0 },
	{ "ACARS",       131725000u, 1 },		// data
	{ "ACARS 2",     131525000u, 1 },
	{ "ACARS 3",     131825000u, 1 },
	{ "VDL 2",       136975000u, 1 },		// data
	{ "Military guard", AIR_MIL_GUARD, 1 },	// EA7JRS 2.1.50: 243 MHz, UHF AM, the military emergency frequency (and emergency beacons'); receive only
};
#define NAIR ((int)(sizeof air_ch / sizeof air_ch[0]))
static int air_sel;
static uint8_t air_833, air_user, air_flt = 3;	// the step (0 25 kHz, 1 8.33 kHz; chosen with #, or the place's), the AM filter (3 Auto)
static uint8_t air_mode, air_exit_ask;		// EA7JRS: in aviation mode (121.5 guarded on VFO B); Back pressed once, waiting for a second Back to exit
// Voice is on 8.33 kHz channels in ICAO's European region, but not in the Canaries' flight information region (the same
// article); elsewhere 25 kHz. The Canaries: a box round the islands, 27-30 N, 13-19 W (the region itself is far larger)
static int air_default833(void)
{
	int32_t la = gps.fix ? gps.lat_e5 : saved.last_lat, lo = gps.fix ? gps.lon_e5 : saved.last_lon;
	if (ui_region() != 1) return 0;
	if (la != 0x7FFFFFFF && la >= 2700000 && la <= 3000000 && lo >= -1900000 && lo <= -1300000) return 0;
	return 1;
}
// EA7JRS (Manuel, 2026-12-26: "en la app aero no se alterna el tipo de paso"): the step goes by the frequency in use, not
// by the category: the app opens on 121.5 MHz (a 25 kHz channel), and from there * never changed anything. 8.33 kHz steps
// in the voice band, 117.975-137 MHz (from a 25 kHz channel such as 121.5 the next 8.33 channels are reached as well);
// the NAV band below (VOR / ILS, 50 kHz apart) stays at 25 kHz
static int air_com(uint32_t hz) { return hz >= 117975000u && hz <= 137000000u; }
static int air_step833(uint32_t hz) { return air_833 && air_com(hz); }
#define AIR_NAV 3		// "NAV VOR/ILS" in air_ch
#define AIR_NEAR 4		// the list's row after it: the VORs from the web installer, by distance (vordb.c)
static int air_of(int row) { return row < AIR_NEAR ? row : row == AIR_NEAR ? AIR_NAV : row - 1; }
static void air_row(int i, char *a, char *b)
{
	if (i == AIR_NEAR) { put_s(a, "Near VOR"); int n = vordb_count(); if (n) put_u(b, (uint32_t)n, 1, ' '); else put_s(b, "no list"); return; }
	put_s(a, air_ch[air_of(i)].name); put_freq(b, air_ch[air_of(i)].hz, 3);
}
static void air_draw(void)
{
	static const char *const f[] = { "1.7k", "2.5k", "3.0k", "Auto" };
	char hint[48], *p = put_s(hint, "#:");
	p = put_s(p, !air_com(air_ch[air_of(lst_i)].hz) ? "25k fix" : air_833 ? "8.33k" : "25k"); p = put_s(p, "  *:"); p = put_s(p, f[air_flt & 3]); put_s(p, "  OK:AIR");
	list_draw("Air band", hint);
}
// EA7JRS (Manuel, 2026-12-22): tune the selected air-band frequency and enter aviation mode on the home screen. Opening
// the app lands here directly (the sea-walkie "cockpit" view); the category list is a sub-screen reached with OK.
static void air_enter(uint32_t hz, const char *name)
{
	vfo_clean();
	settings[SET_MODE].v = 10; *slot(SET_MODE) = 10;		// AM
	radio_set_dmr(10, settings[SET_CC].v, settings[SET_TS].v + 1, TG_OF(settings[SET_TG].v));
	settings[SET_AMFLT].v = air_flt; *slot(SET_AMFLT) = air_flt; settings_apply(SET_AMFLT);
	settings[SET_STEP].v = air_step833(hz) ? 5 : 4; *slot(SET_STEP) = settings[SET_STEP].v; settings_apply(SET_STEP);
	settings_dirty();
	radio_vfo(hz);
	// EA7JRS: aviation mode -- keep 121.5 MHz guarded on VFO B, unless this very frequency already is 121.5
	radio_air_guard(121500000u, hz != 121500000u);
	air_mode = 1; air_exit_ask = 0;
	screen = S_HOME; home_draw();
	char t[48], *p = put_s(t, name);
	if (hz != 121500000u && hz >= 118000000u) p = put_s(p, "  B:121.5");	// (on a VOR / ILS the guard waits, radio.c)
	put_s(p, "   OK: list");		// EA7JRS: OK on the home opens the category list
	toast(t);
}
static void air_list_open(int row)		// EA7JRS: the air-band category list (OK in aviation mode, or a fresh pick)
{
	if (!air_user) air_833 = (uint8_t)air_default833();
	list_set(NAIR + 1, row >= 0 ? row : air_sel < AIR_NEAR ? air_sel : air_sel + 1, air_row);	// (-1: the one in use) lst_small = 1;
	screen = S_APP; app_id = A_AIR;
	air_draw();
}
static void air_open(void) { if (!air_user) air_833 = (uint8_t)air_default833(); air_enter(air_ch[air_sel].hz, air_ch[air_sel].name); }	// EA7JRS: straight into aviation mode
static void air_key(int k)
{
	if (list_key(k) || k == K_UP || k == K_DOWN) { air_draw(); return; }	// (the hint shows the row's step)
	if (k == K_HASH) { air_833 ^= 1; air_user = 1; air_draw(); return; }
	if (k == K_STAR || k == K_P1 || k == K_P2) { air_flt = (uint8_t)((air_flt + 1) & 3); air_draw(); return; }	// the AM filter (Width does nothing in AM)
	if (k != K_OK) return;
	if (lst_i == AIR_NEAR) { open_app(A_VOR); return; }
	air_sel = air_of(lst_i);			// (only now: Back leaves what is on the air as it was)
	air_enter(air_ch[air_sel].hz, air_ch[air_sel].name);
}
// ---- the VORs near (EA7JRS): the list from the web installer, nearest first; OK tunes. The order is kept in the
// sector buffer the cable and the channel writes use: filled again on each opening, and a number out of the list is no row
extern uint8_t port_sect[4096];
static int near_pos(int32_t *la, int32_t *lo)	// where we are: the GPS, the last place known, or the one typed in APRS setup
{
	if (gps.fix) { *la = gps.lat_e5; *lo = gps.lon_e5; return 1; }
	if (saved.last_lat != 0x7FFFFFFF) { *la = saved.last_lat; *lo = saved.last_lon; return 1; }
	aprs_my_pos(la, lo); return *la || *lo;
}
static char *near_where(char *p, const vor_t *v)	// "106.3 km   020 N": from here to the station, true
{
	static const char c8[8][3] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
	int32_t la, lo;
	if (!near_pos(&la, &lo)) { *p = 0; return p; }
	p = put_dist10(p, geo_metres_e5(la, lo, v->lat_e5, v->lon_e5) / 100u); p = put_s(p, "   ");
	int d = geo_bearing_e5(la, lo, v->lat_e5, v->lon_e5);
	p = put_u(p, (uint32_t)d, 3, '0'); *p++ = ' '; return put_s(p, c8[((d + 22) % 360) / 45]);
}
static void near_row(int i, char *a, char *b)
{
	vor_t v; if (!vordb_get(vordb_near_i(port_sect, i), &v)) return;
	a = put_s(a, v.ident); a = put_s(a, "   "); put_s(a, v.name); put_freq(b, v.hz, 3);
}
static void near_line2(int i, int x, int y, color_t bg)	// under it, small: the distance and the bearing
{
	vor_t v; char t[32]; if (!vordb_get(vordb_near_i(port_sect, i), &v)) return;
	(void)x; near_where(t, &v);
	gfx_text(&f_tiny, 20, y + 4, t, i == lst_i ? C_SELTX : C_DIM, bg);
}
static void near_draw(void)
{
	list_draw("Near VOR", lst_n ? "OK: tune   Back: list" : "");
	if (!lst_n) empty_card(IC_PLANE, C_CYAN, "No VOR list", "Load it with the web installer");
}
static __attribute__((noinline)) void near_open(void)	// (apart: its stack is not app_draw's, which carries the deepest one)
{
	int32_t la = 0, lo = 0; int pos = near_pos(&la, &lo);
	list_set(vordb_near(pos, la, lo, port_sect, VORDB_NEAR), 0, near_row);
	lst_small = 1; lst_icon = near_line2; lst_icon_w = 0;
	near_draw();
}
static void near_key(int k)
{
	if (list_key(k)) { near_draw(); return; }
	vor_t v;
	if (k != K_OK || !lst_n || !vordb_get(vordb_near_i(port_sect, lst_i), &v)) return;
	air_sel = AIR_NAV; air_enter(v.hz, v.name);
}
// The VOR whose ident was confirmed, looked for once for each ident and frequency: 1 found (in o), 0 not in the list, -1 no list
static int near_heard(vor_t *o)
{
	static uint16_t key, at;	// (at: its number + 1; 0 not in the list)
	const uint8_t *d = (const uint8_t *)an_heard.cw_ident;
	uint16_t k = (uint16_t)(rv.hz / 50000u); for (int i = 0; d[i]; i++) k = (uint16_t)(k * 31u + d[i]);
	if (!vordb_count()) { key = 0; return -1; }
	if (k != key) { int32_t la = 0, lo = 0; int pos = near_pos(&la, &lo); at = (uint16_t)(vordb_find(rv.hz, an_heard.cw_ident, pos, la, lo) + 1); key = k; }
	return at && vordb_get(at - 1, o);
}
// EA7JRS: Back in the category list returns to the aviation home (exit is from the home, with confirm)
static int air_list_back(void) { if (air_in_mode()) { screen = S_HOME; home_draw(); return 1; } return 0; }
// EA7JRS (Manuel, 2026-12-22): aviation mode is the air-band "cockpit" view on the home screen -- the big frequency and
// the real VFO S-meter, with 121.5 MHz guarded on VFO B. An AVIATION badge shows it, and Back asks to confirm before
// dropping the emergency guard (so a stray Back does not leave the pilot off guard).
int air_in_mode(void) { return air_mode && (rf_is_air(rv.hz) || air_uhf_band(rv.hz)); }	// EA7JRS 2.1.50: and the UHF military air band (243)
// EA7JRS (Manuel): * on the aviation cockpit home selects the 8.33 / 25 kHz step (not A/B). The step only changes where
// the band allows 8.33 (the COM band; NAV VOR/ILS stays 25 kHz), as air_step833 decides from the frequency in use.
void air_cockpit_star(void)
{
	if (!air_com(rv.hz)) { toast(air_uhf_band(rv.hz) ? "UHF: 25 kHz only" : "NAV band: 25 kHz only"); return; }
	air_833 ^= 1; air_user = 1;
	settings[SET_STEP].v = (uint8_t)(air_step833(rv.hz) ? 5 : 4); *slot(SET_STEP) = settings[SET_STEP].v; settings_apply(SET_STEP);
	settings_dirty();
	toast(air_833 ? "Step 8.33 kHz" : "Step 25 kHz");
	home_live();
}
// EA7JRS 2.1.50: a channel name typed on the home (air_name_to_hz gave its kind): in aviation mode the step follows it, as
// in an aircraft's radio -- a 25 kHz name (132.000) the 25 kHz step and filter, an 8.33 one (132.005, .010, .015) 8.33
static void air_typed(int kind)
{
	if (!air_mode || !kind) return;
	air_833 = (uint8_t)(kind == 2); air_user = 1;
	settings[SET_STEP].v = (uint8_t)(air_step833(rv.hz) ? 5 : 4); *slot(SET_STEP) = settings[SET_STEP].v; settings_apply(SET_STEP);
	settings_dirty();
}
void air_cancel_exit(void) { air_exit_ask = 0; }	// any other home key cancels a pending aviation exit
int air_home_back(void)		// 1: handled (asked, or left aviation mode); 0: not in aviation mode
{
	if (!air_in_mode()) { air_mode = 0; return 0; }
	if (!air_exit_ask) { air_exit_ask = 1; toast("Leave aviation mode?\nPress BACK again to exit"); return 1; }
	air_exit_ask = 0;
	air_mode = 0;
	radio_dual_clear();	// EA7JRS: stop the 121.5 MHz guard AND clear VFO B (its guard data must not linger)
	home_draw();		// EA7JRS: a full redraw -- clear the cockpit's cards / meter / footer, not just the live parts
	return 1;
}

// EA7JRS (Manuel, approved mockup docs/aprsplus/img/air_home_approved.jpg): the dedicated aviation "cockpit" home --
// the band/role on top, the big AM frequency, the step + AM filter, the native S-meter, and the 121.5 MHz guard on
// VFO B. full=1 also draws the footer; the S-meter refreshes on its own each tick (home_meter routes to AIR_MY).
#define NAV_CARD_H 108
void air_cockpit(int full)
{
	const int cx = CARD_X + CARD_W / 2;
	// EA7JRS 2.1.50: what the tuned frequency is for (air_names.h), and its channel name: 132.010, not 132.008
	const char *role = air_role(rv.hz);
	char top[32], *tp = put_s(top, "AM "); put_s(tp, role[0] ? role : air_ch[air_sel].name);
	char fr[16]; put_freq(fr, air_chan_name(rv.hz, settings[SET_STEP].v == 5), 3);	// e.g. "118.000"
	static const char *const flt[] = { "1.7k", "2.5k", "3.0k", "Auto" };
	// EA7JRS: * is the step here, not the filter; the step shown is the one the VFO really has
	char sf[40], *sp = put_s(sf, settings[SET_STEP].v == 5 ? "*:8.33k" : "*:25k"); sp = put_s(sp, "   "); sp = put_s(sp, flt[air_flt & 3]); put_s(sp, " filter");
	int fw = gfx_text_w(&f_freq, fr), fx = cx - fw / 2, mx = CARD_X + CARD_W - 8 - gfx_text_w(&f_small, "MHz") - 4 - fw;
	if (fx > mx) fx = mx;		// EA7JRS 2.1.50: wide digits (243.000) kept inside the card with their "MHz"
	gfx_item_t a[4] = {
		{ &f_small, 16, HOME_Y + 10, C_DIM, top },
		{ &f_freq,  (int16_t)fx, HOME_Y + 28, C_CYAN, fr },
		{ &f_small, (int16_t)(fx + fw + 4), HOME_Y + 48, C_DIM, "MHz" },
		{ &f_small, 18, HOME_Y + 78, C_DIM, sf },
	};
	gfx_text_round(CARD_X, HOME_Y, CARD_W, 142, 16, C_CARD, C_BG, a, 4);
	{ int sv = home_full; home_full = 1; home_meter_at(AIR_MY, C_CARD); home_full = sv; }	// the native S-meter, inside the card, with its scale
	if (rv.hz >= 108000000u && rv.hz <= 117975000u) {	// EA7JRS: VOR / ILS -- the 1020 Hz Morse ident panel (the decoder is centred on 1020 Hz, radio.c)
		int idok = an_heard.cw_ident[0] != 0;	// heard more than once
		const char *cw = an_heard.cw; int cn = (int)strlen(cw);
		while (cn && gfx_text_w(&f_med, cw) > CARD_W - 32) { cw++; cn--; }	// the newest that fits
		const char *id = idok ? an_heard.cw_ident : cn ? "" : "Listening";
		const font_t *f = idok ? &f_big : &f_med;
		vor_t v; int hit = idok ? near_heard(&v) : -1;		// what the VOR list says of it
		char wh[32]; if (hit > 0) { near_where(wh, &v); cw = wh; }
		const char *nm = hit > 0 ? v.name : hit == 0 ? "not in the list" : "";
		gfx_item_t b[4] = {
			{ &f_small, 18, 190, rv.rx ? C_GREEN : C_DIM, idok ? "VOR/ILS  ident confirmed" : (rv.rx ? "VOR/ILS  1020 Hz ident" : "VOR/ILS  AM NAV") },
			{ f, (int16_t)(cx - gfx_text_w(f, id) / 2), (int16_t)(hit >= 0 ? 208 : 217), idok ? C_GREEN : C_TEXT, id },
			{ &f_med, (int16_t)(hit > 0 ? cx - gfx_text_w(&f_med, cw) / 2 : 18), (int16_t)(hit >= 0 ? 260 : 258), C_CYAN, cw },
			{ &f_small, (int16_t)(cx - gfx_text_w(&f_small, nm) / 2), 238, hit > 0 ? C_TEXT : C_DIM, nm },
		};
		gfx_text_round(CARD_X, 180, CARD_W, NAV_CARD_H, 14, C_CARD, C_BG, b, 4);
		if (full) gfx_text_c(&f_tiny, cx, 300, "UP/DN step 8.33/25k   BACK: exit", C_DIM, C_BG);
		return;
	}
	gfx_fill(CARD_X, 180 + 62, CARD_W, NAV_CARD_H - 62, C_BG);	// (the taller NAV card's foot, when the knob leaves the NAV band)
	// the 121.5 MHz emergency guard on VFO B
	if (air_ch[air_sel].hz != 121500000u) {
		gfx_item_t b[3] = {
			{ &f_small, 18, 188, C_GREEN, "VFO B GUARD" },
			{ &f_med,   18, 207, C_CYAN, "121.500" },
			{ &f_tiny,  18, 230, C_DIM, "Emergency AM watched in turn" },
		};
		gfx_text_round(CARD_X, 180, CARD_W, 62, 14, C_CARD, C_BG, b, 3);
	} else if (full) gfx_fill(CARD_X, 180, CARD_W, 62, C_BG);
	if (full) gfx_text_c(&f_tiny, cx, 300, "UP/DN step 8.33/25k   BACK: exit", C_DIM, C_BG);
}
