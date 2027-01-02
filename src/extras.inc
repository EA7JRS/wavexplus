// SPDX-License-Identifier: GPL-3.0-or-later
// ---- Tools and the extra tools: a scrolling Tools list; Signal graph, Tone scan, Morse; the repeater helpers
// (reverse, talkaround) as Tools rows. Included by ui.c after the lists.

enum { T_GRAPH, T_TONE, T_REV, T_TALK, T_MORSE, T_WAYPT, T_DTMF, T_NET, T_FCOUNT, T_FIND, T_SAVE, T_CLONE, T_CHECK, T_ABOUT, T_DSP, T_SIG, T_SELCALL, NTOOL };	// EA7JRS: T_SIG (Signals, was its own grid app); T_SELCALL (5-tone)
static const char *const tool_name[NTOOL] = { "Signal graph", "Tone scan", "Reverse", "Talkaround", "Morse",
	"Waypoints", "DTMF dialer", "Network", "Freq counter", "Find channel", "Save VFO", "Clone to radio", "Radio check",
	"About WaveX", "DSP now", "Signals", "SELCALL 5-tone" };	// (EA7JRS: WIRES-X, Reflectors and DMR check are in the DV group)	// EA7JRS: Signals (heard signals), out of the app grid; SELCALL 5-tone
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the list in groups (it was 18 rows as they came): the rows in this
// order, the group of the row under the bar named below the list, # and * to the next and the last group. tool_i is
// the row's place in the list; tool_at(tool_i) which tool it is
static const uint8_t tool_ord[] = { T_REV, T_TALK, T_TONE, T_FIND, T_SAVE,  T_GRAPH, T_SIG, T_FCOUNT, T_CHECK, T_DSP,
	T_WAYPT,  T_DTMF,  T_SELCALL, T_NET, T_CLONE, T_ABOUT };	// EA7JRS 2.1.7: Morse is gone from Tools (it is the CW keyer, in Settings > CW)	// (EA7JRS 2.0.11, Manuel: GPS track, Reference and Flashlight are gone)	// EA7JRS: SELCALL by the DTMF dialer
#define NTOOLV ((int)(sizeof tool_ord / sizeof tool_ord[0]))	// EA7JRS: how many tiles the Tools grid shows (<= NTOOL)
static const uint8_t tool_g0[] = { 0, 5, 10, 11, 13, NTOOLV };	// EA7JRS 2.1.48: "Send" is the dialer and SELCALL (SELCALL was left under "System"); 2.1.49: AllStarLink has its own tile on the app screen
//	// where each group starts	// (EA7JRS 2.0.11: the S-meter tool is gone)
static const char *const tool_gname[] = { "Repeater", "Measure", "GPS", "Send", "System" };
#define NTGRP 5
static int tool_at(int i) { return tool_ord[i >= 0 && i < NTOOLV ? i : 0]; }
static int tool_grp(int i) { int g = 0; while (g < NTGRP - 1 && i >= tool_g0[g + 1]) g++; return g; }
static void tool_row(int i, char *a, char *b)
{
	i = tool_at(i);
	put_s(a, tr(tool_name[i]));
	if (i == T_REV) put_s(b, radio_repeater_mode_get() == 1 ? "On" : "Off");
	else if (i == T_TALK) put_s(b, radio_repeater_mode_get() == 2 ? "On" : "Off");
	else put_s(b, ">");
}
static void tools_list(void) { list_set(NTOOLV, tool_i, tool_row); }
static void tools_draw(void)
{
	char t[80], *p = put_s(t, tool_gname[tool_grp(lst_i)]);
	p = put_s(p, "  #*: group  ");
	if (rv.battery_mv) { p = put_fix(p, rv.battery_mv / 10, 2); p = put_s(p, " V "); p = put_u(p, rv.battery, 1, ' '); put_s(p, "%"); }
	list_draw("Tools", t);
}

// ---- EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): Tools > DSP now: what the receiver is doing to this signal, in
// one place (the rows are in three Settings groups). The mode as the radio has it now; the AM filter with what
// Auto came to; a row that does not act in this mode, or with RX DSP off, in brackets ----
static int dsp_kind(void) { return rv.mode == 11 ? 1 : rv.mode == 9 ? 2 : rv.am || rv.mode == 10 ? 3 : rv.mode && rv.mode != 5 ? 4 : 0; }	// 0 FM, 1 CW, 2 SSB, 3 AM, 4 digital
static void dsp_val(char *b, const char *v, int acts) { if (!acts) *b++ = '('; b = put_s(b, v); if (!acts) put_s(b, ")"); }
static void dsp_row(int i, char *a, char *b)
{
	static const char *const nm[] = { "Mode", "RX DSP", "Noise red.", "Notch", "DSP AGC", "Blanker", "AM filter", "SSB filter", "CW filter", "CW pitch", "FM narrow" };
	static const char *const kd[] = { "FM", "CW", "SSB", "AM", "Digital" };
	int k = dsp_kind(), d = settings[SET_ADSP].v, on = d && k != 4, am = settings[SET_AMFLT].v;
	put_s(a, nm[i]);
	switch (i) {
	case 0: put_s(b, kd[k]); break;
	case 1: dsp_val(b, d ? "On" : "Off", k != 4); break;
	case 2: dsp_val(b, d == 3 || d == 4 ? "NR" : d >= 5 ? "NR2" : "Off", on && k != 1); break;
	case 3: dsp_val(b, d == 2 || d == 4 || d == 6 ? "On" : "Off", on && k != 1); break;
	case 4: dsp_val(b, settings[SET_DSPAGC].v ? "On" : "Off", on && k); break;
	case 5: dsp_val(b, settings[SET_NB].v ? "On" : "Off", on); break;
	case 6: dsp_val(b, am < 3 ? v_flt[am] : settings[SET_STEP].v == 5 ? "2.5k 8.33" : "3.0 kHz", k == 3); break;
	case 7: dsp_val(b, v_flt[settings[SET_SSBFLT].v % 3], k == 2); break;
	case 8: dsp_val(b, v_cwflt[settings[SET_CWFLT].v % 6], on && k == 1); break;
	case 9: dsp_val(b, v_cwpitch[settings[SET_CWPITCH].v % 15], k == 1); break;
	default: dsp_val(b, settings[SET_FMNRW].v ? "On" : "Off", k == 0 && !settings[SET_BW].v); break;
	}
}
static void dsp_open(void) { list_set(11, 0, dsp_row); lst_small = 1; list_draw("DSP now", "( ): not acting in this mode"); }

// ---- EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): three home tiles that gather apps. IMAGES: SSTV (receive and
// send) and SSDV (FSK packet images); MARINE: Marine DSC (channel 70), the distress beacons (406 MHz, 121.5 homing)
// and AIS from a receiver on the cable (its ships are in the APRS list); DV: the digital voice apps, P25 trunking,
// the reflectors and the DMR check (WIRES-X: its own tile). Back from each goes back to its group ----
static const struct { const char *name, *what; int app; } group_rows[4][5] = {
	{ { "SSTV", "Receive and send pictures", A_SSTV }, { "SSDV", "Packet images (FSK)", A_SSDV }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } },
	{ { "Marine DSC", "Channel 70 calls, your MMSIs", A_DSC }, { "Distress beacons", "406 MHz, 121.5 homing", A_SAR }, { "AIS ships", "In the APRS list (cable)", A_APRS }, { "Marine channels", "CH 01..88 on A, CH 16/DSC/406/SART on B", A_MARVFO }, { 0, 0, 0 } },
	{ { "P25 trunking", "Systems, talk groups, NAC", A_P25 }, { "Reflectors", "M17, D-STAR, YSF, DMR rooms", A_GW }, { "DMR check", "Your ID on the air", A_DMRCHK }, { "DV modes", "DMR, D-STAR, C4FM, P25, M17...", A_DVMODE }, { 0, 0, 0 } },	// (EA7JRS: WIRES-X is on the app screen now, its own tile)
	{ { "Inbox", "Everything received, newest first", A_INBOX }, { "APRS messages", "To you, and bulletins", A_APRS }, { "Pager RX", "POCSAG, FLEX: frequency, filter", A_PAGER },
	  { "Text", "DMR and WaveX texts", A_TEXT }, { "Chats", "DMR texts as conversations", A_CHATS } } };	// (EA7JRS: MESSAGES; Chats added)
