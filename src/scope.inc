// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: upgraded 101-point band scope with fast gfx_row waterfall, adaptive IF filter, live listen on marker,
// dynamic auto-range scale, infinite Max Hold, differential marker (df / dB), and RF attenuator. Included by ui.c.
static const uint32_t spans[] = { 1000, 2000, 5000, 10000, 20000, 40000 };	// step between 101 points (half = 50 * step)
static const char *const span_names[] = { "50 kHz", "100 kHz", "250 kHz", "500 kHz", "1 MHz", "2 MHz" };
#define NSPANS ((int)(sizeof spans / sizeof spans[0]))
static int span_i = 2, scope_seen;
#define SC_W 2			// 2 px per bin -> 101 * 2 = 202 px
#define SC_X 9			// 9..211 inside card (6..214)
#define SC_Y 54
#define SC_H 70			// spectrum height
#define SC_SCALE_Y (SC_Y + SC_H + 2)
#define WF_Y (SC_SCALE_Y + 14)
#define WF_ROWS 64		// waterfall: 64 rows, newest on top
// EA7JRS: 4 bits a point (16 colours over the 55 dB shown), two points a byte: half the RAM (it was 6464 bytes, and
// the stack lives in what RAM is left: tools/stack_depth.sh)
#define WF_COLS ((SCOPE_N + 1) / 2)
static uint8_t wf[WF_ROWS][WF_COLS] __attribute__((aligned(4)));
static inline int wf_get(const uint8_t *row, int i) { return (i & 1 ? row[i >> 1] >> 4 : row[i >> 1] & 15) * 17; }	// 0..255
static inline void wf_put(uint8_t *row, int i, int v) { v = (v + 8) / 17; if (i & 1) row[i >> 1] = (uint8_t)((row[i >> 1] & 15) | v << 4); else row[i >> 1] = (uint8_t)((row[i >> 1] & 0xF0) | v); }
static int wf_top, wf_n;
static int16_t sc_cur[SCOPE_N], sc_hold[SCOPE_N];
static int16_t sc_noise = -125;
static int8_t sc_mk = SCOPE_N / 2, sc_ref = -1;	// marker and differential reference (-1 off)
static uint8_t sc_pause, sc_have, sc_listen, sc_maxhold, sc_autoscale;

