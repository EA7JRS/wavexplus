// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// The VOR list in the flash (vordb.c) with 1152 made-up stations all over the world: the nearest 100 against the real
// distances of all of them, the search by ident, and a list that is missing or wrong.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/vordb.h"
#include "../src/flash.h"
#include "../src/geo.h"
static uint8_t mem[FLASH_VOR_END - FLASH_VOR];
int flash_read(uint32_t a, void *b, uint32_t n) { if (a < FLASH_VOR || a + n > FLASH_VOR_END) { printf("FAIL read outside the area\n"); exit(1); } memcpy(b, mem + (a - FLASH_VOR), n); return 1; }
static int n, bad;
static void ck(int ok, const char *what) { n++; if (!ok) bad++; printf("%s %s\n", ok ? "ok  " : "FAIL", what); }
static int cmp(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }
#define N 1152
int main(void)
{
	static vor_t v[N]; static uint8_t w[4 * VORDB_NEAR + 4]; vor_t o;
	memset(mem, 0xFF, sizeof mem);
	ck(vordb_count() == 0 && !vordb_get(0, &o) && vordb_near(1, 0, 0, w, VORDB_NEAR) == 0 && vordb_find(113700000, "SVL", 0, 0, 0) < 0, "a blank flash: no list");
	srand(1);
	for (int i = 0; i < N; i++) {
		snprintf(v[i].ident, 4, "%c%c%c", 'A' + i / 676 % 26, 'A' + i / 26 % 26, 'A' + i % 26); snprintf(v[i].name, 16, "Station %d", i);
		v[i].hz = 108000000u + 50000u * (uint32_t)(rand() % 200); v[i].lat_e5 = rand() % 15000000 - 7000000; v[i].lon_e5 = rand() % 36000000 - 18000000;
	}
	strcpy(v[N - 1].ident, v[0].ident); v[N - 1].hz = v[0].hz;	// the same ident and frequency twice: the nearest
	memcpy(mem, "WXVO", 4); mem[4] = N & 255; mem[5] = N >> 8; mem[6] = mem[7] = 0; mem[8] = 32; memcpy(mem + 4096, v, sizeof v);
	ck(vordb_count() == N, "1152 fit");
	static const int32_t at[][2] = { { 3653000, -619000 }, { 6000000, 17990000 }, { -4000000, -17990000 }, { 10000, 10000 } };
	for (int p = 0; p < 4; p++) {
		static uint32_t d[N]; w[4 * VORDB_NEAR] = 0xA5;
		for (int i = 0; i < N; i++) d[i] = geo_metres_e5(at[p][0], at[p][1], v[i].lat_e5, v[i].lon_e5);
		qsort(d, N, sizeof d[0], cmp);
		int k = vordb_near(1, at[p][0], at[p][1], w, VORDB_NEAR), up = 1, first = 1; uint32_t last = 0;
		for (int i = 0; i < k; i++) { vor_t *q = &v[vordb_near_i(w, i)]; uint32_t m = geo_metres_e5(at[p][0], at[p][1], q->lat_e5, q->lon_e5); if (m / 100 < last / 100 && last < 6500000u) up = 0; last = m; if (i < 10 && m != d[i]) first = 0; }
		char t[80]; snprintf(t, sizeof t, "at %d, %d: 100, in order, the first ten the nearest of all", (int)at[p][0], (int)at[p][1]);
		ck(k == VORDB_NEAR && up && first && w[4 * VORDB_NEAR] == 0xA5, t);
	}
	ck(vordb_find(v[500].hz, v[500].ident, 0, 0, 0) == 500 && vordb_find(v[500].hz + 50000, v[500].ident, 0, 0, 0) < 0, "an ident on its frequency only");
	ck(vordb_find(v[0].hz, v[0].ident, 1, v[N - 1].lat_e5, v[N - 1].lon_e5) == N - 1, "the same ident twice: the nearest");
	ck(!vordb_get(N, &o) && !vordb_get(-1, &o) && vordb_get(N - 1, &o), "a number outside the list");
	mem[5] = 0xFF; ck(vordb_count() == 0, "a count that does not fit: no list");
	printf("vordb_test: %d checks, %d failed\n", n, bad);
	return bad != 0;
}
