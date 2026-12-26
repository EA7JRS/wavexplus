// SPDX-License-Identifier: GPL-3.0-or-later
// Modifications Copyright (C) 2026 Manuel - EA7JRS
// EA7JRS: the TETRA app (receive only), on the 32 kHz tap, with M17Forge's receiver (src/tetra). Screens: the network
// and call, a menu, the groups, the encryption key, Search and Memories. Included by ui.c. Section A only (the tap).
// Tune the VFO to a TETRA carrier (390-430 MHz) first, as the other receive apps.
enum { TV_MAIN, TV_MENU, TV_GROUPS, TV_KEY, TV_SEARCH, TV_MEM };
static uint8_t tv, tv_menu, tv_sel, tv_top;
static uint8_t tk_hex[20], tk_pos, tk_alg;		// the encryption key being typed, and its cipher (1 TEA1..3 TEA3)
static uint32_t tv_num; static uint8_t tv_num_n;	// a group or frequency being typed
#define TETRA_MEM_N 8

static int tetra_ok(void) { return rf.section == 'A'; }
static void tetra_key_load(void);	// the 32 kHz tap runs on the classic RF section

static void tetra_bar(int x, int y, int pct, color_t col)	// a 20-cell quality bar
{
	for (int i = 0; i < 20; i++) gfx_fill(x + i * 8, y, 6, 12, i < pct / 5 ? col : C_GROUP);
}

static void tetra_main_draw(void)
{
	const radio_wtap_t *w = &radio_wtap; char t[48], *p;
	uint16_t hmcc = 0; int here = radio_tetra_here(&hmcc);	// EA7JRS: roaming by location — the MCC where I am, from the GPS fix
	app_title("TETRA");
	if (!tetra_ok()) { gfx_round(CARD_X, 60, CARD_W, 60, 12, C_CARD, C_BG);
		gfx_text_c(&f_small, SAFE_W / 2, 78, "Not on this radio", C_ORANGE, C_CARD);
		gfx_text_c(&f_tiny, SAFE_W / 2, 98, "TETRA needs RF section A", C_DIM, C_CARD);
		gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H, "Back: leave", C_DIM, C_BG); return; }
	gfx_round(CARD_X, 52, CARD_W, 120, 12, C_CARD, C_BG);
	if (w->cell) {
		p = put_s(t, "MCC "); put_u(p, w->mcc, 1, ' ');
		gfx_text(&f_small, 16, 60, t, here ? (hmcc == w->mcc ? C_GREEN : C_ORANGE) : C_CYAN, C_CARD);	// EA7JRS: green = cell matches where I am, amber = roaming
		p = put_s(t, "MNC "); put_u(p, w->mnc, 1, ' '); gfx_text(&f_small, 120, 60, t, C_CYAN, C_CARD);
		p = put_s(t, "LA "); put_u(p, w->la, 1, ' '); gfx_text(&f_small, 16, 80, t, C_TEXT, C_CARD);
		p = put_s(t, "CC "); put_u(p, w->cc, 1, ' '); gfx_text(&f_small, 86, 80, t, C_TEXT, C_CARD);
		{ const char *op = radio_tetra_operator(w->mcc, w->mnc); const char *co = op ? op : radio_tetra_country(w->mcc);
		  if (co) gfx_text_r(&f_small, 204, 80, co, C_CYAN, C_CARD);
		  else if (w->main_hz) { p = put_u(t, w->main_hz / 1000000u, 1, ' '); *p++ = '.'; put_u(p, w->main_hz / 100u % 10000u, 4, '0'); gfx_text_r(&f_small, 204, 80, t, C_TEXT, C_CARD); } }
	} else gfx_text(&f_small, 16, 60, w->lock ? "Reading the network..." : "No cell yet", C_DIM, C_CARD);
	if (here) {	// EA7JRS: where I am and the TETRA networks to expect there
		const char *op = radio_tetra_operator(hmcc, w->mnc), *co = radio_tetra_country(hmcc);
		p = put_s(t, "Here: "); if (co) { p = put_s(p, co); *p++ = ' '; } p = put_u(p, hmcc, 1, ' ');
		if (op) { *p++ = ' '; p = put_s(p, op); } *p = 0;
		gfx_text_c(&f_tiny, SAFE_W / 2, 92, t, C_DIM, C_CARD);
	} else gfx_text_c(&f_tiny, SAFE_W / 2, 92, "Here: no GPS fix", C_DIM, C_CARD);
	gfx_text(&f_tiny, 16, 104, "RX", C_DIM, C_CARD);
	tetra_bar(44, 103, w->quality <= 100 ? w->quality : 0, w->quality > 80 ? C_GREEN : C_ORANGE);
	if (w->quality <= 100) { p = put_u(t, w->quality, 1, ' '); *p++ = '%'; *p = 0; gfx_text_r(&f_tiny, 204, 104, t, C_GREEN, C_CARD); }
	gfx_text(&f_small, 16, 122, "Air", C_DIM, C_CARD);
	gfx_text_r(&f_small, 204, 122, w->air_enc ? (w->key ? (w->key_bad ? "wrong key" : "decoding") : "encrypted") : "clear",
		   w->air_enc ? (w->key && !w->key_bad ? C_GREEN : C_ORANGE) : C_GREEN, C_CARD);
	if (w->ssi) {
		p = put_s(t, "Call "); put_u(p, w->ssi, 1, ' '); gfx_text(&f_med, 16, 142, t, w->enc ? C_ORANGE : w->playing ? C_GREEN : C_TEXT, C_CARD);
		if (w->party) { p = put_s(t, "from "); put_u(p, w->party, 1, ' '); gfx_text(&f_tiny, 16, 160, t, C_DIM, C_CARD); }
	} else gfx_text(&f_med, 16, 142, "No call", C_DIM, C_CARD);
	// voice note
	gfx_text_c(&f_tiny, SAFE_W / 2, 182, radio_wtap.voice ? "Voice on" : "Voice: no ETSI tables (web installer)",
		   radio_wtap.voice ? C_GREEN : C_ORANGE, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H - 15, "OK: menu   *: key   #: search", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H, "Back: leave TETRA", C_DIM, C_BG);
}