static const uint8_t group_n[4] = { 2, 4, 4, 5 };	// EA7JRS: MESSAGES has 5 (Chats)
static uint8_t dv_from;		// EA7JRS: the DV mode list opened from the DV app: Back goes back there
static void mode_pick(int analog);	// (ui.c: the mode button's list)
static uint8_t msg_from;		// EA7JRS: an app opened from MESSAGES: Back goes back there
static void aprs_open_msgs(void);	// (inbox.inc)
static int group_of(void) { return app_id == A_MARINE ? 1 : app_id == A_DV ? 2 : app_id == A_MSGS ? 3 : 0; }
static void group_row(int i, char *a, char *b)
{
	if (i < 0 || i >= group_n[group_of()]) return;	// (a row this group doesn't have)
	const char *w = group_rows[group_of()][i].what; char *p = put_s(a, tr(group_rows[group_of()][i].name)); put_s(b, w && w[0] ? ">" : "");
	if (group_rows[group_of()][i].app == A_INBOX && inbox_unread()) { p = put_s(p, "  ("); p = put_u(p, (uint32_t)inbox_unread(), 1, ' '); put_s(p, " new)"); }	// (EA7JRS)
}
static void group_draw(void)
{
	int g = group_of(), n = group_n[g];
	static const char *const title[4] = { "Images", "Marine", "Digital voice", "Messages" };
	if (lst_row != group_row || lst_n != n) list_set(n, 0, group_row);
	list_draw(title[g], group_rows[g][lst_i < n ? lst_i : 0].what);
}
static void group_back(int app)		// back from one of the groups' apps to its list, on that app's row
{
	for (int g = 0; g < 3; g++) for (int i = 0; i < group_n[g]; i++) if (group_rows[g][i].app == app) {	// (MESSAGES: msg_from)
		open_app(g == 0 ? A_IMAGES : g == 1 ? A_MARINE : A_DV); list_set(group_n[g], i, group_row); group_draw(); return;
	}
	app_leave();
}
static void group_open(int i)
{
	int a = group_rows[group_of()][i].app;
	int g = group_of();
	if (a == A_APRS && g == 1 && settings[SET_PORT].v != PORT_NMEA) toast("AIS: Settings > Cable = NMEA out");
	if (a == A_DVMODE) { mode_pick(0); dv_from = 1; return; }	// (EA7JRS: the mode button's DV list, from the DV app too)
	open_app(a);
	if (g == 3) { msg_from = 1; if (a == A_APRS) aprs_open_msgs(); }	// (EA7JRS: MESSAGES; APRS on its messages)
}

// ---- Clone to radio: this radio's settings and channels to another WaveX DM-32 over a radio-to-radio cable ----
static void clone_draw(void)
{
	app_title("Clone to radio");
	empty_card_at(52, IC_DUAL, C_TEAL, "Copy to another DM-32", "Settings and channels go over", "a radio-to-radio clone cable");
	gfx_text_c(&f_tiny, SAFE_W / 2, 220, "Other radio: WAVE-X+ or WaveX", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 236, "turned on, Cable = PC link", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 252, "It keeps its own IDs, keys, PIN", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 276, "OK: send   Back: leave", C_DIM, C_BG);
}
static void clone_key(int k)
{
	if (k != K_OK) return;
	toast("Sending...");
	const char *why = port_clone();
	toast(why[0] ? why : "Copied, other radio restarts");
}

// ---- a line, pixel by pixel (the needle, the compass arrow) ----
static void line(int x0, int y0, int x1, int y1, int w, color_t c)
{
	int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y1 - y0 : y0 - y1, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx - dy;
	for (;;) {
		gfx_fill(x0 - w / 2, y0 - w / 2, w, w, c);
		if (x0 == x1 && y0 == y1) break;
		int e2 = 2 * e;
		if (e2 > -dy) { e -= dy; x0 += sx; }
		if (e2 < dx) { e += dx; y0 += sy; }
	}
}

static void nav_goto(int kind, const char *name, int32_t la, int32_t lo);	// (nav.inc)
// ---- Waypoints: three places saved from the GPS (saved.x[230..253]); how far and which way, and your course ----
#define NWP 3
static int wp_i;
static int32_t wp_get(int i, int lon) { const uint8_t *b = &saved.x[230 + 8 * i + (lon ? 4 : 0)]; return (int32_t)((uint32_t)b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24); }
static int wp_have(int i) { int32_t a = wp_get(i, 0); return a != 0 && a != -1 && a >= -9000000 && a <= 9000000; }
static void wp_set(int i, int32_t la, int32_t lo) { uint8_t *b = &saved.x[230 + 8 * i]; for (int k = 0; k < 4; k++) { b[k] = (uint8_t)(la >> (8 * k)); b[4 + k] = (uint8_t)(lo >> (8 * k)); } settings_dirty(); }
static int wp_bearing(int32_t la, int32_t lo)		// degrees from north, 0-359 (great circle, geo.h)
{
	return geo_bearing_e5(gps.lat_e5, gps.lon_e5, la, lo);
}
static const char *dir16(int b) { static const char *const n[16] = { "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE", "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW" }; return n[((b * 10 + 112) / 225) % 16]; }
static void nav_tri(int x0, int y0, int x1, int y1, int x2, int y2, color_t c);	// (nav.inc)
static void circle(int cx, int cy, int d, color_t c, color_t bg);	// (calls.inc)
static char *put_dist_m(char *p, uint32_t m)	// 1.5: metres (feet) when close, else as put_dist10
{
	int u = ui_units();
	if (u != 2 && m < 1000) { p = put_u(p, m, 1, ' '); return put_s(p, " m"); }
	if (u == 2 && m < 300) { p = put_u(p, m * 328 / 100, 1, ' '); return put_s(p, " ft"); }
	return put_dist10(p, (m + 50) / 100);
}
// 1.5 (GitHub #75: "only a point and a line"): an arrow with a head, the four points of the compass, the distance and
// the bearing in large, where you are, and when you are there; the rose is drawn again only when what it shows changes
static uint32_t wp_key = 0xFFFFFFFFu;
static uint8_t wp_there;
static void wp_arrow(int cx, int cy, int r, int b, int w, color_t c)
{
	double t2 = b * M_PI_D / 180, sn = m_sin(t2), cs = m_cos(t2);
	int xe = cx + (int)((r - 4) * sn), ye = cy - (int)((r - 4) * cs);		// the tip
	int xb = cx + (int)((r - 20) * sn), yb = cy - (int)((r - 20) * cs);		// the base of the head
	line(cx, cy, xb, yb, w, c);
	nav_tri(xe, ye, xb + (int)(9 * cs), yb + (int)(9 * sn), xb - (int)(9 * cs), yb - (int)(9 * sn), c);
}
static void waypt_draw(int full)
{
	char t[80], *p;
	const int cx = SAFE_W / 2, cy = 162, r = 50;
	int have = wp_have(wp_i), fix = gps.fix;
	int32_t la = have ? wp_get(wp_i, 0) : 0, lo = have ? wp_get(wp_i, 1) : 0;
	uint32_t m = have && fix ? geo_metres_e5(gps.lat_e5, gps.lon_e5, la, lo) : 0;
	int there = have && fix && m < 30, b = have && fix && !there ? wp_bearing(la, lo) : -1;
	int course = fix && gps.speed_kmh10 >= 30 && gps.hdg_conf ? (gps.hdg10 + 5) / 10 % 360 : -1;	// moving: your course as a thin line
	uint32_t key = (uint32_t)wp_i | (uint32_t)have << 2 | (uint32_t)fix << 3 | (uint32_t)there << 4 | (uint32_t)(b + 1) << 5 | (uint32_t)(course + 1) << 14;
	if (full) {
		app_title("Waypoints");
		gfx_round(CARD_X, 50, CARD_W, 212, 14, C_CARD, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 270, "1-3: pick   OK: save here   *: delete", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 286, "#: GO TO, with turn and time left", C_DIM, C_BG);
		wp_key = 0xFFFFFFFFu;
	}
	if ((key & 7u) != (wp_key & 7u)) {			// the three, as pills, and the point's own position
		for (int i = 0; i < NWP; i++) {
			color_t c = i == wp_i ? C_BLUE : wp_have(i) ? C_GROUP : C_SEP;
			gfx_round(18 + i * 64, 58, 56, 26, 13, c, C_CARD);
			char n[9] = "Point "; n[6] = (char)('1' + i); n[7] = 0;
			gfx_text_c(&f_tiny, 46 + i * 64, 63, n, i == wp_i ? C_WHITE : C_TEXT, c);
		}
		if (have) { p = put_coord(t, la, 0); p = put_s(p, "  "); put_coord(p, lo, 1); } else put_s(t, "Empty: OK saves where you are");
		gfx_text_box(&f_tiny, CARD_X + 4, 88, CARD_W - 8, 14, (CARD_W - 8 - gfx_text_w(&f_tiny, t)) / 2, 1, t, C_DIM, C_CARD);
	}
	if (key != wp_key) {					// the rose: north up, the arrow points at the waypoint
		circle(cx, cy, 2 * r + 8, C_CARD, C_CARD);
		for (int a = 0; a < 360; a += 6) { double t2 = a * M_PI_D / 180; gfx_fill(cx + (int)(r * m_sin(t2)), cy - (int)(r * m_cos(t2)), 2, 2, a % 90 ? C_SEP : C_DIM); }
		gfx_text_c(&f_tiny, cx, cy - r + 5, "N", C_RED, C_CARD);
		gfx_text_c(&f_tiny, cx, cy + r - 16, "S", C_DIM, C_CARD);
		gfx_text_c(&f_tiny, cx + r - 9, cy - 6, "E", C_DIM, C_CARD);
		gfx_text_c(&f_tiny, cx - r + 9, cy - 6, "W", C_DIM, C_CARD);
		if (course >= 0) { double t2 = course * M_PI_D / 180; line(cx, cy, cx + (int)((r - 10) * m_sin(t2)), cy - (int)((r - 10) * m_cos(t2)), 1, C_DIM); }
		if (!fix) gfx_text_c(&f_small, cx, cy - 10, "Needs a GPS fix", C_DIM, C_CARD);
		else if (!have) gfx_text_c(&f_small, cx, cy - 10, "Empty", C_DIM, C_CARD);
		else if (there) { circle(cx, cy, 34, C_GREEN, C_CARD); gfx_text_c(&f_small, cx, cy - 9, "OK", ink_on(C_GREEN), C_GREEN); }
		else { wp_arrow(cx, cy, r, b, 4, C_GREEN); circle(cx, cy, 10, C_TEXT, C_CARD); }
		wp_key = key;
	}
	// the figures, in panels (no flicker when they change)
	if (!fix || !have) put_s(t, fix ? "OK saves where you are" : "Waiting for the GPS");
	else { p = put_dist_m(t, m); if (b >= 0) { p = put_s(p, "   "); p = put_u(p, (uint32_t)b, 1, ' '); p = put_s(p, " deg "); put_s(p, dir16(b)); } }
	gfx_text_box(fix && have ? &f_med : &f_small, CARD_X + 4, 216, CARD_W - 8, 24, (CARD_W - 8 - gfx_text_w(fix && have ? &f_med : &f_small, t)) / 2, fix && have ? 0 : 4, t, fix && have ? C_TEXT : C_DIM, C_CARD);
	color_t c2 = C_DIM;
	if (there) { put_s(t, ui_units() == 2 ? "You are there (within 100 ft)" : "You are there (within 30 m)"); c2 = C_GREEN; }
	else if (fix) { p = put_s(t, "You "); p = put_coord(p, gps.lat_e5, 0); p = put_s(p, " "); put_coord(p, gps.lon_e5, 1); }
	else put_s(t, "Outside, with a view of the sky");
	gfx_text_box(&f_tiny, CARD_X + 4, 242, CARD_W - 8, 16, (CARD_W - 8 - gfx_text_w(&f_tiny, t)) / 2, 2, t, c2, C_CARD);
	if (there && !wp_there) toast("You have arrived");
	wp_there = (uint8_t)(have && fix && m < 60 ? (there || wp_there) : 0);	// (again only after 60 m away)
}
static void waypt_key(int k)
{
	if (k >= K_1 && k <= K_3) wp_i = k - K_1;
	else if (k == K_P1 || k == K_P2 || k == K_UP || k == K_DOWN) wp_i = (wp_i + (k == K_P2 || k == K_DOWN ? 1 : NWP - 1)) % NWP;
	else if (k == K_OK) { if (!gps.fix) { toast("No GPS fix yet"); return; } int32_t la, lo; gps_best(&la, &lo); wp_set(wp_i, la, lo); toast(gps.avg_n >= 10 ? "Saved here (averaged)" : "Saved here"); }
	else if (k == K_STAR) { wp_set(wp_i, 0, 0); toast("Deleted"); }
	else if (k == K_HASH) { if (!wp_have(wp_i)) { toast("Empty: OK saves here"); return; } char n[8] = "Point "; n[6] = (char)('1' + wp_i); n[7] = 0; nav_goto(2, n, wp_get(wp_i, 0), wp_get(wp_i, 1)); return; }
	else return;
	waypt_draw(0);
}

