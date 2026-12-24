// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: Marine VHF channels by group (INT, USA, CAN) on VFO A with a watch on VFO B (CH 16, DSC Ch 70,
// EPIRB 406 MHz, AIS/SART, or 16 and 09 in turn: tri-watch), favourites and their scan. Included by ui.c.

// EA7JRS: the channels by group, as marine radios have them (ITU-R RR Appendix 18 and M.1084; the USA and Canada
// groups as Icom's IC-M94D lists them). A channel: its number, 1xxx the ship's frequency used simplex, 2xxx the coast
// station's frequency, heard only; M_LO: 1 W only in this group; M_RX: receive only. 3076 is the UK's M2 (161.425
// simplex), 1037 its M1 (157.850); 4008..4010 the weather channels 8 to 10 (1 to 7 are in the Weather app)
#define M_LO 0x8000u
#define M_RX 0x4000u
static const uint16_t mar_int[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 | M_LO, 16, 17 | M_LO, 18, 19, 1019, 2019, 20, 1020, 2020,
	21, 22, 23, 24, 25, 26, 27, 28, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70 | M_RX, 71, 72, 73, 74, 75 | M_LO, 76 | M_LO, 77, 78, 1078, 2078,
	79, 1079, 2079, 80, 81, 82, 83, 84, 85, 86, 87, 88, 1037, 3076 };
static const uint16_t mar_usa[] = { 1001, 1005, 6, 1007, 8, 9, 10, 11, 12, 13 | M_LO, 14, 15 | M_RX, 16, 17 | M_LO, 1018, 1019, 20, 1020, 1021, 1022,
	1023, 24, 25, 26, 27, 28, 1063, 1065, 1066, 67 | M_LO, 68, 69, 70 | M_RX, 71, 72, 73, 74, 77 | M_LO, 1078, 1079, 1080, 1081, 1082, 1083, 84, 85, 86,
	87, 88, 4008, 4009, 4010 };
static const uint16_t mar_can[] = { 1, 2, 3, 1004, 1005, 6, 1007, 8, 9, 10, 11, 12, 13 | M_LO, 14, 15 | M_LO, 16, 17 | M_LO, 1018, 1019, 20 | M_LO, 1021,
	2021, 1022, 23, 2023, 24, 25, 2025, 26, 27, 28, 2028, 60, 1061, 1062, 1063, 64, 1064, 1065 | M_LO, 1066 | M_LO, 67, 68, 69, 70 | M_RX, 71, 72, 73, 74,
	75 | M_LO, 76 | M_LO, 77 | M_LO, 1078, 1079, 1080, 1081, 1082, 1083, 2083, 84, 85, 86, 87, 88, 4008, 4009, 4010 };
static const struct { const char *name; const uint16_t *ch; uint8_t n; } mar_grp[3] = {
	{ "INT", mar_int, sizeof mar_int / 2 }, { "USA", mar_usa, sizeof mar_usa / 2 }, { "CAN", mar_can, sizeof mar_can / 2 } };