static color_t wf_color(int v)	// 0..255 -> dark blue, cyan, green, yellow, red
{
	if (v < 64) return RGB(0, 0, 40 + v * 2);
	if (v < 128) return RGB(0, (v - 64) * 4, 168);
	if (v < 192) return RGB((v - 128) * 4, 255, 168 - (v - 128) * 2);
	return RGB(255, 255 - (v - 192) * 4, 40);
}
static int sc_y(int d)
{
	int bot = sc_autoscale ? (sc_noise - 5) : -130;
	int rng = sc_autoscale ? 55 : 90;
	int h = (d - bot) * SC_H / rng;
	return SC_Y + SC_H - (h < 0 ? 0 : h > SC_H ? SC_H : h);
}
static int sc_seg(int d)
{
	if (d >= -93) { int s = 8 + (d + 93) / 10; return s > 14 ? 14 : s; }
	int s = 8 - (-93 - d + 5) / 6;
	return s < 0 ? -1 : s;
}
static char *put_slevel(char *p, int d)
{
	int s = sc_seg(d);
	*p++ = 'S';
	if (s <= 8) { *p++ = (char)('1' + (s < 0 ? -1 : s)); *p = 0; return p; }
	*p++ = '9'; *p++ = '+'; return put_u(p, (uint32_t)((s - 8) * 10), 1, ' ');
}
static uint32_t sc_hz(int i)
{
	int64_t hz = (int64_t)scope_center() + (int64_t)(i - SCOPE_N / 2) * (int64_t)scope_step();
	int64_t hi = (int64_t)rf_rx_max();
	return (uint32_t)(hz < 16000000LL ? 16000000LL : hz > hi ? hi : hz);
}
static int sc_signal(int i)
{
	int d = sc_cur[i];
	if (d < sc_noise + 10) return 0;
	return (i == 0 || d >= sc_cur[i - 1]) && (i == SCOPE_N - 1 || d > sc_cur[i + 1]);
}
static void scope_restart(void)
{
	sc_listen = 0;
	scope_start(scope_center(), spans[span_i]);
	for (int i = 0; i < SCOPE_N; i++) sc_hold[i] = sc_cur[i] = -160;
	sc_have = 0; wf_n = 0; sc_ref = -1;
}
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the zone's channels that fall in the window, a green tick over the
// spectrum at each (its name under the marker); and about where the squelch holds, a dotted green line: the level
// rf.c keeps an open squelch open at, over this window's own noise floor (FM: 6 + 2 dB a step; AM: -105 dBm + 2 dB a
// step). The FM squelch opens by the noise reading, not by level, so it is a guide, not the exact point
static uint8_t sc_ch[SCOPE_N];		// 0 none, or the channel's position in the zone + 1 (the first 255)
static uint32_t sc_ch_at, sc_ch_step; static int16_t sc_ch_zone = -1;
static void scope_marks(void)
{
	uint32_t lo = sc_hz(0), st = scope_step();
	int z = radio_zone(), n = zone_len(z);
	if (lo == sc_ch_at && st == sc_ch_step && z == sc_ch_zone) return;
	sc_ch_at = lo; sc_ch_step = st; sc_ch_zone = (int16_t)z;
	memset(sc_ch, 0, sizeof sc_ch);
	for (int i = 0; i < n && i < 255; i++) {
		uint32_t hz = zone_chan(z, i)->rx;
		if (hz + st / 2 < lo) continue;
		uint32_t k = (hz + st / 2 - lo) / st;
		if (k < SCOPE_N && !sc_ch[k]) sc_ch[k] = (uint8_t)(i + 1);
	}
}
static int sc_sq_dbm(void)	// about where the squelch holds, or 0: none to show
{
	if (!rv.sq || !sc_have) return 0;
	return rf_is_am(scope_center()) ? -105 + 2 * rv.sq : sc_noise + 6 + 2 * rv.sq;
}
static void scope_bars(void)
{
	scope_marks();
	for (int i = 0; i < SCOPE_N; i++) {
		int d = sc_cur[i], y = sc_y(d), x = SC_X + i * SC_W, s = sc_seg(d);
		gfx_fill(x, SC_Y, SC_W, y - SC_Y, C_CARD);
		if (y < SC_Y + SC_H) gfx_fill(x, y, SC_W, SC_Y + SC_H - y, s < 0 ? C_SEP : s_col[s]);
		int hy = sc_y(sc_hold[i]);
		if (sc_hold[i] > d + 2 && hy < SC_Y + SC_H) gfx_fill(x, hy, SC_W, 1, sc_maxhold ? C_CYAN : C_TEXT);
	}
	static const int8_t sp[5] = { -117, -105, -93, -73, -53 };
	static const char *const sl[5] = { "5", "7", "9", "+20", "+40" };
	for (int k = 0; k < 5; k++) {
		int y = sc_y(sp[k]);
		if (y <= SC_Y + 6 || y >= SC_Y + SC_H - 2) continue;
		for (int i = 0; i < SCOPE_N; i += 2) if (sc_y(sc_cur[i]) > y) gfx_fill(SC_X + i * SC_W, y, 1, 1, C_SEP);
		tiny_num(SC_X + 1, y - 6, sl[k], k == 2 ? s_col[8] : C_DIM);
	}
	int ny = sc_y(sc_noise);
	if (ny > SC_Y && ny < SC_Y + SC_H) {
		for (int i = 0; i < SCOPE_N; i += 2) if (sc_y(sc_cur[i]) > ny) gfx_fill(SC_X + i * SC_W, ny, 2, 1, C_GRAY);
	}
	for (int i = 0; i < SCOPE_N; i++) if (sc_ch[i]) gfx_fill(SC_X + i * SC_W, SC_Y, SC_W, 4, C_GREEN);	// (EA7JRS: the channels)
	int qd = sc_sq_dbm(), qy = qd ? sc_y(qd) : 0;
	if (qd && qy > SC_Y + 6 && qy < SC_Y + SC_H - 2) {
		for (int i = 0; i < SCOPE_N; i += 3) if (sc_y(sc_cur[i]) > qy) gfx_fill(SC_X + i * SC_W, qy, 2, 1, C_GREEN);
		static const uint8_t sq_px[2][5] = { { 7, 8, 6, 1, 14 }, { 6, 9, 9, 10, 5 } };	// "SQ", 4 x 5
		for (int c = 0; c < 2; c++) for (int r = 0; r < 5; r++) for (int k = 0; k < 4; k++)
			if (sq_px[c][r] >> (3 - k) & 1) gfx_fill(SC_X + SCOPE_N * SC_W - 11 + c * 5 + k, qy - 7 + r, 1, 1, C_GREEN);
	}
	if (sc_ref >= 0 && sc_ref < SCOPE_N) {		// differential reference marker (cyan)
		int rx = SC_X + sc_ref * SC_W;
		for (int y = SC_Y; y < SC_Y + SC_H; y += 3) gfx_fill(rx, y, 2, 1, C_CYAN);
	}
	int mx = SC_X + sc_mk * SC_W;			// active marker (amber)
	for (int y = SC_Y; y < SC_Y + SC_H; y += 3) gfx_fill(mx, y, 2, 1, C_ORANGE);
}
static void scope_scale(void)
{
	char t[16];
	gfx_fill(10, SC_SCALE_Y, 202, 13, C_CARD);
	for (int k = 0; k < 5; k++) gfx_fill(SC_X + k * 50, SC_SCALE_Y, 1, k == 2 ? 4 : 2, C_DIM);
	if (sc_ref >= 0 && sc_ref < SCOPE_N) gfx_fill(SC_X + sc_ref * SC_W, SC_SCALE_Y, 2, 2, C_CYAN);
	gfx_fill(SC_X + sc_mk * SC_W, SC_SCALE_Y, 2, 2, C_ORANGE);
	put_freq(t, sc_hz(0), 3); gfx_text(&f_tiny, 12, SC_SCALE_Y + 1, t, C_DIM, C_CARD);
	put_freq(t, scope_center(), 3); gfx_text_c(&f_tiny, SAFE_W / 2, SC_SCALE_Y + 1, t, C_CYAN, C_CARD);
	put_freq(t, sc_hz(SCOPE_N - 1), 3); gfx_text_r(&f_tiny, 210, SC_SCALE_Y + 1, t, C_DIM, C_CARD);
}
static void scope_waterfall(void)	// single gfx_row() per line: 64 SPI writes instead of 2624+
{
	color_t line_px[SCOPE_N * SC_W];
	for (int r = 0; r < wf_n; r++) {
		const uint8_t *row = wf[(wf_top + r) % WF_ROWS];
		for (int i = 0; i < SCOPE_N; i++) {
			color_t c = wf_color(wf_get(row, i));
			line_px[i * 2] = c; line_px[i * 2 + 1] = c;
		}
		gfx_row(SC_X, WF_Y + r, line_px, SCOPE_N * SC_W);
	}
	if (wf_n < WF_ROWS) gfx_fill(SC_X, WF_Y + wf_n, SCOPE_N * SC_W, WF_ROWS - wf_n, C_CARD);
	gfx_fill(SC_X, WF_Y + WF_ROWS, SCOPE_N * SC_W, 3, C_CARD);
	if (sc_ref >= 0 && sc_ref < SCOPE_N) gfx_fill(SC_X + sc_ref * SC_W, WF_Y + WF_ROWS, 2, 3, C_CYAN);
	gfx_fill(SC_X + sc_mk * SC_W, WF_Y + WF_ROWS, 2, 3, C_ORANGE);
}
static void scope_info(void)
{
	char t[56], *p;
	int d = sc_cur[sc_mk], n = 0;
	for (int i = 0; i < SCOPE_N; i++) n += sc_signal(i);
	gfx_fill(0, 214, SAFE_W, 36, C_BG);
	p = put_freq(t, sc_hz(sc_mk), 4); p = put_s(p, "  ");
	if (sc_have) { p = put_slevel(p, d); p = put_s(p, " "); p = put_fix(p, d, 0); put_s(p, "dBm"); } else put_s(p, "...");
	gfx_text_c(&f_small, SAFE_W / 2, 214, t, sc_listen ? C_GREEN : sc_have && sc_seg(d) >= 0 ? s_col[sc_seg(d)] : C_TEXT, C_BG);
	if (sc_ref >= 0 && sc_ref < SCOPE_N && sc_have) {
		int32_t df = (int32_t)((int64_t)sc_hz(sc_mk) - (int64_t)sc_hz(sc_ref)) / 1000;
		int32_t dd = d - sc_cur[sc_ref];
		p = put_s(t, "dF "); *p++ = df < 0 ? '-' : '+'; p = put_u(p, (uint32_t)(df < 0 ? -df : df), 1, ' '); p = put_s(p, "k  dB ");
		*p++ = dd < 0 ? '-' : '+'; p = put_u(p, (uint32_t)(dd < 0 ? -dd : dd), 1, ' ');
		if (rf_atten_on()) put_s(p, " ATT");
		gfx_text_c(&f_tiny, SAFE_W / 2, 234, t, C_CYAN, C_BG);
		return;
	}
	if (sc_ch[sc_mk]) {		// (EA7JRS: the marker on a channel of the zone: its name)
		p = put_s(t, sc_listen ? "LISTEN  " : sc_pause ? "PAUSE  " : ""); p = put_s(p, zone_chan(radio_zone(), sc_ch[sc_mk] - 1)->name); p = put_s(p, "  +/-"); put_s(p, span_names[span_i]);
		gfx_text_c(&f_tiny, SAFE_W / 2, 234, t, C_GREEN, C_BG);
		return;
	}
	p = put_s(t, sc_listen ? "LISTEN " : sc_pause ? "PAUSE " : "+/-"); p = put_s(p, span_names[span_i]);
	if (sc_maxhold) p = put_s(p, " MAX");
	if (sc_autoscale) p = put_s(p, " AUTO");
	if (rf_atten_on()) p = put_s(p, " ATT");
	p = put_s(p, " "); p = put_u(p, (uint32_t)n, 1, ' '); put_s(p, "sig");
	gfx_text_c(&f_tiny, SAFE_W / 2, 234, t, sc_listen ? C_GREEN : sc_pause ? C_ORANGE : C_DIM, C_BG);
}
static void scope_draw_part(int full)
{
	if (full) {
		app_title("Scope");
		gfx_round(CARD_X, SC_Y - 4, CARD_W, WF_Y + WF_ROWS + 6 - (SC_Y - 4), 12, C_CARD, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 254, "* # knob: mk  2: listen  OK: VFO", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 270, "P1/2: sig  1/3: span  4: zoom  5: ctr", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 286, "6: ref  7: ATT  8: max  9: clr  0: pause", C_DIM, C_BG);
		scope_waterfall();
	}
	scope_bars();
	scope_scale();
	scope_info();
}
static void scope_sweep(void)
{
	if (sc_pause || sc_listen) return;
	int16_t s[SCOPE_N];
	for (int i = 0; i < SCOPE_N; i++) {
		sc_cur[i] = s[i] = scope_dbm[i];
		if (sc_maxhold) { if (s[i] > sc_hold[i]) sc_hold[i] = s[i]; }
		else sc_hold[i] = (int16_t)(sc_hold[i] - 1 > s[i] ? sc_hold[i] - 1 : s[i]);
	}
	for (int i = 1; i < SCOPE_N; i++) { int16_t v = s[i]; int j = i; while (j > 0 && s[j - 1] > v) { s[j] = s[j - 1]; j--; } s[j] = v; }
	int med = s[SCOPE_N / 2];
	sc_noise = (int16_t)(sc_have ? (3 * sc_noise + med) / 4 : med); sc_have = 1;
	wf_top = (wf_top + WF_ROWS - 1) % WF_ROWS;
	for (int i = 0; i < SCOPE_N; i++) { int v = (sc_cur[i] - sc_noise + 5) * 255 / 55; wf_put(wf[wf_top], i, v < 0 ? 0 : v > 255 ? 255 : v); }
	if (wf_n < WF_ROWS) wf_n++;
	scope_waterfall();
	scope_draw_part(0);
}
static void scope_open(void) { scope_seen = 0; sc_pause = 0; sc_listen = 0; sc_ref = -1; sc_mk = SCOPE_N / 2; scope_start(rv.hz, spans[span_i]); scope_restart(); }
static int scope_key(int k)
{
	if (k == K_UP || k == K_DOWN) {
		int64_t nc = (int64_t)scope_center() + (int64_t)(k == K_UP ? 25 : -25) * (int64_t)spans[span_i];
		int64_t hi = (int64_t)rf_rx_max();
		if (nc < 16000000LL) nc = 16000000LL; else if (nc > hi) nc = hi;
		scope_start((uint32_t)nc, spans[span_i]); scope_restart(); sc_pause = 0;
	}
	else if (k == K_1 || k == K_3) {
		uint32_t hz = sc_hz(sc_mk);
		int ni = span_i + (k == K_3 ? 1 : -1);
		if (ni < 0 || ni >= NSPANS) return 0;
		span_i = ni; scope_start(hz, spans[span_i]); scope_restart(); sc_mk = SCOPE_N / 2; sc_pause = 0;
	}
	else if (k == K_2) {
		sc_listen ^= 1;
		if (sc_listen) { sc_pause = 0; scope_listen(sc_hz(sc_mk)); }
		else scope_resume();
	}
	else if (k == K_4) { sc_autoscale ^= 1; }
	else if (k == K_5) { uint32_t hz = sc_hz(sc_mk); scope_start(hz, spans[span_i]); scope_restart(); sc_mk = SCOPE_N / 2; sc_pause = 0; }
	else if (k == K_6) { sc_ref = (sc_ref == sc_mk) ? -1 : sc_mk; }
	else if (k == K_7) { rf_atten(!rf_atten_on()); if (sc_listen) scope_listen(sc_hz(sc_mk)); else scope_resume(); toast(rf_atten_on() ? "Attenuator on" : "Attenuator off"); }
	else if (k == K_8) { sc_maxhold ^= 1; toast(sc_maxhold ? "Max hold: infinite" : "Max hold: decay"); }
	else if (k == K_9) { for (int i = 0; i < SCOPE_N; i++) sc_hold[i] = sc_cur[i]; toast("Peaks cleared"); }
	else if (k == K_STAR || k == K_HASH) {
		int m = sc_mk + (k == K_HASH ? 1 : -1);
		if (m < 0 || m >= SCOPE_N) return 0;
		sc_mk = (int8_t)m;
		if (sc_listen) scope_listen(sc_hz(sc_mk));
	}
	else if (k == K_P1 || k == K_P2) {
		for (int n = 1; n < SCOPE_N; n++) {
			int i = (sc_mk + (k == K_P2 ? n : SCOPE_N - n)) % SCOPE_N;
			if (sc_signal(i)) { sc_mk = (int8_t)i; if (sc_listen) scope_listen(sc_hz(sc_mk)); break; }
		}
	}
	else if (k == K_0) {
		if (sc_listen) { sc_listen = 0; scope_resume(); }
		sc_pause ^= 1;
	}
	else if (k == K_OK) {
		uint32_t hz = sc_hz(sc_mk);
		int was = vfo_clean();
		sc_listen = 0; rf_atten(0); scope_stop(); radio_vfo(hz); screen = S_HOME; home_draw(); vfo_clean_note(was);
		return 1;
	}
	else return 0;
	if (k == K_STAR || k == K_HASH || k == K_P1 || k == K_P2 || k == K_0 || k == K_2 || k == K_4 || k == K_6 || k == K_7 || k == K_8 || k == K_9) {
		scope_bars(); scope_scale(); scope_info();
		gfx_fill(SC_X, WF_Y + WF_ROWS, SCOPE_N * SC_W, 3, C_CARD);
		if (sc_ref >= 0 && sc_ref < SCOPE_N) gfx_fill(SC_X + sc_ref * SC_W, WF_Y + WF_ROWS, 2, 3, C_CYAN);
		gfx_fill(SC_X + sc_mk * SC_W, WF_Y + WF_ROWS, 2, 3, C_ORANGE);
	} else scope_draw_part(1);
	return 0;
}