// ---- DTMF dialer: type a sequence, # sends it on the air (FM), 100 ms a digit ----
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): and 10 memories, as the FT5DE's DTMF MEMORY: Up / Down pick one (what
// you type there is kept, 16 digits), OK sends it
#include "echolink_db.inc"
// df_mem: 0 typed, 1..10 user memories, 11..10+NECHOLINK_CMD EchoLink DTMF cmds, rest EchoLink conferences
#define DF_SLOTS (11 + NECHOLINK_CMD + NECHOLINK_DB)
static char df_txt[24]; static int df_n, df_mem;
static void df_load(void)
{
	if (df_mem >= 1 && df_mem <= 10) {
		strcpy(df_txt, aprs_cfg.dtmf[df_mem - 1]); df_n = (int)strlen(df_txt);
	} else if (df_mem > 10 && df_mem <= 10 + NECHOLINK_CMD) {
		strcpy(df_txt, echolink_cmd[df_mem - 11].dtmf); df_n = (int)strlen(df_txt);
	} else if (df_mem > 10 + NECHOLINK_CMD) {
		int ci = df_mem - 11 - NECHOLINK_CMD;
		char *e = put_u(df_txt, echolink_db[ci].id, 1, ' '); *e = 0; df_n = (int)(e - df_txt);
	}
}
static void df_keep(void) { if (df_mem >= 1 && df_mem <= 10) { strncpy(aprs_cfg.dtmf[df_mem - 1], df_txt, 16); aprs_cfg.dtmf[df_mem - 1][16] = 0; aprs_cfg_dirty(); } }
static uint32_t df_parse_u32(const char *s)
{
	uint32_t v = 0;
	if (!s || !s[0]) return 0;
	for (; *s; s++) { if (*s < '0' || *s > '9') return 0; v = v * 10u + (uint32_t)(*s - '0'); }
	return v;
}
static void dtmf_draw(int full)
{
	char t[32], *p;
	if (full) { app_title("DTMF dialer"); gfx_text_c(&f_tiny, SAFE_W / 2, 262, "0-9 * #: digits   P1 P2: A B", C_DIM, C_BG); gfx_text_c(&f_tiny, SAFE_W / 2, 278, "OK: send on air   Back: delete", C_DIM, C_BG); gfx_text_c(&f_tiny, SAFE_W / 2, 294, "Up/Dn: Mem 1-10 & EchoLink", C_DIM, C_BG); }
	gfx_round(CARD_X, 60, CARD_W, 70, 14, C_CARD, C_BG);
	if (df_mem >= 1 && df_mem <= 10) { p = put_s(t, "Memory "); put_u(p, (uint32_t)df_mem, 1, ' '); }
	else if (df_mem > 10 && df_mem <= 10 + NECHOLINK_CMD) put_s(t, echolink_cmd[df_mem - 11].name);
	else if (df_mem > 10 + NECHOLINK_CMD) {
		int ci = df_mem - 11 - NECHOLINK_CMD;
		p = put_s(t, "EL: "); strncpy(p, echolink_db_pool + echolink_db[ci].off, 24); p[24] = 0;
	} else put_s(t, "Typed");
	gfx_text(&f_tiny, 16, 64, t, df_mem > 10 ? C_GREEN : df_mem ? C_CYAN : C_DIM, C_CARD);
	if (df_n) text_fit(&f_big, 14, 82, df_txt, C_TEXT, C_CARD, SAFE_W - 10);
	else gfx_text_c(&f_med, SAFE_W / 2, 84, df_mem ? "Empty: type digits" : "Type digits", C_SEP, C_CARD);
	gfx_round(CARD_X, 140, CARD_W, 110, 14, C_CARD, C_BG);
	const char *el = df_mem == 0 ? echolink_name(df_parse_u32(df_txt)) : 0;
	if (el) {
		gfx_text_c(&f_tiny, SAFE_W / 2, 152, "EchoLink Conference:", C_DIM, C_CARD);
		text_fit(&f_small, 16, 172, el, C_GREEN, C_CARD, SAFE_W - 32);
		gfx_text_c(&f_tiny, SAFE_W / 2, 206, "Press OK to connect via FM", C_DIM, C_CARD);
	} else {
		gfx_text_c(&f_tiny, SAFE_W / 2, 150, "Repeater control, autopatch,", C_DIM, C_CARD);
		gfx_text_c(&f_tiny, SAFE_W / 2, 166, "EchoLink (#/##/08/09/9999)", C_DIM, C_CARD);
		gfx_text_c(&f_tiny, SAFE_W / 2, 194, "While talking on FM, the", C_DIM, C_CARD);
		gfx_text_c(&f_tiny, SAFE_W / 2, 210, "keypad sends DTMF too", C_DIM, C_CARD);
	}
}
// a DTMF text on the air (FM): the carrier, the lead-in, 100 ms a digit. 1 sent; 0 and a toast why not
static int dtmf_air(const char *s)
{
	if (rv.mode) { toast("DTMF needs an FM channel"); return 0; }
	if (!radio_ptt(1)) { toast(radio_tx_why()); return 0; }
	delay_ms(dtmflead_ms[settings[SET_DTMFLEAD].v % 6]);	// EA7JRS (#66): Settings > FM > DTMF lead-in, for repeaters and EchoLink
	for (; *s; s++) { radio_dtmf(*s); delay_ms(100); radio_tick_dtmf_off(); delay_ms(60); }
	delay_ms(150); radio_ptt(0);
	return 1;
}
static int dtmf_back(void) { if (!df_n) return 0; if (df_mem > 10) df_mem = 0; df_txt[--df_n] = 0; df_keep(); dtmf_draw(0); return 1; }
static void dtmf_key(int k)
{
	char c = 0;
	if (k >= K_0 && k <= K_9) c = (char)('0' + k - K_0);
	else if (k == K_STAR) c = '*'; else if (k == K_HASH) c = '#'; else if (k == K_P1) c = 'A'; else if (k == K_P2) c = 'B';
	if (c) { if (df_mem > 10) { df_mem = 0; df_n = 0; df_txt[0] = 0; } if (df_n < (df_mem ? 16 : 22)) { df_txt[df_n++] = c; df_txt[df_n] = 0; df_keep(); } dtmf_draw(0); return; }
	if (k == K_UP || k == K_DOWN) { df_mem = (df_mem + (k == K_DOWN ? 1 : DF_SLOTS - 1)) % DF_SLOTS; if (df_mem) df_load(); else { df_n = 0; df_txt[0] = 0; } dtmf_draw(0); return; }
	if (k != K_OK || !df_n) return;
	if (dtmf_air(df_txt)) toast("Sent");
	dtmf_draw(1);
}