static uint8_t mar_g = 0xFF;	// the group in use (0xFF: not chosen yet)
static uint8_t mar_auto = 1;	// EA7JRS: still picking the group from GPS / region on each open (0 once the user chose with 0)
static int mar_sel;
// EA7JRS: approximate US/Canada border latitude (1e-5 deg) at a longitude, by segments: 49 N across the west, lower
// through the Great Lakes, the 45th parallel up the St Lawrence, and the Maritimes. Canada is north of it.
static int32_t mar_us_ca_lat(int32_t lo)
{
	if (lo < -12300000) return 4830000;	// Pacific coast / Vancouver Island
	if (lo < -9500000)  return 4900000;	// the Prairies: 49 N
	if (lo < -8400000)  return 4750000;	// Lake Superior
	if (lo < -8200000)  return 4600000;	// Sault / north Huron
	if (lo < -7900000)  return 4330000;	// Huron-Erie-Ontario (Toronto north = Canada)
	if (lo < -7400000)  return 4340000;	// Lake Ontario / Niagara
	if (lo < -6700000)  return 4500000;	// St Lawrence / 45th parallel (Montreal = Canada)
	return 4300000;				// Maritimes / Newfoundland
}
// EA7JRS: approximate US/Mexico border latitude; US waters are north of it, Mexico (International) south
static int32_t mar_us_mx_lat(int32_t lo)
{
	if (lo >= -11700000 && lo < -10600000) return 3230000;	// California / Arizona border
	if (lo >= -10600000 && lo < -9400000)  return 2800000;	// Texas border
	return 2400000;						// Gulf / Florida / Atlantic: down to the Keys
}
// EA7JRS: the marine group from the GPS position (US / Canadian waters -> USA / CAN, elsewhere INT); with no fix, from
// the region (USA in IARU Region 2, else INT). Near the Detroit-Windsor corridor and the Alaska panhandle it is only a
// guess, so the user can still set the group by hand with the 0 key.
static int mar_group_for(void)
{
	if (gps.fix) {
		int32_t la = gps.lat_e5, lo = gps.lon_e5;
		if (lo < -14100000 && la >= 5100000) return 1;		// mainland / western Alaska
		if (lo < -13000000 && la >= 5500000) return 1;		// the Alaska panhandle (north of ~55 N)
		if (lo >= -16100000 && lo <= -15400000 && la >= 1800000 && la <= 2300000) return 1;	// Hawaii
		if (lo >= -14100000 && lo <= -5200000) {		// North America
			if (la >= mar_us_ca_lat(lo)) return 2;		// Canada
			if (la >= mar_us_mx_lat(lo)) return 1;		// USA
		}
		return 0;						// Mexico, the Caribbean, anywhere else: International
	}
	return ui_region() == 2 ? 1 : 0;				// no fix: by the region
}
static uint8_t mar_b_mode;	// VFO B watch: 0 CH 16, 1 DSC 70, 2 EPIRB 406, 3 AIS/SART, 4 tri-watch (16 and 09 in turn)
static uint8_t mar_exit_ask;	// EA7JRS: Back pressed once in maritime mode, waiting for a second Back to confirm the exit
static uint8_t mar_lock[2];	// 1 = rotary Up/Down steps by marine channel on side A (0) / B (1)
static uint8_t mar_scan;	// the favourites are being scanned on side A (channel 16 watched on B)
static uint32_t mar_scan_ms;

