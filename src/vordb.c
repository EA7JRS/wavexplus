// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the VOR list (see vordb.h). Nothing kept in RAM: the count is read each time and the list gone through eight
// records at a time; what is sorted goes in the caller's memory.
#include <string.h>
#include "vordb.h"
#include "flash.h"
#include "fmath.h"
#include "geo.h"

_Static_assert(sizeof(vor_t) == 32, "the record in the flash");
#define VOR_MAX ((FLASH_VOR_END - FLASH_VOR - 4096u) / 32u)
int vordb_count(void)
{
	uint8_t h[12];
	if (!flash_read(FLASH_VOR, h, sizeof h) || memcmp(h, "WXVO", 4) || h[8] != 32) return 0;
	uint32_t n = (uint32_t)(h[4] | h[5] << 8);
	return n <= VOR_MAX ? (int)n : 0;
}
static int fix(vor_t *o)		// a record as read: its texts ended, and is it one?
{
	o->ident[3] = 0; o->name[15] = 0;
	return o->hz >= 108000000u && o->hz < 118000000u;
}
int vordb_get(int i, vor_t *o)
{
	if (i < 0 || i >= vordb_count()) return 0;
	return flash_read(FLASH_VOR + 4096u + 32u * (uint32_t)i, o, sizeof *o) && fix(o);
}
static uint32_t cos1000(int32_t la) { double c = m_cos(la * (M_PI_D / 18000000.0)); return (uint32_t)(c * 1000.0 + 0.5); }
static uint32_t flat(const vor_t *v, int32_t la, int32_t lo, uint32_t c)	// how far, for the order only: a square, 1e-3 degree units
{
	int32_t dy = (v->lat_e5 - la) / 100, dx = v->lon_e5 / 100 - lo / 100;
	if (dx > 180000) dx -= 360000; else if (dx < -180000) dx += 360000;
	int64_t x = (int64_t)dx * c / 1000, d = x * x + (int64_t)dy * dy;
	return (uint32_t)(d >> 4);		// (at most 180000^2 + 180000^2 = 6.5e10: 4e9 after the shift)
}
int vordb_near_i(const uint8_t *w, int k) { return w[2 * k] | w[2 * k + 1] << 8; }
static void put(uint8_t *w, int k, uint32_t v) { w[2 * k] = (uint8_t)v; w[2 * k + 1] = (uint8_t)(v >> 8); }
static int root(uint32_t v) { uint32_t r = 0, b = 1u << 30; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (int)r; }
int vordb_near(int pos, int32_t la, int32_t lo, uint8_t *w, int max)
{
	int n = vordb_count(), k = 0; uint8_t *dw = w + 2 * max;
	vor_t b[8];
	uint32_t c = pos ? cos1000(la) : 0;
	for (int i = 0; i < n; i++) {
		if (!(i & 7) && !flash_read(FLASH_VOR + 4096u + 32u * (uint32_t)i, b, sizeof b)) return k;
		vor_t *v = &b[i & 7];
		if (!fix(v)) continue;
		if (!pos) { if (k >= max) return k; put(w, k++, (uint32_t)i); continue; }
		uint32_t d = (uint32_t)root(flat(v, la, lo, c));
		int j = k < max ? k : max - 1;
		if (k == max && d >= (uint32_t)vordb_near_i(dw, j)) continue;
		for (; j > 0 && (uint32_t)vordb_near_i(dw, j - 1) > d; j--) { put(w, j, (uint32_t)vordb_near_i(w, j - 1)); put(dw, j, (uint32_t)vordb_near_i(dw, j - 1)); }
		put(w, j, (uint32_t)i); put(dw, j, d);
		if (k < max) k++;
	}
	if (!pos) return k;
	for (int i = 0; i < k; i++) {		// and those by their real distance (0.1 km up to 6000 km), as the screen shows it
		vor_t v; int id = vordb_near_i(w, i);
		uint32_t d = vordb_get(id, &v) ? geo_metres_e5(la, lo, v.lat_e5, v.lon_e5) / 100u : 65535u; if (d > 65535u) d = 65535u;
		int j = i;
		for (; j > 0 && (uint32_t)vordb_near_i(dw, j - 1) > d; j--) { put(w, j, (uint32_t)vordb_near_i(w, j - 1)); put(dw, j, (uint32_t)vordb_near_i(dw, j - 1)); }
		put(w, j, (uint32_t)id); put(dw, j, d);
	}
	return k;
}
int vordb_find(uint32_t hz, const char *id, int pos, int32_t la, int32_t lo)
{
	int n = vordb_count(), best = -1; uint32_t bd = 0, c = pos ? cos1000(la) : 0;
	vor_t b[8];
	for (int i = 0; i < n; i++) {
		if (!(i & 7) && !flash_read(FLASH_VOR + 4096u + 32u * (uint32_t)i, b, sizeof b)) break;
		vor_t *v = &b[i & 7];
		if (!fix(v) || v->hz != hz || strcmp(v->ident, id)) continue;
		uint32_t d = pos ? flat(v, la, lo, c) : 0;
		if (best < 0 || d < bd) { best = i; bd = d; }
	}
	return best;
}
