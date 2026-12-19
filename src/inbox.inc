// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: MESSAGES > Inbox: everything received as text, newest first (inbox.c). New ones bright, read
// ones dimmed. OK: the message whole; there Up / Down the next one, #: open it where it came from (APRS messages, the
// Pager, Text; D-STAR and M17 on the home screen), Back: the list. Included by ui.c after aprs_ui.inc.

static void cl_call_back(uint32_t id);
static int inb_view = -1;		// the message shown whole, or -1 the list
static uint8_t inb_clr_arm;		// confirmation flag for delete-all (* twice)
static uint32_t inb_dmr_id(const char *s) { uint32_t v = 0; while (*s >= '0' && *s <= '9') v = v * 10 + (uint32_t)(*s++ - '0'); return v; }
static void aprs_open_msgs(void) { aprs_v = AV_MSGS; aprs_msgs_draw(1); }
static int inb_wrap(const char *s, char out[4][56])	// word wrap for the small font, 188 pixels, up to 4 lines
{
	int n = 0, len = (int)strlen(s), i = 0;
	while (i < len && n < 4) {
		while (s[i] == ' ') i++;
		int end = i, brk = -1; char ln[56];
		while (end < len && end - i < 54) {
			memcpy(ln, s + i, (size_t)(end - i + 1)); ln[end - i + 1] = 0;
			if (gfx_text_w(&f_small, ln) > 188) break;
			if (s[end] == ' ') brk = end;
			end++;
		}
		if (end < len && brk > i && n < 3) end = brk;
		memcpy(out[n], s + i, (size_t)(end - i)); out[n][end - i] = 0;
		n++; i = end;
	}
	return n;
}
static void inb_row(int i, char *a, char *b)	// "EA7XYZ-9: Hola desde.." (its kind and time on the line below the list)
{
	char t[72], *p = put_s(t, inbox[i].from[0] ? inbox[i].from : "?"); p = put_s(p, ": "); put_s(p, inbox[i].text);
	int n = (int)strlen(t); if (n > 60) { n = 60; t[n] = 0; }
	if (gfx_text_w(&f_small, t) > 186) { while (n > 0 && gfx_text_w(&f_small, t) + gfx_text_w(&f_small, "..") > 186) t[--n] = 0; t[n] = '.'; t[n + 1] = '.'; t[n + 2] = 0; }
	strcpy(a, t); b[0] = 0;
}
static void inb_list(void)
{
	uint32_t dim = 0; for (int i = 0; i < ninbox && i < 32; i++) if (!inbox[i].unread) dim |= 1u << i;
	if (lst_row != inb_row || lst_n != ninbox) list_set(ninbox, lst_row == inb_row ? lst_i : 0, inb_row);
	lst_small = 1; lst_dim = dim;
}
static void inbox_draw(int full)
{
	char t[80], *p;
	if (inb_view >= 0 && inb_view < ninbox) {
		const inbox_t *m = &inbox[inb_view];
		inbox_read(inb_view);
		app_title(inbox_type_name(m->type));
		gfx_fill(0, 50, SAFE_W, 230, C_BG);
		gfx_round(CARD_X, 52, CARD_W, 190, 14, C_CARD, C_BG);
		text_fit(&f_med, 16, 62, m->from[0] ? m->from : "?", C_CYAN, C_CARD, 206);
		p = t; if (m->day && m->month) { p = put_u(p, m->day, 1, ' '); *p++ = '/'; p = put_u(p, m->month, 1, ' '); *p++ = ' '; }	// (the date, when known: kept over power-off)
		p = put_u(p, m->hour, 2, '0'); *p++ = ':'; p = put_u(p, m->minute, 2, '0'); *p = 0;
		gfx_text_r(&f_small, 204, 66, t, C_DIM, C_CARD);
		// EA7JRS 2.0.11: a page whole (the inbox keeps 53 characters, the pager's own list all 240): its text from
		// that list, in the tiny font when it is long (the Pager app's page view is gone)
		const char *full_t = m->text;
		if (m->type == IN_POCSAG || m->type == IN_FLEX) for (int k = 0; k < npages; k++) if (!memcmp(pages[k].text, m->text, strlen(m->text))) { full_t = pages[k].text; break; }
		if (strlen(full_t) > 100) {
			const char *s = full_t; int y = 96;
			while (*s && y < 212) {
				int k = 0, sp = 0;
				for (; s[k] && k < 60; k++) { t[k] = s[k]; t[k + 1] = 0; if (gfx_text_w(&f_tiny, t) > 190) break; if (s[k] == ' ') sp = k; }
				if (s[k] && s[k] != ' ' && sp) k = sp;
				if (!k) k = 1;
				t[k] = 0; gfx_text(&f_tiny, 16, y, t, C_TEXT, C_CARD); y += 14;
				s += k; while (*s == ' ') s++;
			}
		} else {
		char ln[4][56]; int n = inb_wrap(full_t, ln);
		for (int k = 0; k < n; k++) gfx_text(&f_small, 16, 100 + 26 * k, ln[k], C_TEXT, C_CARD);
		}
		p = put_u(t, (uint32_t)(inb_view + 1), 1, ' '); p = put_s(p, " of "); put_u(p, (uint32_t)ninbox, 1, ' ');
		gfx_text_c(&f_tiny, SAFE_W / 2, 222, t, C_DIM, C_CARD);
		const char *fh = m->type == IN_CALL ? "P1: call back   P2: del   *: del all" : m->type == IN_DMR ? "P1: reply   P2: del   *: del all" : "#: app   P2: del   *: del all";
		gfx_text_c(&f_tiny, SAFE_W / 2, 270, fh, C_DIM, C_BG);
		return;
	}
	inb_view = -1;
	if (!ninbox) {
		app_title("Inbox");
		gfx_fill(0, 50, SAFE_W, 230, C_BG);
		empty_card(IC_MAIL, C_BLUE, "No messages yet", "APRS, pager, DMR, WaveX, D-STAR, M17");
		return;
	}
	inb_list();
	int u = inbox_unread();
	p = put_s(t, "Inbox"); if (u) { p = put_s(p, "  "); p = put_u(p, (uint32_t)u, 1, ' '); put_s(p, " new"); }
	if (full) gfx_fill(0, 0, SAFE_W, SAFE_H, C_BG);
	{ const inbox_t *m = &inbox[lst_i]; char h[40]; char *q = put_s(h, inbox_type_name(m->type)); q = put_s(q, "  "); q = put_u(q, m->hour, 2, '0'); *q++ = ':'; q = put_u(q, m->minute, 2, '0'); q = put_s(q, "   OK: read");
	  list_draw(t, h); }
	(void)full;
}
static void inbox_key(int k)
{
	if (inb_view >= 0) {
		if (k != K_STAR) inb_clr_arm = 0;
		if (k == K_UP || k == K_DOWN) { int n = inb_view + (k == K_DOWN ? 1 : -1); if (n >= 0 && n < ninbox) { inb_view = n; inbox_draw(1); } return; }
		if (k == K_P1) {
			const inbox_t *m = &inbox[inb_view];
			uint32_t id = inb_dmr_id(m->from);
			if (m->type == IN_CALL && id) { inb_view = -1; cl_call_back(id); return; }
			if (m->type == IN_DMR && id) { inb_view = -1; if (radio_dmr_in_use()) radio_chan_call(id, 0); open_app(A_TEXT); msg_from = 1; return; }
			return;
		}
		if (k == K_P2) {
			inbox_del(inb_view);
			if (inb_view >= ninbox) inb_view = ninbox - 1;
			lst_row = 0; inbox_draw(1); toast("Deleted"); return;
		}
		if (k == K_STAR) {
			if (!inb_clr_arm) { inb_clr_arm = 1; toast("* again: delete all"); return; }
			inb_clr_arm = 0; inbox_clear(); inb_view = -1; lst_row = 0; inbox_draw(1); toast("Inbox cleared"); return;
		}
		if (k == K_HASH) {
			int ty = inbox[inb_view].type; inb_view = -1;
			if (ty == IN_APRS) { open_app(A_APRS); msg_from = 1; aprs_open_msgs(); }
			else if (ty == IN_POCSAG || ty == IN_FLEX) { open_app(A_PAGER); msg_from = 1; }
			else if (ty == IN_DMR || ty == IN_WAVEX) { open_app(A_TEXT); msg_from = 1; }
			else { screen = S_HOME; home_draw(); }
		}
		return;
	}
	if (!ninbox) return;
	if (k == K_UP || k == K_DOWN) { list_key(k); inbox_draw(1); return; }
	if (k == K_OK) { inb_view = lst_i; inbox_draw(1); }
}
static int inbox_back(void) { if (inb_view < 0) return 0; inb_view = -1; lst_row = 0; inbox_draw(1); return 1; }