static const struct { const char *name; uint32_t hz; } mar_b_opts[5] = {
	{ "CH 16",     156800000u },
	{ "DSC 70",    156525000u },
	{ "EPIRB 406", 406031000u },
	{ "AIS/SART",  161975000u },
	{ "TRI 16+09", 156800000u },
};
static int mar_n(void) { if (mar_g > 2) mar_g = (uint8_t)mar_group_for(); return mar_grp[mar_g].n; }	// EA7JRS: INT / USA / CAN by GPS or region
static uint16_t mar_code(int i) { int n = mar_n(); return mar_grp[mar_g].ch[i >= 0 && i < n ? i : 0]; }
static uint32_t mar_ship(int base) { return base == 37 ? 157850000u : dsc_ch_hz(1000 + base); }
static uint32_t mar_rx_of(uint16_t c)
{
	static const uint32_t wx[3] = { 161650000u, 161775000u, 163275000u };
	int n = c & 0xFFF;
	if (n >= 4008) return wx[(n - 4008) % 3];
	if (n == 3076) return 161425000u;
	if (n >= 2000) return mar_ship(n - 2000) + 4600000u;
	return n >= 1000 ? mar_ship(n - 1000) : dsc_ch_hz(n);
}
static uint32_t mar_tx_of(uint16_t c)	// where a ship sends on it (0: receive only)
{
	int n = c & 0xFFF;
	if ((c & M_RX) || n >= 4008 || (n >= 2000 && n < 3000)) return 0;
	return n == 3076 ? 161425000u : mar_ship(n % 1000);
}
static int mar_idx_of_hz(uint32_t hz)
{
	int n = mar_n();
	if (mar_sel < n && mar_rx_of(mar_code(mar_sel)) == hz) return mar_sel;	// (20 and 2020 are heard on one frequency: the one chosen)
	for (int i = 0; i < n; i++) if (mar_rx_of(mar_code(i)) == hz) return i;
	return -1;
}
static char *mar_put_ch(char *p, uint16_t c)	// "CH 16", "CH 1019", "M1", "WX 8"
{
	int n = c & 0xFFF;
	if (n == 1037 || n == 3076) { *p++ = 'M'; *p++ = n == 1037 ? '1' : '2'; *p = 0; return p; }
	if (n >= 4008) { p = put_s(p, "WX "); return put_u(p, (uint32_t)(n - 4000), 1, ' '); }
	p = put_s(p, "CH "); return put_u(p, (uint32_t)n, 2, '0');
}
static const char *mar_role(int ch)	// what the channel is for (Appendix 18's notes; 09: marinas in Spain and much of Europe)
{
	switch (ch) {
	case 6:  return "Safety";
	case 8:  return "Ship-Ship";
	case 9:  return "Call";
	case 10: return "SAR";
	case 11: case 12: case 14: return "Port";
	case 13: return "Bridge";
	case 15: case 17: return "On board";
	case 16: return "Distress";
	case 67: return "Safety";
	case 70: return "DSC";
	case 72: return "Ship-Ship";
	case 73: return "SAR";
	case 75: case 76: return "Guard 1W";
	case 77: return "Ship-Ship";
	}
	return 0;
}
// a channel marked as a favourite: a bit a channel number (its 1xxx and 2xxx forms with it), kept in the fork's record
static int mar_fav(uint16_t c) { int b = (c & 0xFFF) % 100; return b >= 1 && b <= 88 && (xplus()[XP_MARFAV + (b >> 3)] >> (b & 7) & 1); }
static void mar_tune(int i, int b_too)	// channel i of the group on side A (and the watch on B)
{
	uint16_t c = mar_code(i); uint32_t rx = mar_rx_of(c), tx = mar_tx_of(c);
	mar_sel = i;
	if (b_too) radio_marine_vfo(rx, tx, (c & M_LO) != 0, mar_b_opts[mar_b_mode].hz, mar_b_mode == 4 ? 156450000u : 0, rx != mar_b_opts[mar_b_mode].hz);
	else radio_marine_ch(rx, tx, (c & M_LO) != 0);
}
// Friendly Marine label for VFO A / VFO B on the home screen (CH 01..CH 88, CH 70 DSC, EPIRB 406, AIS/SART)
static int marine_hz_label(uint32_t hz, char *out)
{
	if (hz >= 406020000u && hz <= 406045000u) { put_s(out, "EPIRB 406"); return 1; }
	if (hz == 161975000u) { put_s(out, "AIS-1 SART"); return 1; }
	if (hz == 162025000u) { put_s(out, "AIS-2 SART"); return 1; }
	int idx = mar_idx_of_hz(hz);
	if (idx < 0) {
		int cb = radio_cb_channel(hz);		// EA7JRS: 11 m CB channel label, e.g. "CB 19 RX" (receive only)
		if (cb) { char *p = put_s(out, "CB "); p = put_u(p, (uint32_t)cb, 1, ' '); put_s(p, cb == 9 ? " EMERG" : " RX"); return 1; }	// CH 9 (27.065) = national distress channel (CNAF UN-3)
		int bt = radio_cb_boat(hz);		// EA7JRS: small-boat 27 MHz safety channel (CNAF UN-5), receive only
		if (bt) { char *p = put_s(out, "BOAT "); p = put_u(p, (uint32_t)bt, 1, ' '); put_s(p, " RX"); return 1; }
		int pm = radio_pmr_channel(hz);		// EA7JRS: PMR446 channel
		if (pm) { char *p = put_s(out, "PMR "); put_u(p, (uint32_t)pm, 1, ' '); return 1; }
		int fr = radio_frs_channel(hz);		// EA7JRS: FRS / GMRS share the 22 channels
		if (fr) { char *p = put_s(out, "CH "); put_u(p, (uint32_t)fr, 1, ' '); return 1; }
		return 0;
	}
	uint16_t c = mar_code(idx); int ch = c & 0xFFF;
	char *p = mar_put_ch(out, c);
	if (ch == 70) put_s(p, " DSC");
	else if (ch == 16) put_s(p, " DISTR");
	else if (!mar_tx_of(c)) put_s(p, " RX");
	return 1;
}
static void marvfo_row(int i, char *a, char *b)
{
	uint16_t c = mar_code(i); int ch = c & 0xFFF;
	char *p = mar_put_ch(a, c);
	const char *r = ch < 100 ? mar_role(ch) : ch >= 2000 && ch < 3000 ? "RX only" : ch == 1037 || ch == 3076 ? "Marina UK" : 0;
	if (!r && (c & M_RX)) r = "RX only";
	if (!r && (c & M_LO)) r = "1W";
	if (mar_fav(c)) p = put_s(p, " *");
	if (r) { p = put_s(p, " "); put_s(p, r); }
	put_freq(b, mar_rx_of(c), 3);
}
static void marvfo_draw(void)
{
	char hint[56], *p = put_s(hint, "0:"); p = put_s(p, mar_grp[mar_g > 2 ? 0 : mar_g].name);
	p = put_s(p, " *:"); p = put_s(p, mar_b_opts[mar_b_mode].name);
	put_s(p, radio_marine_low(-1) ? " #:1W 5:fav 9:scan" : " #:5W 5:fav 9:scan");	// (# Low 1 W / 5 W; 5 favourite; 9 scan them; 0 the group)
	list_draw("Marine CH", hint);
}
static void marvfo_apply(void);		// EA7JRS: enter the maritime mode (defined below)
// EA7JRS (Manuel, 2026-12-22): the channel list is now a sub-screen of the maritime mode -- reached with OK on the
// sea-walkie home, or as a fresh pick. Back in the list returns to the home (exit is from the home).
static void marvfo_list_open(void)
{
	if (mar_auto) mar_g = (uint8_t)mar_group_for();
	list_set(mar_n(), mar_sel, marvfo_row);
	lst_small = 1;
	screen = S_APP; app_id = A_MARVFO;
	marvfo_draw();
}
static void marvfo_open(void)		// EA7JRS: open straight into the maritime (sea-walkie) mode, not the list
{
	mar_exit_ask = 0;		// EA7JRS: a fresh entry, no pending exit
	if (mar_auto) mar_g = (uint8_t)mar_group_for();		// EA7JRS: re-pick INT / USA / CAN from the current GPS / region until the user chooses one
	int cur = mar_idx_of_hz(rv.hz);
	if (cur >= 0) mar_sel = cur;
	else if (mar_sel >= mar_n() || !mar_sel) { mar_sel = 0; for (int i = 0; i < mar_n(); i++) if ((mar_code(i) & 0xFFF) == 16) mar_sel = i; }	// (channel 16 to start)
	marvfo_apply();
}
static void marvfo_apply(void)
{
	settings[SET_MODE].v = 0; *slot(SET_MODE) = 0;
	mar_tune(mar_sel, 1);
	mar_lock[0] = 1;
	mar_lock[1] = (uint8_t)(mar_b_mode == 0 || mar_b_mode == 1);
	screen = S_HOME;
	home_draw();
	char t[48], *p = put_s(t, "A:"); p = mar_put_ch(p, mar_code(mar_sel));
	p = put_s(p, "  B:"); p = put_s(p, mar_b_opts[mar_b_mode].name);
	put_s(p, "   OK: list");		// EA7JRS: OK on the home opens the channel list
	toast(t);
}
// EA7JRS (Manuel, 2026-12-21): the home screen is the maritime "sea walkie" view while a marine channel is locked --
// the big channel and the real VFO S-meter, the CH 16 / DSC / EPIRB watch on VFO B, Up/Down stepping the marine
// channels. A MARITIME badge shows it, and Back asks to confirm before dropping the distress watch.
int mar_in_mode(void) { return mar_lock[0] || mar_lock[1]; }
// EA7JRS (Manuel): * on the sea-walkie home cycles the VFO B watch (CH 16 / DSC 70 / EPIRB 406 / AIS / tri-watch), as
// the footer says ("* watch") -- not A/B. It re-tunes with the new watch on side B and redraws the cockpit.
void mar_cockpit_star(void)
{
	mar_b_mode = (uint8_t)((mar_b_mode + 1) % 5);
	mar_lock[1] = (uint8_t)(mar_b_mode == 0 || mar_b_mode == 1);
	mar_tune(mar_sel, 1);
	home_draw();
	char t[32], *p = put_s(t, "Watch: "); put_s(p, mar_b_opts[mar_b_mode].name);
	toast(t);
}
// EA7JRS: on a numbered marine channel, the big "CH nn" the maritime home layout shows in place of the frequency (the
// channel number in the frequency font, cyan), with its role (Distress, Call, Safety...) as the small line. M1/M2/WX
// keep the normal layout (0).
int mar_home_label(char *num, const char **role)
{
	if (!mar_in_mode() || !radio_is_vfo()) return 0;
	int i = mar_idx_of_hz(rv.hz);
	if (i < 0) return 0;
	int n = mar_code(i) & 0xFFF;
	if (n == 1037 || n == 3076 || n >= 4008) return 0;	// M1 / M2 / WX: no big channel number
	put_u(num, (uint32_t)n, 2, '0');
	*role = mar_role(n % 1000);
	return 1;
}
void mar_cancel_exit(void) { mar_exit_ask = 0; }	// any other home key cancels a pending maritime exit
int mar_home_back(void)		// 1: handled (asked, or left maritime mode); 0: not in maritime mode
{
	if (!mar_in_mode()) return 0;
	if (!mar_exit_ask) { mar_exit_ask = 1; toast("Leave maritime mode?\nPress BACK again to exit"); return 1; }
	mar_exit_ask = 0;
	mar_lock[0] = mar_lock[1] = 0;
	radio_dual_clear();		// EA7JRS: stop the CH 16 / DSC / EPIRB watch AND clear VFO B (its watch data must not linger)
	home_draw();			// EA7JRS: a full redraw -- clear the cockpit's cards / meter / footer, not just the live parts
	return 1;
}
static int marine_step(int dir)
{
	if (rv.dual == 2) return 0;	// do not step or unlock while dual watch is peeking the other side
	int side = side_b_now() ? 1 : 0;
	if (!mar_lock[side]) return 0;
	if (!radio_is_vfo()) { mar_lock[side] = 0; return 0; }
	int cur = mar_idx_of_hz(rv.hz), n = mar_n();
	if (cur < 0) { mar_lock[side] = 0; return 0; }
	mar_scan = 0;
	mar_tune((cur + (dir > 0 ? 1 : n - 1)) % n, 0);
	home_live();
	return 1;
}
// The favourites scanned on side A, with the watch on B going on (channel 16: a priority scan): on to the next one
// every 300 ms while nothing is heard, 3 s after a signal goes. Any key on the home screen stops it (ui_key)
static void marine_tick(uint32_t ms)
{
	if (!mar_scan) return;
	if (screen != S_HOME || !radio_is_vfo() || side_b_now() || !mar_lock[0] || rv.tx) { mar_scan = 0; return; }
	if (rv.dual == 2 || radio_on_b()) return;		// (B is being looked at, or heard)
	if (rf.open) { mar_scan_ms = 3000; return; }
	if (mar_scan_ms > ms) { mar_scan_ms -= ms; return; }
	mar_scan_ms = 300;
	int n = mar_n(), cur = mar_idx_of_hz(rv.hz);
	for (int k = 1; k <= n; k++) { int i = (cur + k) % n; if (mar_fav(mar_code(i)) && mar_tx_of(mar_code(i)) != 156525000u) { mar_tune(i, 0); home_live(); return; } }
	mar_scan = 0;
}
// EA7JRS (Manuel, 2026-12-21): maritime mode is a focused "sea walkie" -- Back asks to confirm before leaving, so the
// distress watch (CH 16 / DSC / EPIRB on VFO B) is not dropped by accident. Any other marine key cancels the pending exit.
static int marvfo_back(void)		// EA7JRS: Back in the channel list returns to the maritime home (exit is from the home)
{
	if (mar_in_mode()) { screen = S_HOME; home_live(); return 1; }
	return 0;
}
static void marvfo_key(int k)
{
	mar_exit_ask = 0;		// any marine key cancels a pending exit
	if (list_key(k)) { mar_sel = lst_i; marvfo_draw(); return; }
	mar_sel = lst_i;
	if (k == K_HASH) { radio_marine_low(!radio_marine_low(-1)); marvfo_draw(); return; }	// EA7JRS: Low 1 W / 5 W
	if (k == K_P1 || k == K_P2 || k == K_STAR) {
		mar_b_mode = (uint8_t)((mar_b_mode + ((k == K_P1 || k == K_STAR) ? 4 : 1)) % 5);
		marvfo_draw();
		return;
	}
	if (k == K_0) {		// the group: INT, USA, CAN; on the channel of the same number, or 16
		int was = mar_code(mar_sel) & 0xFFF, at = -1, c16 = 0;
		mar_auto = 0;		// EA7JRS: a hand-picked group sticks (no more GPS / region auto-select)
		if (mar_g > 2) mar_g = (uint8_t)mar_group_for();	// (settle the current one before stepping)
		mar_g = (uint8_t)((mar_g + 1) % 3);
		for (int i = 0; i < mar_n(); i++) { int c = mar_code(i) & 0xFFF; if (c == was) at = i; if (c == 16) c16 = i; }
		list_set(mar_n(), at >= 0 ? at : c16, marvfo_row); lst_small = 1; mar_sel = lst_i;
		marvfo_draw(); return;
	}
	if (k == K_5) {		// a favourite, or not
		int b = (mar_code(mar_sel) & 0xFFF) % 100;
		if (b >= 1 && b <= 88) { xplus()[XP_MARFAV + (b >> 3)] ^= (uint8_t)(1u << (b & 7)); xplus_later(); }
		marvfo_draw(); return;
	}
	if (k == K_9) {		// scan the favourites, channel 16 watched
		int any = 0; for (int i = 0; i < mar_n(); i++) any |= mar_fav(mar_code(i));
		if (!any) { toast("No favourites: 5 marks one"); return; }
		if (mar_b_mode != 0 && mar_b_mode != 4) mar_b_mode = 0;
		marvfo_apply(); mar_scan = 1; mar_scan_ms = 300; toast("Favourites scan, CH 16 watched");
		return;
	}
	if (k == K_OK) marvfo_apply();
}