static const char *const tv_menu_items[] = { "Groups", "Encryption key", "Search", "Memories", "Private calls", "Hear" };
#define TV_MENU_N 6
static void tetra_menu_draw(void)
{
	app_title("TETRA menu");
	for (int i = 0; i < TV_MENU_N; i++) {
		int y = 56 + i * 38; int sel = i == tv_menu;
		if (sel) gfx_round(12, y, 216, 34, 8, C_SELBG, C_BG);
		gfx_text(&f_small, 24, y + 9, tv_menu_items[i], sel ? C_CYAN : C_TEXT, sel ? C_SELBG : C_BG);
		if (i == 4) gfx_text_r(&f_small, 216, y + 9, radio_wtap.marks & 2 ? "on" : "off", C_DIM, sel ? C_SELBG : C_BG);	// marks bit 1: private (sim/view)
		if (i == 5) gfx_text_r(&f_small, 216, y + 9, radio_wtap.filter ? "marked" : "all", C_DIM, sel ? C_SELBG : C_BG);
	}
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H, "OK: open   Up/Dn: move   Back: TETRA", C_DIM, C_BG);
}

static void tetra_groups_draw(void)
{
	app_title("Groups");
	tetra_heard_t g; int any = 0;
	for (int i = 0; i < 6; i++) {
		int idx = tv_top + i; if (!radio_tetra_group(idx, &g)) break; any = 1;
		int y = 56 + i * 38, sel = idx == tv_sel; char t[20], *p;
		if (sel) gfx_round(12, y, 216, 34, 8, C_SELBG, C_BG);
		p = t; if (g.mark) { *p++ = '*'; *p++ = ' '; } put_u(p, g.ssi, 1, ' ');
		gfx_text(&f_med, 22, y + 7, t, g.mark ? C_GREEN : g.before ? C_DIM : C_TEXT, sel ? C_SELBG : C_BG);
		if (g.enc) gfx_text_r(&f_small, 216, y + 10, "enc", C_ORANGE, sel ? C_SELBG : C_BG);
		else if (g.before && !g.heard) gfx_text_r(&f_small, 216, y + 10, "old", C_DIM, sel ? C_SELBG : C_BG);
	}
	if (!any) gfx_text_c(&f_small, SAFE_W / 2, 100, "No groups heard yet", C_DIM, C_BG);
	if (tv_num_n) { char t[16], *p = put_s(t, "Add "); put_u(p, tv_num, 1, ' '); gfx_text_c(&f_small, SAFE_W / 2, 250, t, C_CYAN, C_BG); }
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H - 15, radio_wtap.filter ? "Hear: marked" : "Hear: all", C_CYAN, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H, "OK: mark   0-9 #: add   *: hear   Back", C_DIM, C_BG);
}

