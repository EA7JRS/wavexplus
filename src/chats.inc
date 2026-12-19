// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: Chats (MESSAGES > Chats). The DMR texts (dmr_msgs, the last DMR_NMSG heard and sent) shown as conversations,
// one per person (private texts, either way) or talk group, newest first, the unread ones bright. "+ New message" on
// top picks who: a number typed (7 digits or more: a person, else a talk group), or this channel's destination. A chat
// shows its bubbles (yours on the right, with Sending / Sent / Not sent; in a talk group, who wrote each) and the text
// being typed at the bottom (multi-tap, the same as Text): OK sends it to that person or talk group on the DMR channel
// in use. Kept in RAM for now. Idea from WaveX 1.7 (David Arroyo); written for WAVE-X+'s own list, compose and names
// (iddb / tg_name), not its contacts module. Included by ui.c after the message store and the list helpers.

enum { CHV_LIST, CHV_CHAT, CHV_NEW };
#define NCHATS 16
static uint8_t chv, chat_grp;				// the view; the chat open is a talk group
static uint32_t chat_peer;				// the person or talk group of the chat open
static uint32_t chat_drawn_seq;				// dmr_msg_seq when the chat or the list was drawn
static int chat_scroll;					// texts skipped from the newest (Up shows older ones)
static char nw_buf[10];					// "+ New message": the number typed
static struct { uint32_t peer; uint8_t group, unread; int16_t last; } cht[NCHATS];
static int ncht;

static uint32_t msg_peer(const dmr_msg_t *m) { return m->group || m->mine ? m->dst : m->src; }	// who the chat is with
static int in_chat(const dmr_msg_t *m, uint32_t peer, int group) { return msg_peer(m) == peer && (m->group != 0) == (group != 0); }
static char *put_hhmm(char *p, uint16_t at) { p = put_u(p, (uint32_t)(at / 60 % 24), 1, ' '); *p++ = ':'; return put_u(p, (uint32_t)(at % 60), 2, '0'); }
static char *put_who(char *p, uint32_t id)		// a callsign from the ID database, else the number
{
	char call[8], name[16];
	if (id && iddb_find(id, call, name) && call[0]) return put_s(p, call);
	return put_u(p, id, 1, ' ');
}
static char *put_peer(char *p, uint32_t peer, int group)	// a talk group's name (or "TG n"), else a person's callsign
{
	if (group) { const char *nm = tg_name(peer); if (nm && nm[0]) return put_s(p, nm); p = put_s(p, "TG "); return put_u(p, peer, 1, ' '); }
	return put_who(p, peer);
}
static void chats_build(void)				// the chats, newest first, from the texts kept
{
	ncht = 0;
	for (int i = dmr_nmsg - 1; i >= 0; i--) {
		const dmr_msg_t *m = &dmr_msgs[i];
		uint32_t p = msg_peer(m); int g = m->group != 0, k;
		for (k = 0; k < ncht; k++) if (cht[k].peer == p && cht[k].group == g) break;
		if (k == ncht) { if (ncht == NCHATS) continue; cht[k].peer = p; cht[k].group = (uint8_t)g; cht[k].unread = 0; cht[k].last = (int16_t)i; ncht++; }
		if (m->unread && !m->mine && cht[k].unread < 99) cht[k].unread++;
	}
}
static int chats_unread(void) { int n = 0; for (int i = 0; i < dmr_nmsg; i++) n += dmr_msgs[i].unread && !dmr_msgs[i].mine; return n; }