// EA7JRS (Manuel, approved mockup docs/aprsplus/img/marine_home_approved.jpg): the dedicated maritime "sea-walkie" home
// -- group + VFO and power on top, the big centred CH with its role and frequency, the DSC/EPIRB watch on VFO B, the
// native S-meter below and the key hints. full=1 also draws the footer; the S-meter refreshes on its own each tick.
void mar_cockpit(int full)
{
	int cur = mar_idx_of_hz(rv.hz);
	if (cur < 0) cur = mar_sel;
	if (mar_g > 2) mar_g = (uint8_t)mar_group_for();
	const int cx = CARD_X + CARD_W / 2;
	// top row: group + the VFO in use, and the power
	char top[32], *tp = put_s(top, mar_grp[mar_g].name); tp = put_s(tp, "   VFO "); *tp++ = (char)(side_b_now() ? 'B' : 'A'); *tp = 0;
	const char *pw = radio_marine_low(-1) ? "1 W" : "5 W";
	// the big channel and its role
	char big[16], num[8]; const char *role = 0;
	if (mar_home_label(num, &role)) { char *bp = put_s(big, "CH "); put_s(bp, num); }
	else { mar_put_ch(big, mar_code(cur)); role = 0; }
	char fr[24]; char *fp = put_freq(fr, rv.hz, 4); put_s(fp, "   MHz");
	gfx_item_t a[5] = {
		{ &f_small, 16, HOME_Y + 10, C_DIM, top },
		{ &f_small, (int16_t)(CARD_X + CARD_W - 8 - gfx_text_w(&f_small, pw)), HOME_Y + 10, C_ORANGE, pw },
		{ &f_big,   (int16_t)(cx - gfx_text_w(&f_big, big) / 2),  HOME_Y + 40, C_CYAN, big },
		{ &f_med,   (int16_t)(cx - gfx_text_w(&f_med, role ? role : "") / 2), HOME_Y + 82, C_TEXT, role ? role : "" },
		{ &f_small, (int16_t)(cx - gfx_text_w(&f_small, fr) / 2), HOME_Y + 110, C_DIM, fr },
	};
	gfx_text_round(CARD_X, HOME_Y, CARD_W, 134, 16, C_CARD, C_BG, a, 5);
	// the distress watch on VFO B
	const char *wname = mar_b_opts[mar_b_mode].name;
	char gw[32]; char *gp = put_s(gw, "guarding "); put_freq(gp, mar_b_opts[mar_b_mode].hz, 3);
	gfx_item_t b[3] = {
		{ &f_small, 20, 179, C_CYAN, "B WATCH" },
		{ &f_small, 38, 200, C_DIM, gw },
		{ &f_med,   (int16_t)(CARD_X + CARD_W - 12 - gfx_text_w(&f_med, wname)), 188, C_ORANGE, wname },
	};
	gfx_text_round(CARD_X, 170, CARD_W, 48, 14, C_CARD, C_BG, b, 3);
	gfx_round(20, 202, 9, 9, 4, C_GREEN, C_CARD);			// the watch-active dot, by "guarding ..."
	// the native S-meter, lower, on the background (with its scale; per-tick refreshes route here too)
	{ int sv = home_full; home_full = 1; gfx_text(&f_small, 2, MAR_MY - 6, "S", C_DIM, C_BG); home_meter_at(MAR_MY, C_BG); home_full = sv; }
	if (full) gfx_text_c(&f_tiny, cx, 300, "UP/DN channel   * watch   BACK x2 exit", C_DIM, C_BG);
}