static const char *const tk_alg_name[] = { "none", "TEA1", "TEA2", "TEA3" };
static void tetra_key_draw(void)
{
	char t[48], *p; app_title("Encryption key");
	gfx_round(CARD_X, 56, CARD_W, 92, 12, C_CARD, C_BG);
	if (radio_wtap.cell) {
		p = put_s(t, "Network "); p = put_u(p, radio_wtap.mcc, 1, ' '); *p++ = '/'; p = put_u(p, radio_wtap.mnc, 1, ' ');
		const char *op = radio_tetra_operator(radio_wtap.mcc, radio_wtap.mnc); const char *co = op ? op : radio_tetra_country(radio_wtap.mcc);
		if (co) { p = put_s(p, " ("); p = put_s(p, co); *p++ = ')'; }
		*p = 0; gfx_text_c(&f_tiny, SAFE_W / 2, 64, t, C_DIM, C_CARD);
	} else gfx_text_c(&f_tiny, SAFE_W / 2, 64, "Receive the network first", C_DIM, C_CARD);
	// 20 hex digits in two rows of 10, the cursor underlined
	for (int row = 0; row < 2; row++) {
		p = t; for (int i = 0; i < 10; i++) { int j = row * 10 + i; static const char hx[] = "0123456789ABCDEF";
			*p++ = hx[tk_hex[j] & 15]; if (i % 2) *p++ = ' '; } *p = 0;
		gfx_text_c(&f_med, SAFE_W / 2, 84 + row * 24, t, C_GREEN, C_CARD);
	}
	{ int col = tk_pos % 10, cy = 84 + (tk_pos / 10) * 24 + 18; int x = SAFE_W / 2 - 68 + col * 13 + (col / 2) * 3;
	  gfx_fill(x, cy, 10, 2, C_CYAN); }
	gfx_text_c(&f_tiny, SAFE_W / 2, 136, "20 hex  \xB7  10 bytes", C_DIM, C_CARD);
	gfx_round(CARD_X, 156, CARD_W, 56, 12, C_CARD, C_BG);
	gfx_text(&f_small, 16, 164, "Cipher", C_TEXT, C_CARD); gfx_text_r(&f_small, 204, 164, tk_alg_name[tk_alg & 3], tk_alg ? C_ORANGE : C_DIM, C_CARD);
	gfx_text(&f_small, 16, 188, "Status", C_TEXT, C_CARD);
	gfx_text_r(&f_small, 204, 188, radio_wtap.key ? (radio_wtap.key_bad ? "Wrong key" : "Key ok") : "not set",
		   radio_wtap.key ? (radio_wtap.key_bad ? C_RED : C_GREEN) : C_DIM, C_CARD);
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H - 15, "0-9 A-F: digit   #: cipher", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H, "OK: save   Back: a digit back", C_DIM, C_BG);
}

static void tetra_search_draw(void)
{
	char t[48], *p; app_title("Search");
	gfx_round(CARD_X, 60, CARD_W, 80, 12, C_CARD, C_BG);
	if (radio_wtap.cell) { gfx_text_c(&f_small, SAFE_W / 2, 74, "On a cell", C_GREEN, C_CARD);
		p = put_u(t, radio_wtap.hz / 1000000u, 1, ' '); *p++ = '.'; put_u(p, radio_wtap.hz / 100u % 10000u, 4, '0');
		gfx_text_c(&f_med, SAFE_W / 2, 96, t, C_TEXT, C_CARD); }
	else { gfx_text_c(&f_small, SAFE_W / 2, 74, "Looking for a network...", C_ORANGE, C_CARD);
		gfx_text_c(&f_tiny, SAFE_W / 2, 100, "Tune the VFO to a TETRA carrier", C_DIM, C_CARD);
		gfx_text_c(&f_tiny, SAFE_W / 2, 116, "(390-430 MHz) or type one below", C_DIM, C_CARD); }
	if (tv_num_n) { p = put_s(t, "Freq "); for (uint8_t i = 0; i < tv_num_n; i++) { uint32_t d = tv_num; for (uint8_t k = (uint8_t)(tv_num_n - 1 - i); k; k--) d /= 10; *p++ = (char)('0' + d % 10); if (i == 2) *p++ = '.'; } *p = 0;
		gfx_text_c(&f_small, SAFE_W / 2, 160, t, C_CYAN, C_BG); }
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H - 15, "OK: search here   0-9: type MHz", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H, "#: go to the typed freq   Back", C_DIM, C_BG);
}