// ---- AllStarLink: a node told what to do in DTMF on its own FM frequency (asl.h has the commands) ----
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): type the node, Up / Down pick what to do, OK sends it; P1 / P2 walk
// the last 8 nodes sent to (kept); # the digit after the star of link, monitor and unlink, for a node whose owner
// changed them
#include "asl.h"
static uint32_t asl_node; static int asl_nd, asl_act, asl_rec = -1, asl_codes, asl_ci;
static const char *const asl_act_name[ASL_NACT] = { "Connect", "Monitor (listen)", "Disconnect", "Status", "Say the time", "Disconnect all" };
static void asl_draw(int full)
{
	char t[32], *p;
	uint8_t *x = xplus() + XP_ASL;
	if (asl_codes) {
		if (full) { app_title("AllStarLink codes"); gfx_text_c(&f_tiny, SAFE_W / 2, 262, "Up/Dn: which   0-9: its digit", C_DIM, C_BG); gfx_text_c(&f_tiny, SAFE_W / 2, 278, "*: the standard one   Back", C_DIM, C_BG); }
		gfx_round(CARD_X, 60, CARD_W, 190, 14, C_CARD, C_BG);
		for (int i = 0; i < 3; i++) {
			p = put_s(t, asl_act_name[i]); gfx_text(&f_small, 16, 76 + i * 44, i == ASL_MONITOR ? "Monitor" : t, i == asl_ci ? C_TEXT : C_DIM, C_CARD);
			t[0] = '*'; t[1] = asl_digit(i, x + ASL_RECENT * 4); t[2] = 0;
			gfx_text(&f_big, SAFE_W - 56, 70 + i * 44, t, i == asl_ci ? C_CYAN : C_DIM, C_CARD);
		}
		gfx_text_c(&f_tiny, SAFE_W / 2, 214, "As the node's owner set them", C_DIM, C_CARD);
		gfx_text_c(&f_tiny, SAFE_W / 2, 230, "(standard: *3 *2 *1)", C_DIM, C_CARD);
		return;
	}
	if (full) { app_title("AllStarLink"); gfx_text_c(&f_tiny, SAFE_W / 2, 262, "0-9: node   Up/Dn: what to do", C_DIM, C_BG); gfx_text_c(&f_tiny, SAFE_W / 2, 278, "OK: send on air   Back: delete", C_DIM, C_BG); gfx_text_c(&f_tiny, SAFE_W / 2, 294, "P1 P2: last nodes   #: codes", C_DIM, C_BG); }
	gfx_round(CARD_X, 60, CARD_W, 70, 14, C_CARD, C_BG);
	if (asl_rec >= 0) { p = put_s(t, "Last node "); p = put_u(p, (uint32_t)asl_rec + 1, 1, ' '); *p++ = '/'; p = put_u(p, (uint32_t)asl_recent_count(x), 1, ' '); *p = 0; }
	else put_s(t, "Node");
	gfx_text(&f_tiny, 16, 64, t, asl_rec >= 0 ? C_CYAN : C_DIM, C_CARD);
	if (asl_node) { p = put_u(t, asl_node, 1, ' '); *p = 0; gfx_text(&f_big, 14, 82, t, C_TEXT, C_CARD); }
	else gfx_text_c(&f_med, SAFE_W / 2, 84, asl_needs_node(asl_act) ? "Type the node" : "No node needed", C_SEP, C_CARD);
	gfx_round(CARD_X, 140, CARD_W, 110, 14, C_CARD, C_BG);
	p = put_u(t, (uint32_t)asl_act + 1, 1, ' '); *p++ = '/'; p = put_u(p, ASL_NACT, 1, ' '); *p = 0;
	gfx_text(&f_tiny, 16, 146, t, C_DIM, C_CARD);
	gfx_text_c(&f_small, SAFE_W / 2, 164, asl_act_name[asl_act], C_GREEN, C_CARD);
	if (asl_cmd(asl_act, asl_node, x + ASL_RECENT * 4, t)) gfx_text_c(&f_big, SAFE_W / 2, 192, t, C_TEXT, C_CARD);
	else gfx_text_c(&f_med, SAFE_W / 2, 196, "-", C_SEP, C_CARD);
	gfx_text_c(&f_tiny, SAFE_W / 2, 230, "On the node's FM frequency", C_DIM, C_CARD);
}
static void asl_open(void) { asl_codes = 0; asl_rec = -1; if (!asl_node) { asl_node = asl_recent_get(xplus() + XP_ASL, 0); asl_nd = 0; if (asl_node) asl_rec = 0; } }
static int asl_back(void)
{
	if (asl_codes) { asl_codes = 0; asl_draw(1); return 1; }
	if (!asl_node) return 0;
	if (asl_rec >= 0) { asl_node = 0; asl_nd = 0; asl_rec = -1; }	// a listed node goes whole
	else { asl_node /= 10; if (asl_nd) asl_nd--; }
	asl_draw(0); return 1;
}
static void asl_key(int k)
{
	uint8_t *x = xplus() + XP_ASL;
	if (asl_codes) {
		uint8_t *pre = x + ASL_RECENT * 4;
		if (k == K_UP || k == K_DOWN) { asl_ci = (asl_ci + (k == K_DOWN ? 1 : 2)) % 3; asl_draw(0); return; }
		if (k >= K_0 && k <= K_9) { pre[asl_ci] = (uint8_t)(k - K_0 + 1); xplus_save(); asl_draw(0); return; }
		if (k == K_STAR) { pre[asl_ci] = 0; xplus_save(); asl_draw(0); return; }
		if (k == K_OK || k == K_HASH) { asl_codes = 0; asl_draw(1); }
		return;
	}
	if (k >= K_0 && k <= K_9) {
		if (asl_rec >= 0) { asl_node = 0; asl_nd = 0; asl_rec = -1; }	// typing starts a new one
		if (asl_nd < 7 && (asl_nd || k != K_0)) { asl_node = asl_node * 10 + (uint32_t)(k - K_0); asl_nd++; }
		asl_draw(0); return;
	}
	if (k == K_UP || k == K_DOWN) { asl_act = (asl_act + (k == K_DOWN ? 1 : ASL_NACT - 1)) % ASL_NACT; asl_draw(0); return; }
	if (k == K_P1 || k == K_P2) {
		int n = asl_recent_count(x);
		if (!n) { toast("No nodes yet"); return; }
		asl_rec = asl_rec < 0 ? 0 : (asl_rec + (k == K_P2 ? 1 : n - 1)) % n;
		asl_node = asl_recent_get(x, asl_rec); asl_nd = 0;
		asl_draw(0); return;
	}
	if (k == K_HASH) { asl_codes = 1; asl_ci = 0; asl_draw(1); return; }
	if (k != K_OK) return;
	char t[12];
	if (!asl_cmd(asl_act, asl_node, x + ASL_RECENT * 4, t)) { toast("Type the node first"); return; }
	if (!dtmf_air(t)) { asl_draw(1); return; }
	if (asl_needs_node(asl_act) && asl_recent_add(x, asl_node)) xplus_save();
	if (asl_needs_node(asl_act)) asl_rec = 0;
	toast("Sent");
	asl_draw(1);
}

// ---- SELCALL (5-tone sequential calling): pick a standard, type digits, OK sends on air; shows what it decodes ----
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): CCIR / EEA / ZVEI1 / ZVEI2 / EIA / CCITT / EURO, in software (selcall.c). The tones
// go out through the HR_C7000 (like the DTMF dialer) and come in through a Goertzel bank on the flat audio (tap 17).
static int sc_ui_std; static char sc_ui_txt[SELCALL_MAXLEN + 1]; static int sc_ui_n; static uint32_t sc_ui_seen;
static void selcall_app_draw(int full)
{
	char t[40], *p;
	if (full) {
		app_title("SELCALL (5-tone)");
		gfx_text_c(&f_tiny, SAFE_W / 2, 262, "0-9: digits   Back: delete", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 278, "Up/Dn: standard   OK: send", C_DIM, C_BG);
	}
	gfx_round(CARD_X, 60, CARD_W, 70, 14, C_CARD, C_BG);
	p = put_s(t, "Standard: "); put_s(p, selcall_std[sc_ui_std].name);
	gfx_text(&f_tiny, 16, 64, t, C_CYAN, C_CARD);
	if (sc_ui_n) text_fit(&f_big, 14, 82, sc_ui_txt, C_TEXT, C_CARD, SAFE_W - 10);
	else gfx_text_c(&f_med, SAFE_W / 2, 84, "Type digits", C_SEP, C_CARD);
	gfx_round(CARD_X, 140, CARD_W, 70, 14, C_CARD, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 150, "Last received:", C_DIM, C_CARD);
	const char *rx = radio_selcall_last();
	if (rx && rx[0]) text_fit(&f_big, 16, 170, rx, C_GREEN, C_CARD, SAFE_W - 32);
	else gfx_text_c(&f_med, SAFE_W / 2, 174, "--", C_SEP, C_CARD);
}
static int selcall_app_back(void) { if (!sc_ui_n) return 0; sc_ui_txt[--sc_ui_n] = 0; selcall_app_draw(0); return 1; }
static void selcall_app_key(int k)
{
	if (k >= K_0 && k <= K_9) { if (sc_ui_n < SELCALL_MAXLEN) { sc_ui_txt[sc_ui_n++] = (char)('0' + k - K_0); sc_ui_txt[sc_ui_n] = 0; } selcall_app_draw(0); return; }
	if (k == K_UP || k == K_DOWN) { sc_ui_std = (sc_ui_std + (k == K_DOWN ? 1 : SELCALL_NSTD - 1)) % SELCALL_NSTD; radio_selcall(1, sc_ui_std); selcall_app_draw(1); return; }
	if (k != K_OK || !sc_ui_n) return;
	if (rv.mode) { toast("SELCALL needs an FM channel"); return; }
	toast(radio_selcall_send(sc_ui_std, sc_ui_txt) ? "Sent" : radio_tx_why());
	selcall_app_draw(1);
}
static void selcall_app_poll(int open)
{
	if (!open) { radio_selcall(0, 0); return; }
	radio_selcall(1, sc_ui_std);
	if (sc_ui_seen != radio_selcall_seq()) { sc_ui_seen = radio_selcall_seq(); selcall_app_draw(0); }
}

