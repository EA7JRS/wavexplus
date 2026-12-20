// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX+ DM-32: Contact QR (MECARD:) & ICE card persistence (FLASH_CARD 0xFF0000u) and formatting.
#include <string.h>
#include "card.h"

// Weak flash hooks so host unit tests can override or link cleanly
extern void flash_read(uint32_t addr, void *buf, uint32_t len) __attribute__((weak));
extern void flash_erase_4k(uint32_t addr) __attribute__((weak));
extern void flash_write(uint32_t addr, const void *buf, uint32_t len) __attribute__((weak));

static uint32_t crc32_calc(const uint8_t *p, size_t n)
{
	uint32_t c = 0xFFFFFFFFu;
	for (size_t i = 0; i < n; i++) {
		c ^= p[i];
		for (int b = 0; b < 8; b++)
			c = (c >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(c & 1u)));
	}
	return ~c;
}

void card_defaults(card_t *c)
{
	if (!c) return;
	memset(c, 0, sizeof *c);
	c->magic = CARD_MAGIC;
	c->version = 1;
	c->ice_on_lock = 1;
	c->crc32 = card_crc32(c);
}

uint32_t card_crc32(const card_t *c)
{
	return crc32_calc((const uint8_t *)c, sizeof(card_t) - sizeof(uint32_t));
}

int card_valid(const card_t *c)
{
	if (!c || c->magic != CARD_MAGIC || c->version != 1) return 0;
	return c->crc32 == card_crc32(c);
}

int card_load(card_t *c)
{
	if (!c) return 0;
	if (!flash_read) { card_defaults(c); return 0; }
	flash_read(FLASH_CARD, c, (uint32_t)sizeof *c);
	if (!card_valid(c)) {
		card_defaults(c);
		return 0;
	}
	// Guarantee NUL termination on all strings
	c->name[sizeof c->name - 1] = 0;
	c->phone[sizeof c->phone - 1] = 0;
	c->email[sizeof c->email - 1] = 0;
	c->qth[sizeof c->qth - 1] = 0;
	c->ice_name[sizeof c->ice_name - 1] = 0;
	c->ice_phone[sizeof c->ice_phone - 1] = 0;
	c->blood[sizeof c->blood - 1] = 0;
	c->med_note[sizeof c->med_note - 1] = 0;
	return 1;
}

int card_save(card_t *c)
{
	if (!c) return 0;
	c->magic = CARD_MAGIC;
	c->version = 1;
	c->crc32 = card_crc32(c);
	if (!flash_erase_4k || !flash_write) return 0;
	flash_erase_4k(FLASH_CARD);
	flash_write(FLASH_CARD, c, (uint32_t)sizeof *c);
	return 1;
}

// Append raw literal string if it fits (leaving room for reserve bytes + NUL)
static int append_raw(char *out, int *pos, int cap, int reserve, const char *s)
{
	int n = (int)strlen(s);
	if (*pos + n + reserve >= cap) return 0;
	memcpy(out + *pos, s, (size_t)n);
	*pos += n;
	out[*pos] = 0;
	return 1;
}

// Append a MECARD field "TAG:escaped_val;" with proper escaping of \ : ; ,
// Returns 1 if full field written, 0 if truncated/omitted.
static int append_mecard_field(char *out, int *pos, int cap, const char *tag, const char *val, int *truncated)
{
	if (!val || !val[0]) return 1;
	int tlen = (int)strlen(tag);
	// Need at least tag + 1 char + ";" + trailing ";" + NUL
	if (*pos + tlen + 3 >= cap) { if (truncated) *truncated = 1; return 0; }
	int start = *pos;
	memcpy(out + *pos, tag, (size_t)tlen);
	*pos += tlen;
	int wrote_any = 0;
	for (const char *p = val; *p; p++) {
		char ch = *p;
		int esc = (ch == '\\' || ch == ':' || ch == ';' || ch == ',');
		int need = esc ? 2 : 1;
		if (*pos + need + 2 >= cap) { // +2 for ";"+";"+NUL
			if (truncated) *truncated = 1;
			break;
		}
		if (esc) out[(*pos)++] = '\\';
		out[(*pos)++] = ch;
		wrote_any = 1;
	}
	if (!wrote_any) { *pos = start; out[*pos] = 0; return 0; }
	out[(*pos)++] = ';';
	out[*pos] = 0;
	return 1;
}