// ---- the list of chats ----
static void chat_row(int i, char *a, char *b)
{
	if (i == 0) { put_s(a, "+ New message"); put_s(b, ">"); return; }
	if (i - 1 >= ncht) return;
	const dmr_msg_t *m = &dmr_msgs[cht[i - 1].last];
	char *p = put_peer(a, cht[i - 1].peer, cht[i - 1].group);
	p = put_s(p, "  "); if (m->mine) p = put_s(p, m->st == DMR_ST_FAILED ? "Not sent: " : "You: ");
	put_s(p, m->text);
	if (cht[i - 1].unread) { p = put_u(b, cht[i - 1].unread, 1, ' '); put_s(p, " new"); }
	else put_hhmm(b, m->at);
}
static void chats_list(int sel)
{
	uint32_t dim = 0;
	chats_build();
	for (int k = 0; k < ncht && k < 31; k++) if (!cht[k].unread) dim |= 1u << (k + 1);
	list_set(ncht + 1, sel <= ncht ? sel : ncht, chat_row);
	lst_small = 1; lst_dim = dim;
}

// ---- a chat ----
static void chat_seen(void)				// the chat open is read
{
	for (int i = 0; i < dmr_nmsg; i++)
		if (dmr_msgs[i].unread && in_chat(&dmr_msgs[i], chat_peer, chat_grp)) dmr_msgs[i].unread = 0;
}
static void chat_via(void)				// under the title: the channel (or VFO), frequency and slot the texts go out on
{
	char t[80], *p;
	int ok = radio_dmr_in_use();
	if (!ok) p = put_s(t, "Not on DMR: texts can't go out");
	else {
		p = put_s(t, "Via "); p = put_s(p, radio_is_vfo() ? "VFO" : rv.name); p = put_s(p, "  ");
		p = put_freq(p, rv.hz, 3); p = put_s(p, "  TS"); put_u(p, rv.ts ? rv.ts : 1, 1, ' ');
	}
	gfx_text_box(&f_tiny, 0, 46, SAFE_W, 16, (SAFE_W - gfx_text_w(&f_tiny, t)) / 2, 0, t, ok ? C_DIM : C_ORANGE, C_BG);
}
static void chat_compose(const char *empty)		// the line being typed, at the bottom (the same as Text)
{
	const char *s = tx_comp;
	while (*s && gfx_text_w(&f_small, s) > 190) s++;
	int w = gfx_text_w(&f_small, s);
	gfx_item_t it[2] = { { &f_small, 14, 262, tx_clen ? C_TEXT : C_DIM, tx_clen ? s : empty }, { &f_small, (int16_t)(14 + w), 261, C_BLUE, "|" } };
	gfx_text_round(CARD_X, 256, CARD_W, 32, 12, C_CARD, C_BG, it, tx_clen ? 2 : 1);
}
static void chat_draw(int full)
{
	char t[80], *p;
	if (full) { char nm[40]; put_peer(nm, chat_peer, chat_grp); app_title(nm); }	// (it clears the screen first)
	chat_seen();
	chat_drawn_seq = dmr_msg_seq;			// (the tick draws it again only when a text comes in or yours is sent)
	chat_via();
	gfx_fill(0, 62, SAFE_W, 192, C_BG);
	int idx[DMR_NMSG], n = 0;
	for (int i = 0; i < dmr_nmsg; i++) if (in_chat(&dmr_msgs[i], chat_peer, chat_grp)) idx[n++] = i;
	if (chat_scroll > n - 1) chat_scroll = n > 0 ? n - 1 : 0;
	if (!n) { p = put_s(t, chat_grp ? "To talk group " : "To ID "); put_u(p, chat_peer, 1, ' '); empty_card_at(68, IC_CHAT, C_GREEN, "No texts yet", "Type below, OK sends it", t); }
	int y = 250;
	for (int j = n - 1 - chat_scroll; j >= 0 && y > 76; j--) {
		const dmr_msg_t *m = &dmr_msgs[idx[j]];
		char ln[3][52];
		int lines = text_wrap(m->text, ln), w = 0;
		for (int l = 0; l < lines; l++) { int lw = gfx_text_w(&f_tiny, ln[l]); if (lw > w) w = lw; }
		w += 16;
		int h = lines * 16 + 8;
		if (m->mine) {
			p = put_hhmm(t, m->at); p = put_s(p, "  "); put_s(p, m->st == DMR_ST_FAILED ? "Not sent" : m->st == DMR_ST_SENT ? "Sent" : "Sending...");
			if (y - 12 - h < 64) break;
			gfx_text_r(&f_tiny, 214, y - 12, t, m->st == DMR_ST_FAILED ? C_RED : C_DIM, C_BG);
		} else {
			p = t; if (chat_grp) { p = put_who(p, m->src); p = put_s(p, "  "); } put_hhmm(p, m->at);
			if (y - 12 - h < 64) break;
			gfx_text(&f_tiny, 10, y - 12, t, C_DIM, C_BG);
		}
		y -= 14 + h;
		int x = m->mine ? 214 - w : 6;
		color_t bub = m->mine ? (m->st == DMR_ST_FAILED ? C_RED : C_BLUE) : C_GROUP;
		gfx_round(x, y, w, h, 10, bub, C_BG);
		for (int l = 0; l < lines; l++) gfx_text(&f_tiny, x + 8, y + 4 + l * 16, ln[l], m->mine ? C_WHITE : C_TEXT, bub);
		y -= 6;
	}
	chat_compose("Type a text");
	const char *hh = chat_scroll ? "Down: newer   OK: send   *: delete" : n > 1 ? "OK: send   *: delete   Up: older" : "OK: send   *: delete";
	gfx_text_box(&f_tiny, 0, 290, SAFE_W, SAFE_H - 290, (SAFE_W - gfx_text_w(&f_tiny, hh)) / 2, 4, hh, C_DIM, C_BG);
}
static void chat_open(uint32_t peer, int group)
{
	chat_peer = peer; chat_grp = (uint8_t)(group != 0); chat_scroll = 0; chv = CHV_CHAT;
	tx_clen = 0; tx_comp[0] = 0; tx_tapkey = -1;
	chat_draw(1);
}
static void chat_key(int k)
{
	if (k >= K_0 && k <= K_9) {				// multi-tap, as in Text
		int d = k - K_0; const char *set = taps[d]; int n = (int)strlen(set);
		if (d == tx_tapkey && tx_tap_ms < 1000 && tx_clen) { tx_tapi = (tx_tapi + 1) % n; tx_comp[tx_clen - 1] = set[tx_tapi]; }
		else if (tx_clen < 50) { tx_tapi = 0; tx_comp[tx_clen++] = set[0]; tx_comp[tx_clen] = 0; }
		tx_tapkey = d; tx_tap_ms = 0;
		if (chat_scroll) { chat_scroll = 0; chat_draw(0); } else chat_compose("");
		return;
	}
	if (k == K_P1 || k == K_P2) {		// quick texts (ham standard messages), as in Text
		static int qi = -1;
		qi = k == K_P2 ? (qi + 1) % NQTEXT : (qi + NQTEXT - 1) % NQTEXT;
		strcpy(tx_comp, qtext[qi]); tx_clen = (int)strlen(tx_comp); tx_tapkey = -1;
		if (chat_scroll) { chat_scroll = 0; chat_draw(0); } else chat_compose("");
		return;
	}
	tx_tapkey = -1;
	if (k == K_UP) { chat_scroll++; chat_draw(0); return; }
	if (k == K_DOWN) { if (chat_scroll) chat_scroll--; chat_draw(0); return; }
	if ((k == K_STAR || k == K_HASH) && tx_clen) { tx_comp[--tx_clen] = 0; chat_compose("Type a text"); return; }
	if (k == K_OK && tx_clen) {
		if (radio_text_send_to(tx_comp, chat_peer, chat_grp)) { tx_clen = 0; tx_comp[0] = 0; chat_scroll = 0; chat_draw(0); }
		else toast(radio_tx_why()[0] ? radio_tx_why() : "Can't send now");
	}
}