// ---- WIRES-X: search the node, connect to a room by its 5-digit ID, disconnect (YSF channel; the node answers) ----
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): and the node's rooms (P1: all, P2: the FCS ones, by a search for
// "FCS"), 20 at a time, to pick one and connect; three digits and # link an FCS room by DTMF, as a Yaesu radio does
// (A290: FCS00290), for YSFGateway. (The list was read into the band scope's waterfall, 3.2 KB; the scope app is gone
// and the list has its own memory, a quarter of that)
static ysf_wx_list_t wxl_mem;
#define WXL (&wxl_mem)
static uint32_t wx_room_in; static int wx_n; static uint32_t wx_seen, wxl_seen;
static int wx_view, wx_kind, wx_start, wx_wait_ms;	// view 1: the rooms; kind 4 all, 5 FCS; the first asked
static void wxl_row(int i, char *a, char *b)
{
	const ysf_wx_room_t *r = &WXL->r[i];	// the name, and on the right its description (the room's ID: on connecting)
	put_s(a, r->name);
	int n = 0; if (strcmp(r->desc, r->name)) for (; n < 9 && r->desc[n]; n++) b[n] = r->desc[n];
	b[n] = 0;
}
static void wiresx_list_draw(void)
{
	ysf_wx_list_t *L = WXL;
	char t[48], *p = put_s(t, wx_kind == 5 ? "FCS " : "Rooms ");	// (the title: "FCS 1-7/7", "Rooms 21-40/412")
	if (L->n) { p = put_u(p, (uint32_t)wx_start, 1, ' '); *p++ = '-'; p = put_u(p, (uint32_t)(wx_start + L->n - 1), 1, ' '); p = put_s(p, "/"); put_u(p, L->total, 1, ' '); }
	else put_s(p, wx_kind == 5 ? "rooms" : "of node");
	list_set(L->n, lst_i < L->n ? lst_i : 0, wxl_row); lst_small = 1;
	if (!L->n) {
		const char *l1 = L->done == 1 ? "No rooms" : L->done == 2 ? "Reply cut short" : wx_wait_ms >= 20000 ? "No answer" : "Asking the node...";
		app_title(t);
		empty_card(IC_RADIO, C_BLUE, l1, L->done == 2 || wx_wait_ms >= 20000 ? "P1 / P2: ask again" : "A YSFGateway node answers");
		gfx_text_c(&f_tiny, SAFE_W / 2, LIST_Y + LROWS * LROW_H + 8, "Back: the node", C_DIM, C_BG);
	} else {
		char h[48]; p = put_s(h, L->done == 2 ? "Cut short  OK: connect  P1 P2: again" : "OK: connect");
		if (L->done != 2 && wx_start > 1) p = put_s(p, "   P1: back");
		if (L->done != 2 && wx_start + L->n <= L->total) put_s(p, "   P2: next 20");
		list_draw(t, h);
	}
	wxl_seen = L->seq;
}
static void wiresx_draw(int full)
{
	char t[80], *p;
	if (wx_view) { wiresx_list_draw(); wx_seen = ysf.wx_seq; return; }
	if (full) { app_title("WIRES-X"); gfx_text_c(&f_tiny, SAFE_W / 2, 262, "OK: node   0-9 #: connect   *: off", C_DIM, C_BG); gfx_text_c(&f_tiny, SAFE_W / 2, 278, "P1: all rooms   P2: FCS rooms", C_DIM, C_BG); }
	gfx_round(CARD_X, 52, CARD_W, 110, 14, C_CARD, C_BG);
	gfx_text(&f_tiny, 14, 58, "NODE", C_DIM, C_CARD);
	if (!ysf.wx_seq) gfx_text(&f_small, 14, 76, rv.mode == 6 ? "Not asked: OK searches" : "Switch to YSF first", C_DIM, C_CARD);
	else {
		p = put_u(t, ysf.wx_node_id, 5, '0'); p = put_s(p, "  "); put_s(p, ysf.wx_node);
		text_fit(&f_med, 14, 74, t, C_TEXT, C_CARD, SAFE_W - 10);
		static const char *const st[4] = { "Offline", "Busy", "Not linked", "Linked" };
		gfx_text(&f_small, 14, 102, st[ysf.wx_status & 3], ysf.wx_status == 3 ? C_GREEN : ysf.wx_status == 2 ? C_DIM : C_ORANGE, C_CARD);
		if (ysf.wx_status == 3) { p = put_s(t, "Room "); p = put_u(p, ysf.wx_room, 5, '0'); p = put_s(p, "  "); put_s(p, ysf.wx_name); text_fit(&f_small, 14, 126, t, C_CYAN, C_CARD, SAFE_W - 10); }
	}
	gfx_round(CARD_X, 172, CARD_W, 82, 14, C_CARD, C_BG);
	gfx_text(&f_tiny, 14, 178, "CONNECT TO ROOM", C_DIM, C_CARD);
	if (wx_n) { p = put_u(t, wx_room_in, (int)wx_n, '0'); for (int i = wx_n; i < 5; i++) *p++ = '-'; *p = 0; }
	else put_s(t, "-----");
	gfx_text_c(&f_big, SAFE_W / 2, 196, t, wx_n ? C_TEXT : C_SEP, C_CARD);
	if (wx_n == 3) { p = put_s(t, "#: FCS00"); p = put_u(p, wx_room_in, 3, '0'); put_s(p, " by DTMF"); }
	else if (wx_n == 5) put_s(t, "#: this room ID");
	else put_s(t, "5 digits: a room   3: an FCS room");
	gfx_text_c(&f_tiny, SAFE_W / 2, 234, t, wx_n == 3 || wx_n == 5 ? C_CYAN : C_DIM, C_CARD);
	wx_seen = ysf.wx_seq;
}
static void wiresx_open(void) { memset(WXL, 0, sizeof *WXL); ysf_wx_list = WXL; wx_view = 0; wxl_seen = 0; wx_start = 1; }
static void wiresx_ask(int kind, int start)
{
	if (start < 1) start = 1;
	if (!radio_ysf_wx(kind, (uint32_t)start, kind == 5 ? "FCS" : 0)) { toast(radio_tx_why()); return; }
	WXL->n = 0; WXL->done = 0; WXL->seq++;
	wx_kind = kind; wx_start = start; wx_wait_ms = 0; wx_view = 1; lst_i = 0;
	wiresx_draw(1);
}
static void wiresx_connect(uint32_t room)
{
	if (!radio_ysf_wx(2, room, 0)) { toast(radio_tx_why()); return; }
	char t[32]; put_u(put_s(t, "Connecting to "), room, 5, '0'); toast(t);
}
static void wiresx_key(int k)
{
	if (k == K_P1 || k == K_P2) {		// the rooms: P1 all, P2 FCS; in the list P1 back 20, P2 the next 20
		if (!wx_view) { wiresx_ask(k == K_P1 ? 4 : 5, 1); return; }
		int s = WXL->done == 2 || !WXL->n ? wx_start : k == K_P2 ? wx_start + 20 : wx_start - 20;
		if (k == K_P2 && WXL->n && WXL->done != 2 && s > WXL->total) { toast("The last rooms"); return; }
		wiresx_ask(wx_kind, s); return;
	}
	if (wx_view) {
		if (list_key(k)) { wiresx_list_draw(); return; }
		if ((k == K_OK || k == K_HASH) && WXL->n) wiresx_connect(WXL->r[lst_i < WXL->n ? lst_i : 0].id);
		else if (k == K_STAR && radio_ysf_wx(3, 0, 0)) toast("Disconnecting...");
		return;
	}
	if (k >= K_0 && k <= K_9) { if (wx_n < 5) { wx_room_in = wx_room_in * 10 + (uint32_t)(k - K_0); wx_n++; } wiresx_draw(0); return; }
	if (k == K_HASH && wx_n == 3) {		// an FCS room by DTMF: "A" and its three digits
		char d[5] = { 'A', (char)('0' + wx_room_in / 100), (char)('0' + wx_room_in / 10 % 10), (char)('0' + wx_room_in % 10), 0 };
		if (!radio_ysf_dtmf(d)) { toast(radio_tx_why()); return; }
		toast("Linking the FCS room..."); wx_n = 0; wx_room_in = 0; wiresx_draw(0); return;
	}
	int cmd = k == K_OK ? 1 : k == K_HASH ? 2 : k == K_STAR ? 3 : 0;
	if (!cmd) return;
	if (cmd == 2 && wx_n != 5) { toast("5 digits: a room ID   3: FCS"); return; }
	if (!radio_ysf_wx(cmd, wx_room_in, 0)) { toast(radio_tx_why()); return; }
	toast(cmd == 1 ? "Searching the node..." : cmd == 2 ? "Connecting..." : "Disconnecting...");
	if (cmd == 2) { wx_n = 0; wx_room_in = 0; wiresx_draw(0); }
}
static int wiresx_back(void)
{
	if (wx_view) { wx_view = 0; wiresx_draw(1); return 1; }
	if (!wx_n) return 0;
	wx_n--; wx_room_in /= 10; wiresx_draw(0); return 1;
}
static void wiresx_tick(int ms)
{
	if (wx_view && !WXL->n && !WXL->done && wx_wait_ms < 20000 && (wx_wait_ms += ms) >= 20000) wiresx_draw(1);	// no answer
	if (WXL->seq != wxl_seen && wx_view) wiresx_draw(1);
	else if (ysf.wx_seq != wx_seen && !wx_view) wiresx_draw(0);
}