static void tetra_mem_draw(void)
{
	char t[32], *p; app_title("Memories");
	for (int i = 0; i < TETRA_MEM_N; i++) {
		int y = 54 + i * 30, sel = i == tv_sel;
		if (sel) gfx_round(12, y, 216, 26, 7, C_SELBG, C_BG);
		p = put_s(t, "M"); p = put_u(p, i + 1, 1, ' ');
		gfx_text(&f_small, 22, y + 5, t, sel ? C_CYAN : C_DIM, sel ? C_SELBG : C_BG);
		uint32_t mhz = radio_tetra_mem(i);
		if (mhz) { p = put_u(t, mhz / 1000000u, 1, ' '); *p++ = '.'; put_u(p, mhz / 100u % 10000u, 4, '0');
			gfx_text_r(&f_small, 216, y + 5, t, C_TEXT, sel ? C_SELBG : C_BG); }
		else gfx_text_r(&f_small, 216, y + 5, "empty", C_DIM, sel ? C_SELBG : C_BG);
	}
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H - 15, "OK: go   #: store here   *: clear", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, SAFE_H, "Up/Dn: move   Back: TETRA", C_DIM, C_BG);
}

static void tetra_draw(void)
{
	switch (tv) {
	case TV_MENU: tetra_menu_draw(); return;
	case TV_GROUPS: tetra_groups_draw(); return;
	case TV_KEY: tetra_key_draw(); return;
	case TV_SEARCH: tetra_search_draw(); return;
	case TV_MEM: tetra_mem_draw(); return;
	default: tetra_main_draw(); return;
	}
}

static void tetra_open(void)
{
	tv = TV_MAIN; tv_menu = tv_sel = tv_top = 0; tv_num = 0; tv_num_n = 0; tk_pos = 0; tk_alg = 2;
	for (int i = 0; i < 20; i++) tk_hex[i] = 0;
	radio_wide_test(1);		// the 32 kHz tap and the receiver (radio.c), on the current VFO
	tetra_draw();
}
static void tetra_leave(void) { radio_wide_test(0); }

static void tetra_key_load(void)	// the stored key for the network on screen, into the editor
{
	int alg = 0; uint8_t ck[10];
	if (radio_wtap.cell && radio_tetra_key_get(radio_wtap.mcc, radio_wtap.mnc, &alg, ck) && alg) {
		tk_alg = (uint8_t)alg; for (int i = 0; i < 10; i++) { tk_hex[2 * i] = (uint8_t)(ck[i] >> 4); tk_hex[2 * i + 1] = (uint8_t)(ck[i] & 15); }
	} else { tk_alg = 2; for (int i = 0; i < 20; i++) tk_hex[i] = 0; }
	tk_pos = 0;
}
static void tetra_key_save(void)
{
	uint8_t ck[10]; for (int i = 0; i < 10; i++) ck[i] = (uint8_t)((tk_hex[2 * i] << 4) | tk_hex[2 * i + 1]);
	if (radio_wtap.cell) radio_tetra_key_save(radio_wtap.mcc, radio_wtap.mnc, tk_alg ? tk_alg : 2, tk_alg ? ck : 0);
	else radio_tetra_key(tk_alg ? tk_alg : 2, tk_alg ? ck : 0);	// no network yet: just apply
	if (!tk_alg) tk_alg = 2;
	toast(radio_wtap.cell ? "Key saved for this network" : "Key applied");
}

static int tetra_back(void)	// 1: handled here
{
	if (tv == TV_MAIN) return 0;		// Back leaves the app
	if (tv == TV_KEY && tk_pos > 0) { tk_pos--; tk_hex[tk_pos] = 0; tetra_draw(); return 1; }
	if ((tv == TV_GROUPS || tv == TV_SEARCH) && tv_num_n) { tv_num = 0; tv_num_n = 0; tetra_draw(); return 1; }
	tv = TV_MAIN; tetra_draw(); return 1;
}

static int tetra_hex_of(int k)	// a hex digit from a key, or -1
{
	if (k >= K_0 && k <= K_9) return k - K_0;
	return -1;	// A-F come from Up/Down on the cursor
}

static void tetra_key_key(int k)
{
	int h = tetra_hex_of(k);
	if (h >= 0 && tk_pos < 20) { tk_hex[tk_pos++] = (uint8_t)h; tetra_draw(); return; }
	if (k == K_UP || k == K_DOWN) { tk_hex[tk_pos] = (uint8_t)((tk_hex[tk_pos] + (k == K_UP ? 1 : 15)) & 15); tetra_draw(); return; }
	if (k == K_HASH) { tk_alg = (uint8_t)((tk_alg + 1) & 3); tetra_draw(); return; }
	if (k == K_OK) { tetra_key_save(); tv = TV_MAIN; tetra_draw(); return; }
}

