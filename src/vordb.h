// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the VOR list from the web installer (tools/vor.html), in the data flash at FLASH_VOR. To listen and identify,
// not to navigate. "WXVO", count (u16) at 4, record size 32 at 8; the records from the second sector.
#pragma once
#include <stdint.h>
typedef struct { char ident[4]; uint32_t hz; int32_t lat_e5, lon_e5; char name[16]; } vor_t;	// 32 bytes, as in the flash
int vordb_count(void);				// 0: no list
int vordb_get(int i, vor_t *o);
// The nearest to a place, by distance: their numbers in the list into o (2 bytes each, low first), at most max; how many.
// work: 4 bytes for each of max. With pos 0 the first ones, in the list's order
#define VORDB_NEAR 100
int vordb_near(int pos, int32_t la, int32_t lo, uint8_t *work, int max);
int vordb_near_i(const uint8_t *work, int k);
int vordb_find(uint32_t hz, const char *ident, int pos, int32_t la, int32_t lo);	// that ident on that frequency (the nearest): its number, -1 none