// ---- Network: the radio as a tiny IP host on the cable (net.h) ----
static uint32_t net_seen = 0xFFFFFFFF; static int net_was = -1;
static void net_draw(int full)
{
	char t[80], *p;
	if (full) {
		app_title("Network");
		gfx_round(CARD_X, 160, CARD_W, 98, 14, C_CARD, C_BG);
		gfx_text(&f_tiny, 14, 166, "ON THE COMPUTER", C_DIM, C_CARD);
		gfx_text(&f_tiny, 14, 184, "pppd <port> 115200 noauth local", C_TEXT, C_CARD);
		gfx_text(&f_tiny, 14, 200, "Browser: http://10.73.0.1", C_TEXT, C_CARD);
		gfx_text(&f_tiny, 14, 216, "Hamlib: NET rigctl 10.73.0.1:4532", C_TEXT, C_CARD);
		gfx_text(&f_tiny, 14, 232, "Full guide: the WaveX install page", C_DIM, C_CARD);
		gfx_text_c(&f_tiny, SAFE_W / 2, 268, "OK: Cable port to Network", C_DIM, C_BG);
	}
	int on = port_mode() == PORT_NET, up = on && net_up();
	gfx_round(CARD_X, 52, CARD_W, 98, 14, C_CARD, C_BG);
	gfx_text(&f_tiny, 14, 58, "LINK", C_DIM, C_CARD);
	gfx_text(&f_med, 14, 74, !on ? "Cable: not Network" : up ? "Connected" : "Waiting for PC", !on ? C_DIM : up ? C_GREEN : C_ORANGE, C_CARD);
	p = put_s(t, "Radio 10.73.0.1   "); put_s(p, up ? "PC .2" : "");
	gfx_text(&f_small, 14, 102, t, C_TEXT, C_CARD);
	p = put_s(t, "Requests "); put_u(p, net_hits(), 1, ' ');
	gfx_text(&f_small, 14, 124, t, C_DIM, C_CARD);
	net_seen = net_hits(); net_was = up;
}
static void net_key(int k)
{
	if (k == K_OK && port_mode() != PORT_NET) { port_set_mode(PORT_NET); toast("Cable port: Network"); net_draw(0); }
}

// ---- Flashlight: the screen all white at full light; any key ends it ----

// ---- Signal graph: dBm on this frequency over the last 20 s, even with the squelch shut (antenna pointing) ----
#define GR_X 6
#define GR_Y 96
#define GR_W 208
#define GR_H 150
static int gr_x, gr_scale_auto, gr_lo = -130, gr_hi = -40, gr_win = 3;	// window: 2, 5, 10, 20, 30 s
static const uint8_t gr_secs[5] = { 2, 5, 10, 20, 30 };
static int16_t gr_v[GR_W];
static int gr_y(int dbm) { int y = GR_Y + GR_H - 1 - (dbm - gr_lo) * (GR_H - 1) / (gr_hi - gr_lo); return y < GR_Y ? GR_Y : y > GR_Y + GR_H - 1 ? GR_Y + GR_H - 1 : y; }
static void graph_labels(void)
{
	char t[80];
	for (int d = -120; d <= -40; d += 20) if (d > gr_lo && d < gr_hi) {
		int y = gr_y(d);
		t[0] = '-'; put_u(t + 1, (uint32_t)-d, 1, ' '); gfx_text(&f_tiny, GR_X + 2, y - 14, t, C_DIM, C_CARD);
	}
}
static void graph_grid_col(int x)		// one column of the card with its grid lines (the sweep clears as it goes)
{
	int y0 = GR_Y;				// 1.5: the card between the grid dots, each pixel once (issue #74)
	for (int d = -40; d >= -120; d -= 20) if (d > gr_lo && d < gr_hi) {
		int y = gr_y(d);
		if (y > y0) gfx_fill(GR_X + x, y0, 1, y - y0, C_CARD);
		if (y >= y0) { gfx_fill(GR_X + x, y, 1, 1, C_GROUP); y0 = y + 1; }
	}
	if (y0 < GR_Y + GR_H) gfx_fill(GR_X + x, y0, 1, GR_Y + GR_H - y0, C_CARD);
}
static void graph_frame(void)
{
	gfx_round(GR_X - 2, GR_Y - 2, GR_W + 4, GR_H + 4, 6, C_CARD, C_BG);
	for (int d = -120; d <= -40; d += 20) if (d > gr_lo && d < gr_hi) gfx_fill(GR_X, gr_y(d), GR_W, 1, C_GROUP);
	graph_labels();
}
static void graph_draw(int full)
{
	char t[80], *p;
	int d = rf.dbm;
	if (full) {
		app_title("Signal graph");
		p = put_freq(t, rv.hz, 4); put_s(p, " MHz");
		gfx_text_c(&f_small, SAFE_W / 2, 52, t, C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 270, gr_scale_auto ? "OK: fixed scale   (auto now)" : "OK: auto scale   (fixed now)", C_DIM, C_BG);
		{ char w[80], *q = put_s(w, "Up/Down: "); q = put_u(q, gr_secs[gr_win], 1, ' '); put_s(q, " s across"); gfx_text_c(&f_tiny, SAFE_W / 2, 286, w, C_DIM, C_BG); }
		graph_frame();
		for (int i = 0; i < GR_W; i++) gr_v[i] = -200;
		gr_x = 0;
	}
	// the value now, big, on the right of the frequency line (1.5: painted once, not cleared first: issue #74)
	p = put_s(t, d < 0 ? "-" : ""); p = put_u(p, (uint32_t)(d < 0 ? -d : d), 1, ' '); put_s(p, " dBm");
	gfx_text_box(&f_med, 0, 70, SAFE_W, 24, (SAFE_W - gfx_text_w(&f_med, t)) / 2, 0, t, d > -80 ? C_GREEN : d > -105 ? C_ORANGE : C_TEXT, C_BG);
	if (full) return;
	// a sweep: this column drawn, the next few cleared (no full redraw, no flicker)
	gr_v[gr_x] = (int16_t)d;
	graph_grid_col((gr_x + 3) % GR_W);	// (1.5: the two before it were cleared already, the last times)
	int prev = gr_v[(gr_x + GR_W - 1) % GR_W], y = gr_y(d), y0 = prev > -200 ? gr_y(prev) : y;
	int top = y < y0 ? y : y0, h = (y < y0 ? y0 - y : y - y0) + 2;
	{	// 1.5: this column in one pass, the card and its grid dots round the trace (issue #74)
		color_t bar = d > -80 ? C_GREEN : d > -105 ? C_ORANGE : C_CYAN, run = 0; int rs = GR_Y, gy[5], ng = 0;
		for (int g = -120; g <= -40; g += 20) if (g > gr_lo && g < gr_hi) gy[ng++] = gr_y(g);
		for (int yy = GR_Y; yy <= GR_Y + GR_H; yy++) {
			color_t c = 0;
			if (yy < GR_Y + GR_H) { c = yy >= top && yy < top + h ? bar : C_CARD; if (c == C_CARD) for (int k = 0; k < ng; k++) if (gy[k] == yy) c = C_GROUP; }
			if (yy == GR_Y) run = c;
			else if (yy == GR_Y + GR_H || c != run) { gfx_fill(GR_X + gr_x, rs, 1, yy - rs, run); rs = yy; run = c; }
		}
		if (top + h > GR_Y + GR_H) gfx_fill(GR_X + gr_x, GR_Y + GR_H, 1, top + h - (GR_Y + GR_H), bar);	// (as before: the trace's last 2 rows)
	}
	gr_x = (gr_x + 1) % GR_W;
	if (gr_x == 36 || gr_x == 0) graph_labels();	// the sweep has passed the scale: put it back on top
	if (gr_scale_auto && gr_x == 0) {	// auto: the next sweep fitted to what this one saw
		int lo = 0, hi = -200;
		for (int i = 0; i < GR_W; i++) if (gr_v[i] > -200) { if (gr_v[i] < lo) lo = gr_v[i]; if (gr_v[i] > hi) hi = gr_v[i]; }
		if (hi > lo) { gr_lo = lo - 5; gr_hi = hi + 5 > gr_lo + 20 ? hi + 5 : gr_lo + 20; graph_frame(); }
	}
}