// ---- + New message: who to ----
static uint32_t nw_num(void) { uint32_t v = 0; for (int i = 0; nw_buf[i]; i++) v = v * 10 + (uint32_t)(nw_buf[i] - '0'); return v; }
static void nw_row(int i, char *a, char *b)
{
	char *p;
	if (i == 0) {
		if (!nw_buf[0]) { put_s(a, "Type a number"); put_s(b, "ID or TG"); return; }
		p = put_s(a, "To "); put_s(p, nw_buf);
		put_s(b, strlen(nw_buf) >= 7 ? "Private" : "Talk group");
		return;
	}
	put_s(a, "This channel"); p = radio_dst_group() ? put_s(b, "TG ") : b; put_u(p, rv.tg, 1, ' ');
}
static void nw_draw(void) { list_draw("New message", nw_buf[0] ? "OK: open the chat   Back: delete" : "OK: open the chat   0-9: a number"); }
static void nw_open(void) { chv = CHV_NEW; nw_buf[0] = 0; list_set(2, 1, nw_row); nw_draw(); }
static void nw_key(int k)
{
	if (k >= K_0 && k <= K_9) {
		int n = (int)strlen(nw_buf);
		uint32_t v = nw_num() * 10 + (uint32_t)(k - K_0);
		if (v > 16777215u || n >= 8) { toast("DMR IDs go up to 16777215"); return; }
		if (!n && k == K_0) return;
		nw_buf[n] = (char)('0' + k - K_0); nw_buf[n + 1] = 0;
		if (lst_i != 0) { lst_i = 0; lst_top = 0; } list_row(0);
		return;
	}
	if (k == K_UP || k == K_DOWN) { list_key(k); return; }
	if (k != K_OK) return;
	if (lst_i == 0) { if (nw_buf[0]) chat_open(nw_num(), strlen(nw_buf) < 7); return; }
	if (rv.tg) chat_open(rv.tg, radio_dst_group());
}