static void tetra_app_key(int k)
{
	if (!tetra_ok()) return;
	switch (tv) {
	case TV_MAIN:
		if (k == K_OK) { tv = TV_MENU; tetra_draw(); }
		else if (k == K_STAR) { tetra_key_load(); tv = TV_KEY; tk_pos = 0; tetra_draw(); }
		else if (k == K_HASH) { tv = TV_SEARCH; tetra_draw(); }
		return;
	case TV_MENU:
		if (k == K_UP) { tv_menu = (uint8_t)((tv_menu + TV_MENU_N - 1) % TV_MENU_N); tetra_draw(); }
		else if (k == K_DOWN) { tv_menu = (uint8_t)((tv_menu + 1) % TV_MENU_N); tetra_draw(); }
		else if (k == K_OK) {
			if (tv_menu == 0) { tv = TV_GROUPS; tv_sel = tv_top = 0; }
			else if (tv_menu == 1) { tetra_key_load(); tv = TV_KEY; tk_pos = 0; }
			else if (tv_menu == 2) { tv = TV_SEARCH; }
			else if (tv_menu == 3) { tv = TV_MEM; tv_sel = 0; }
			else if (tv_menu == 4) { radio_tetra_private(!(radio_wtap.marks & 2)); }
			else if (tv_menu == 5) { radio_tetra_filter(!radio_wtap.filter); }
			tetra_draw();
		}
		return;
	case TV_GROUPS: {
		tetra_heard_t g;
		if (k >= K_0 && k <= K_9) { if (tv_num_n < 8) { tv_num = tv_num * 10 + (uint32_t)(k - K_0); tv_num_n++; } tetra_draw(); return; }
		if (k == K_HASH && tv_num_n) { radio_tetra_mark(tv_num, 1); tv_num = 0; tv_num_n = 0; tetra_draw(); return; }
		if (k == K_STAR) { radio_tetra_filter(!radio_wtap.filter); tetra_draw(); return; }
		if (k == K_UP && tv_sel) { tv_sel--; if (tv_sel < tv_top) tv_top = tv_sel; tetra_draw(); return; }
		if (k == K_DOWN) { if (radio_tetra_group(tv_sel + 1, &g)) { tv_sel++; if (tv_sel >= tv_top + 6) tv_top = (uint8_t)(tv_sel - 5); } tetra_draw(); return; }
		if (k == K_OK && radio_tetra_group(tv_sel, &g)) { radio_tetra_mark(g.ssi, !g.mark); tetra_draw(); return; }
		return; }
	case TV_KEY: tetra_key_key(k); return;
	case TV_SEARCH:
		if (k >= K_0 && k <= K_9) { if (tv_num_n < 7) { tv_num = tv_num * 10 + (uint32_t)(k - K_0); tv_num_n++; } tetra_draw(); return; }
		if (k == K_OK) { radio_tetra_search(); tetra_draw(); return; }
		if (k == K_HASH && tv_num_n >= 4) { uint32_t hz = tv_num; while (hz < 300000000u) hz *= 10; radio_tetra_tune(hz); tv_num = 0; tv_num_n = 0; tetra_draw(); return; }
		return;
	case TV_MEM:
		if (k == K_UP && tv_sel) { tv_sel--; tetra_draw(); return; }
		if (k == K_DOWN && tv_sel < TETRA_MEM_N - 1) { tv_sel++; tetra_draw(); return; }
		if (k == K_HASH) { radio_tetra_mem_set(tv_sel, radio_wtap.hz); tetra_draw(); return; }
		if (k == K_STAR) { radio_tetra_mem_set(tv_sel, 0); tetra_draw(); return; }
		if (k == K_OK && radio_tetra_mem(tv_sel)) { radio_tetra_tune(radio_tetra_mem(tv_sel)); tv = TV_MAIN; tetra_draw(); return; }
		return;
	}
}

// EA7JRS: tests (sim): the screen (TV_*), the cipher (tk_alg), the selected group's SSI
int tetra_dbg(uint32_t *ssi, int *alg) { if (ssi) { tetra_heard_t g; *ssi = (tv == TV_GROUPS && radio_tetra_group(tv_sel, &g)) ? g.ssi : 0; } if (alg) *alg = tk_alg; return tv; }