// ---- Tone: which CTCSS tone or DCS code the other station sends; OK keeps it ----
// (Copyright (C) 2026 Manuel - EA7JRS.) It tried the 50 tones one after another with the chip's tone squelch, which
// seldom got there in a short transmission, and knew no DCS. Now the flat discriminator audio goes to tonefind.c (the
// detector of the APRS LoRa+ app), which names the tone or the code in a second or two. Nothing is heard meanwhile.
// OK keeps what was found as the receive and the transmit tone or code (Settings > FM > CTCSS / DCS for one way only).
// saved.x[45] bit 0: DCS audio upside down (1.5: x[9] is a P25 scan system).
static uint32_t ts_ms;
static int ts_dbm = -160;
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the Tone app's second page (Down): the FT5DE's two-tone CTCSS pager
// (Yaesu EPCS). Your code (two of the 50 tones, either order) and the one you call; # pages, * answers with yours.
// While the page is open the radio listens for codes (nothing else is heard, as Yaesu's PAGER squelch)
static uint8_t tn_page, pg_field, pg_called; static uint16_t pg_seen;
static char *pg_put_code(char *p, const uint8_t *c) { p = put_u(p, c[0], 2, '0'); *p++ = ' '; return put_u(p, c[1], 2, '0'); }
static int pg_is(const uint8_t *c) { int lo = c[0] < c[1] ? c[0] : c[1], hi = c[0] < c[1] ? c[1] : c[0]; return tonefind.pair_n >= 2 && tonefind.pair_a == lo && tonefind.pair_b == hi; }
static void epcs_draw(int full)
{
	char t[80], *p;
	if (full) {
		app_title("Pager (2 tones)");
		gfx_text_c(&f_tiny, SAFE_W / 2, 238, "P1 P2: change  OK: next number", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 254, "#: page   *: answer with yours", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 286, "Up: tone scan", C_DIM, C_BG);
	}
	gfx_round(CARD_X, 52, CARD_W, 176, 14, C_CARD, C_BG);
	for (int r = 0; r < 2; r++) {
		const uint8_t *c = aprs_cfg.pager + 2 * r;
		gfx_text(&f_small, 18, 64 + 40 * r, r ? "Call" : "My code", C_DIM, C_CARD);
		for (int j = 0; j < 2; j++) {
			put_u(t, c[j], 2, '0');
			int sel = pg_field == 2 * r + j, x = 118 + 44 * j, y = 58 + 40 * r;
			if (sel) gfx_round(x - 4, y, 38, 28, 6, C_BLUE, C_CARD);
			gfx_text(&f_med, x, y + 2, t, C_TEXT, sel ? C_BLUE : C_CARD);
		}
		p = put_s(t, v_ctcss[c[0]]); p = put_s(p, " / "); p = put_s(p, v_ctcss[c[1]]); put_s(p, " Hz");
		gfx_text(&f_tiny, 18, 86 + 40 * r, t, C_DIM, C_CARD);
	}
	if (pg_called) { gfx_text_c(&f_med, SAFE_W / 2, 150, "CALLED", C_GREEN, C_CARD); gfx_text_c(&f_tiny, SAFE_W / 2, 182, "your code was heard", C_DIM, C_CARD); }
	else if (tonefind.pair_n >= 2) { uint8_t c[2] = { tonefind.pair_a, tonefind.pair_b }; p = put_s(t, "Heard code "); pg_put_code(p, c); gfx_text_c(&f_small, SAFE_W / 2, 156, t, C_CYAN, C_CARD); }
	else gfx_text_c(&f_small, SAFE_W / 2, 156, "Waiting for your code", C_DIM, C_CARD);
}
static void tone_draw(int full)
{
	char t[80], *p;
	if (tn_page) { epcs_draw(full); return; }
	if (full) {
		app_title("Tone");
		gfx_round(CARD_X, 52, CARD_W, 150, 14, C_CARD, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 222, "OK: keep (receive and transmit)", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 238, "Back: leave it   *: again", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 254, "#: DCS the other way up", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 270, "Nothing is heard while it listens", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 286, "Down: pager (two tones)", C_DIM, C_BG);	// (EA7JRS)
	}
	gfx_fill(12, 56, 198, 142, C_CARD);
	p = put_freq(t, rv.hz, 4); put_s(p, " MHz");
	gfx_text_c(&f_small, SAFE_W / 2, 60, t, C_DIM, C_CARD);
	if (tonefind.kind == 1) {
		gfx_text_c(&f_small, SAFE_W / 2, 92, "CTCSS found", C_GREEN, C_CARD);
		p = put_s(t, v_ctcss[tonefind.index]); put_s(p, " Hz");
		gfx_text_c(&f_big, SAFE_W / 2, 116, t, C_TEXT, C_CARD);
	} else if (tonefind.kind == 2) {
		gfx_text_c(&f_small, SAFE_W / 2, 92, "DCS found", C_GREEN, C_CARD);
		p = put_s(t, "D"); *p++ = (char)('0' + (tonefind.value >> 6)); *p++ = (char)('0' + ((tonefind.value >> 3) & 7)); *p++ = (char)('0' + (tonefind.value & 7)); *p++ = tonefind.inverted ? 'I' : 'N'; *p = 0;
		gfx_text_c(&f_big, SAFE_W / 2, 116, t, C_TEXT, C_CARD);
	} else if (ts_dbm < -112) {
		gfx_text_c(&f_small, SAFE_W / 2, 110, "Waiting for a signal", C_DIM, C_CARD);
	} else {
		gfx_text_c(&f_small, SAFE_W / 2, 92, "Listening", C_ORANGE, C_CARD);
		gfx_text_c(&f_small, SAFE_W / 2, 120, tonefind.windows >= 3 ? "No tone or code so far" : "Have them talk", C_DIM, C_CARD);
	}
	{	// the signal, as a bar from -125 to -65 dBm
		int w = (ts_dbm + 125) * 3; if (w < 0) w = 0; if (w > 180) w = 180;
		gfx_fill(20, 168, 180, 5, C_GROUP); gfx_fill(20, 168, w, 5, tonefind.kind ? C_GREEN : C_CYAN);
		p = put_fix(t, ts_dbm, 0); put_s(p, " dBm");
		gfx_text_c(&f_tiny, SAFE_W / 2, 178, t, C_DIM, C_CARD);
	}
}
static void tone_open(void)
{
	if (!radio_is_vfo()) radio_vfo(rv.hz);	// the VFO on this frequency: its tone is ours to change
	ts_ms = 0; ts_dbm = -160;
	tonefind_dcs_swap = saved.x[45] & 1;
	radio_tone_find(1);
}
static void tone_tick(uint32_t ms)
{
	static uint8_t shown; static uint16_t shown_w;
	if ((ts_ms += ms) < 250) return;
	ts_ms = 0;
	int d = rf_level();
	if (tn_page && tonefind.pair_n != pg_seen) {	// EA7JRS: the pager: your code heard
		pg_seen = tonefind.pair_n;
		if (pg_is(aprs_cfg.pager) && !pg_called) { pg_called = 1; chime(); led_unread |= 1; toast("Pager: you are called"); }
	}
	if (d != ts_dbm || tonefind.kind != shown || tonefind.windows != shown_w) { ts_dbm = d; shown = tonefind.kind; shown_w = tonefind.windows; tone_draw(0); }
}
static void tone_set(int tx, int rx, uint8_t v) { settings[tx].v = settings[rx].v = v; *slot(tx) = *slot(rx) = v; }
static void tone_leave(int keep)
{
	int kind = tonefind.kind, index = tonefind.index, inv = tonefind.inverted;
	radio_tone_find(0);
	if (!keep || !kind) return;		// (the finder never touched the VFO's own tones)
	if (kind == 1) { tone_set(SET_DCS, SET_RDCS, 0); tone_set(SET_TONE, SET_RTONE, (uint8_t)index); radio_set_tone(ctcss[index]); radio_set_rtone(ctcss[index]); }
	else { tone_set(SET_TONE, SET_RTONE, 0); tone_set(SET_DCS, SET_RDCS, (uint8_t)(index + 1 + (inv ? 104 : 0))); settings_apply(SET_DCS); settings_apply(SET_RDCS); }
	settings_dirty();
}
static void tone_key(int k)
{
	if (k == K_DOWN && !tn_page) { tn_page = 1; pg_called = 0; tonefind_reset(); tone_draw(1); return; }	// EA7JRS: the pager
	if (tn_page) {
		if (k == K_UP) { tn_page = 0; tone_draw(1); return; }
		if (k == K_OK) { pg_field = (uint8_t)((pg_field + 1) % 4); epcs_draw(0); return; }
		if (k == K_P1 || k == K_P2) {
			uint8_t *v = &aprs_cfg.pager[pg_field], *o = &aprs_cfg.pager[pg_field ^ 1];
			do { *v = (uint8_t)((*v + (k == K_P2 ? 0 : 48)) % 50 + 1); } while (*v == *o);	// (not the same tone twice)
			aprs_cfg_dirty(); epcs_draw(0); return;
		}
		if (k == K_HASH || k == K_STAR) {
			const uint8_t *c = aprs_cfg.pager + (k == K_HASH ? 2 : 0);
			radio_tone_find(0);
			toast(radio_pager_call(ctcss[c[0]], ctcss[c[1]]));
			radio_tone_find(1); pg_called = 0; tone_draw(1); return;
		}
		return;
	}
	if (k == K_STAR) tonefind_reset();
	else if (k == K_HASH) { saved.x[45] ^= 1; tonefind_dcs_swap = saved.x[45] & 1; settings_dirty(); tonefind_reset(); toast(saved.x[45] & 1 ? "DCS read upside down" : "DCS read as it comes"); }
	else return;
	tone_draw(0);
}

static void cwb_draw(int full); static void cwb_key_in(int k); static uint8_t mo_page;	// (cwb.inc: the CW beacon, the app's second page)
static void cwb_expand(char *out, int max, const char *in);	// (cwb.inc: {CALL} {LOC} {VBAT})
// ---- CW keyer (was "Morse"): four message memories, kept in flash. 1..4 send a memory on the air (FM 700 Hz tone, or
// A1A carrier in Mode CW); OK edits the one picked; {CALL} {LOC} {VBAT} expand as in the beacon. * is a practice group
// (five random letters, shown after). Down opens the CW beacon / fox (cwb.inc). Moved out of Tools into Settings > CW. ----
static char mo_txt[33]; static int mo_n, mo_tap = -1, mo_tapi, mo_wpm = 15; static uint32_t mo_tap_ms;
static char mo_quiz[8]; static int mo_show;
static uint8_t mo_sel, mo_edit;		// EA7JRS: the memory picked (0..3) and whether it is being edited
static const char *const mo_code[36] = { ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---", "-.-",
	".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-", "..-", "...-", ".--", "-..-", "-.--", "--..",
	"-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----." };