// ---- the app ----
static void chats_draw(void)
{
	if (chv == CHV_CHAT) { chat_draw(1); return; }
	if (chv == CHV_NEW) { nw_draw(); return; }
	chats_list(lst_row == chat_row ? lst_i : 0);
	chat_drawn_seq = dmr_msg_seq;
	char t[40], *p = put_s(t, "Chats");
	int u = chats_unread(); if (u) { p = put_s(p, "  "); p = put_u(p, (uint32_t)u, 1, ' '); put_s(p, " new"); }
	list_draw(t, ncht ? "OK: open   Up Dn: the chats" : "OK: a new message");
}
static void chats_key(int k)
{
	if (chv == CHV_CHAT) { chat_key(k); return; }
	if (chv == CHV_NEW) { nw_key(k); return; }
	if (k == K_UP || k == K_DOWN) { list_key(k); return; }
	if (k != K_OK) return;
	if (lst_i == 0) { nw_open(); return; }
	if (lst_i - 1 < ncht) chat_open(cht[lst_i - 1].peer, cht[lst_i - 1].group);
}
static int chats_back(void)				// 1 when Back stays in Chats
{
	if (chv == CHV_NEW && nw_buf[0]) { nw_buf[strlen(nw_buf) - 1] = 0; list_row(0); if (!nw_buf[0]) nw_draw(); return 1; }
	if (chv == CHV_CHAT && tx_clen) { tx_comp[--tx_clen] = 0; chat_compose("Type a text"); return 1; }
	if (chv != CHV_LIST) {
		int sel = 0; chv = CHV_LIST; chats_build();
		for (int k = 0; k < ncht; k++) if (cht[k].peer == chat_peer && cht[k].group == chat_grp) sel = k + 1;
		lst_row = 0; chats_list(sel); chats_draw(); return 1;
	}
	return 0;
}
static void chats_open(void) { chv = CHV_LIST; lst_row = 0; chats_list(0); }	// open_app enters here