int card_fmt_mecard(const card_t *c, const char *callsign, char *out, int cap, int *truncated)
{
	if (truncated) *truncated = 0;
	if (!c || !out || cap < 16) return 0;
	if (cap > 135) cap = 135;	// 134 bytes max payload + NUL for QR V6-L
	int pos = 0;
	out[0] = 0;
	append_raw(out, &pos, cap, 2, "MECARD:");

	// Build combined name: "Name (CALL)" or "CALL" or "Name"
	char nbuf[48];
	nbuf[0] = 0;
	if (c->name[0] && callsign && callsign[0]) {
		size_t nl = strlen(c->name), cl = strlen(callsign);
		if (nl > 27) nl = 27;
		if (cl > 12) cl = 12;
		memcpy(nbuf, c->name, nl);
		nbuf[nl] = ' ';
		nbuf[nl + 1] = '(';
		memcpy(nbuf + nl + 2, callsign, cl);
		nbuf[nl + 2 + cl] = ')';
		nbuf[nl + 3 + cl] = 0;
	} else if (c->name[0]) {
		strncpy(nbuf, c->name, sizeof nbuf - 1);
		nbuf[sizeof nbuf - 1] = 0;
	} else if (callsign && callsign[0]) {
		strncpy(nbuf, callsign, sizeof nbuf - 1);
		nbuf[sizeof nbuf - 1] = 0;
	}

	// Priority order: Name/Call -> TEL -> EMAIL -> ADR (QTH)
	append_mecard_field(out, &pos, cap, "N:", nbuf, truncated);
	append_mecard_field(out, &pos, cap, "TEL:", c->phone, truncated);
	append_mecard_field(out, &pos, cap, "EMAIL:", c->email, truncated);
	append_mecard_field(out, &pos, cap, "ADR:", c->qth, truncated);

	if (pos + 1 < cap) { out[pos++] = ';'; out[pos] = 0; }
	return pos;
}

static void append_ice_line(char *out, int *pos, int cap, const char *pfx, const char *val, int *truncated)
{
	if (!val || !val[0]) return;
	int plen = (int)strlen(pfx);
	int sep = (*pos > 0) ? 1 : 0;
	if (*pos + sep + plen + 1 >= cap) { if (truncated) *truncated = 1; return; }
	if (sep) out[(*pos)++] = '\n';
	memcpy(out + *pos, pfx, (size_t)plen);
	*pos += plen;
	for (const char *p = val; *p; p++) {
		if (*pos + 1 >= cap) { if (truncated) *truncated = 1; break; }
		out[(*pos)++] = *p;
	}
	out[*pos] = 0;
}

int card_fmt_ice(const card_t *c, const char *callsign, char *out, int cap, int *truncated)
{
	if (truncated) *truncated = 0;
	if (!c || !out || cap < 16) return 0;
	if (cap > 135) cap = 135;	// 134 bytes max payload + NUL for QR V6-L
	int pos = 0;
	out[0] = 0;
	// Priority: ICE Contact -> Phone -> Blood -> Medical Note -> Owner/Call
	append_ice_line(out, &pos, cap, "ICE:", c->ice_name[0] ? c->ice_name : "-", truncated);
	append_ice_line(out, &pos, cap, "TEL:", c->ice_phone, truncated);
	append_ice_line(out, &pos, cap, "BLOOD:", c->blood, truncated);
	append_ice_line(out, &pos, cap, "MED:", c->med_note, truncated);
	if (c->name[0] || (callsign && callsign[0])) {
		char own[48];
		own[0] = 0;
		if (c->name[0] && callsign && callsign[0]) {
			size_t nl = strlen(c->name), cl = strlen(callsign);
			if (nl > 27) nl = 27;
			if (cl > 12) cl = 12;
			memcpy(own, c->name, nl);
			own[nl] = ' ';
			memcpy(own + nl + 1, callsign, cl);
			own[nl + 1 + cl] = 0;
		} else if (callsign && callsign[0]) {
			strncpy(own, callsign, sizeof own - 1);
			own[sizeof own - 1] = 0;
		} else {
			strncpy(own, c->name, sizeof own - 1);
			own[sizeof own - 1] = 0;
		}
		append_ice_line(out, &pos, cap, "OWNER:", own, truncated);
	}
	return pos;
}