static char *cwmem(int i) { return (char *)&xplus()[XP_CWMEM + i * XP_CWMEM_LEN]; }	// EA7JRS: memory i's text (32 bytes)
static void morse_open(void) { mo_page = 0; mo_edit = 0; mo_n = 0; mo_txt[0] = 0; mo_tap = -1; mo_quiz[0] = 0; }	// EA7JRS: a fresh entry
static void morse_draw(int full)
{
	char t[80], *p;
	if (mo_page) { cwb_draw(full); return; }
	if (mo_edit) {					// editing the picked memory
		if (full) {
			app_title("CW memory");
			gfx_text_c(&f_tiny, SAFE_W / 2, 254, "Digits: type   *: insert {CALL}", C_DIM, C_BG);
			gfx_text_c(&f_tiny, SAFE_W / 2, 270, "OK: save   Back: delete", C_DIM, C_BG);
			gfx_text_c(&f_tiny, SAFE_W / 2, 286, "P1 P2: speed", C_DIM, C_BG);
		}
		gfx_round(CARD_X, 52, CARD_W, 190, 14, C_CARD, C_BG);
		p = put_s(t, "M"); p = put_u(p, (uint32_t)mo_sel + 1, 1, ' '); put_s(p, mo_n ? "" : "   (empty)");
		gfx_text_c(&f_small, SAFE_W / 2, 60, t, C_DIM, C_CARD);
		text_fit(&f_med, 16, 92, mo_n ? mo_txt : "Type a message", mo_n ? C_TEXT : C_DIM, C_CARD, 206);
		if (mo_n) {				// the code of the last letter, as dots and dashes
			char c = mo_txt[mo_n - 1]; int k = c >= 'A' && c <= 'Z' ? c - 'A' : c >= '0' && c <= '9' ? 26 + c - '0' : -1;
			if (k >= 0) gfx_text_c(&f_big, SAFE_W / 2, 150, mo_code[k], C_YELLOW, C_CARD);
		}
		return;
	}
	if (full) {
		app_title("CW keyer");
		gfx_text_c(&f_tiny, SAFE_W / 2, 254, "1-4: send on air   OK: edit", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 270, "P1 P2: speed   *: practice", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 286, "Down: CW beacon and fox", C_DIM, C_BG);
	}
	gfx_round(CARD_X, 52, CARD_W, 150, 14, C_CARD, C_BG);
	p = put_u(t, (uint32_t)mo_wpm, 1, ' '); put_s(p, " words a minute");
	gfx_text_c(&f_small, SAFE_W / 2, 56, t, C_DIM, C_CARD);
	for (int i = 0; i < XP_CWMEM_N; i++) {		// the four memories
		int y = 76 + i * 30, sel = i == mo_sel;
		color_t bg = sel ? C_GROUP : C_CARD;
		gfx_fill(12, y, 198, 29, bg);
		p = put_s(t, "M"); *put_u(p, (uint32_t)i + 1, 1, ' ') = 0;
		gfx_text(&f_small, 16, y + 6, t, sel ? C_GREEN : C_DIM, bg);
		const char *s = cwmem(i);
		text_fit(&f_small, 40, y + 6, s[0] ? s : "(empty)", s[0] ? C_TEXT : C_DIM, bg, 166);
	}
	if (mo_quiz[0]) gfx_text_c(&f_med, SAFE_W / 2, 214, mo_show ? mo_quiz : "? ? ? ? ?", mo_show ? C_GREEN : C_DIM, C_BG);
}
static int morse_send(const char *s, int air)	// plays (air: keys the radio, a tone instead of the mic); 0 refused
{
	uint32_t dot = 1200 / (uint32_t)mo_wpm;
	if (air) { if (!radio_ptt(1)) { toast(radio_tx_why()); return 0; } delay_ms(300); }
	for (; *s; s++) {
		wd_feed();		// 1.5: a long text at 5 wpm takes longer than the watchdog's 4 s (Settings > Watchdog)
		if (*s == ' ') { delay_ms(dot * 7); continue; }
		int k = *s >= 'A' && *s <= 'Z' ? *s - 'A' : *s >= '0' && *s <= '9' ? 26 + *s - '0' : -1;
		if (k < 0) continue;
		for (const char *c = mo_code[k]; *c; c++) {
			wd_feed();
			uint32_t len = *c == '-' ? dot * 3 : dot;
			if (air) { radio_cw_key(1); delay_ms(len); radio_cw_key(0); delay_ms(dot); }	// (EA7JRS: A1A in Mode CW)
			else { beep_tone(700, len); beep_tone(0, dot); }
		}
		if (air) delay_ms(dot * 2); else beep_tone(0, dot * 2);
	}
	if (air) { delay_ms(200); radio_ptt(0); } else beep_done();
	return 1;
}
static void morse_send_mem(int i)		// EA7JRS: a memory on the air, {CALL} / {LOC} / {VBAT} expanded as in the beacon
{
	const char *s = cwmem(i);
	if (!s[0]) { toast("Memory empty: OK to edit"); return; }
	char t[64]; cwb_expand(t, sizeof t, s);
	morse_send(t, 1);
	morse_draw(1);
}
static void morse_key(int k)
{
	if (mo_page) { cwb_key_in(k); return; }
	if (mo_edit) {					// ---- editing a memory ----
		if (k >= K_0 && k <= K_9) {
			static const char *const mt[10] = { " 0", "1", "ABC2", "DEF3", "GHI4", "JKL5", "MNO6", "PQRS7", "TUV8", "WXYZ9" };
			int d = k - K_0, n = (int)strlen(mt[d]);
			if (d == mo_tap && mo_tap_ms < 1000 && mo_n) { mo_tapi = (mo_tapi + 1) % n; mo_txt[mo_n - 1] = mt[d][mo_tapi]; }
			else if (mo_n < XP_CWMEM_LEN - 1) { mo_tapi = 0; mo_txt[mo_n++] = mt[d][0]; mo_txt[mo_n] = 0; }
			mo_tap = d; mo_tap_ms = 0; morse_draw(0); return;
		}
		mo_tap = -1;
		if (k == K_STAR) {			// insert {CALL} (expands to the callsign when sent)
			for (const char *c = "{CALL}"; *c && mo_n < XP_CWMEM_LEN - 1; c++) mo_txt[mo_n++] = *c;
			mo_txt[mo_n] = 0; morse_draw(0); return;
		}
		if (k == K_P1 || k == K_P2) { mo_wpm = k == K_P2 ? (mo_wpm < 30 ? mo_wpm + 1 : 30) : (mo_wpm > 5 ? mo_wpm - 1 : 5); morse_draw(0); return; }
		if (k == K_OK) {			// save the memory to flash
			char *m = cwmem(mo_sel); int i = 0;
			for (; i < XP_CWMEM_LEN - 1 && mo_txt[i]; i++) m[i] = mo_txt[i];
			m[i] = 0; xplus_later();
			mo_edit = 0; morse_draw(1); toast("Memory saved");
			return;
		}
		return;
	}
	mo_tap = -1;					// ---- browsing the memories ----
	if (k == K_DOWN) { if (mo_sel < XP_CWMEM_N - 1) { mo_sel++; morse_draw(1); } else { mo_page = 1; cwb_draw(1); } return; }
	if (k == K_UP) { if (mo_sel) { mo_sel--; morse_draw(1); } return; }
	if (k >= K_1 && k <= K_4) { morse_send_mem(k - K_1); return; }	// 1..4 send that memory on the air
	if (k == K_OK) {				// edit the picked memory (load it into the buffer)
		const char *m = cwmem(mo_sel); mo_n = 0;
		while (m[mo_n] && mo_n < XP_CWMEM_LEN - 1) { mo_txt[mo_n] = m[mo_n]; mo_n++; } mo_txt[mo_n] = 0;
		mo_edit = 1; mo_tap = -1; morse_draw(1); return;
	}
	if (k == K_HASH) { morse_send_mem(mo_sel); return; }
	if (k == K_P1 || k == K_P2) { mo_wpm = k == K_P2 ? (mo_wpm < 30 ? mo_wpm + 1 : 30) : (mo_wpm > 5 ? mo_wpm - 1 : 5); morse_draw(1); return; }
	if (k == K_STAR) {			// practice: listen first, then * again shows them
		if (mo_quiz[0] && !mo_show) { mo_show = 1; morse_draw(0); return; }
		for (int i = 0; i < 5; i++) mo_quiz[i] = (char)('A' + (board_ticks() >> (3 + i * 3)) % 26);
		mo_quiz[5] = 0; mo_show = 0; morse_draw(0);
		char g[12]; int n = 0; for (int i = 0; i < 5; i++) { g[n++] = mo_quiz[i]; } g[n] = 0;
		morse_send(g, 0);
		return;
	}
}
static int morse_back(void)
{
	if (mo_page) { mo_page = 0; morse_draw(1); return 1; }	// EA7JRS: the beacon page -> the keyer
	if (mo_edit) {						// editing: delete a char, or leave the editor when empty
		if (mo_n) { mo_txt[--mo_n] = 0; morse_draw(0); }
		else { mo_edit = 0; morse_draw(1); }
		return 1;
	}
	return 0;						// browsing: let ui.c leave the app
}
