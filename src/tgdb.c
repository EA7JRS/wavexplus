// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the DMR talkgroup-name database in the data flash at FLASH_TGDB (it was compiled in, ~49 KB of program
// flash). Blob: "WXTG", count, pool offset, then count {id, name-offset} sorted by id, then the packed names. The
// installer writes it right after the firmware (tools/flasher-template.html). Binary search over the index by flash
// reads, one-entry cache; 32 bytes of static RAM, no heap.
#include <string.h>
#include "tgdb.h"
#include "flash.h"
static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int loaded, ready;
static uint32_t tg_n, tg_pool;
static uint32_t cache_id = 0xFFFFFFFFu;
static char cache[32];
static void tgdb_load(void)
{
	uint8_t h[16];
	loaded = 1; ready = 0; tg_n = 0;
	if (flash_read(FLASH_TGDB, h, sizeof h) && !memcmp(h, "WXTG", 4)) {
		tg_n = rd32(h + 4); tg_pool = rd32(h + 8);
		ready = tg_n > 0 && tg_n < 100000u && tg_pool >= 16u + tg_n * 8u;
	}
}
const char *tgs_db_find(uint32_t id)
{
	if (!loaded) tgdb_load();
	if (!ready) return 0;
	if (id == cache_id && cache[0]) return cache;
	int lo = 0, hi = (int)tg_n - 1;
	while (lo <= hi) {
		int mid = lo + ((hi - lo) >> 1);
		uint8_t rec[8];
		if (!flash_read(FLASH_TGDB + 16u + (uint32_t)mid * 8u, rec, 8)) return 0;
		uint32_t cur = rd32(rec);
		if (cur == id) {
			if (!flash_read(FLASH_TGDB + tg_pool + rd32(rec + 4), (uint8_t *)cache, sizeof cache - 1)) return 0;
			cache[sizeof cache - 1] = 0; cache_id = id;
			return cache;
		}
		if (cur < id) lo = mid + 1; else hi = mid - 1;
	}
	return 0;
}
void tgdb_reset(void) { loaded = 0; cache_id = 0xFFFFFFFFu; cache[0] = 0; }

uint32_t tgdb_count(void) { if (!loaded) tgdb_load(); return ready ? tg_n : 0; }	// EA7JRS: for browsing the talkgroups

int tgdb_get(uint32_t i, uint32_t *id, char *name, int max)	// EA7JRS: entry i (sorted by id)
{
	if (!loaded) tgdb_load();
	if (!ready || i >= tg_n || max < 1) return 0;
	uint8_t rec[8];
	if (!flash_read(FLASH_TGDB + 16u + i * 8u, rec, 8)) return 0;
	*id = rd32(rec);
	char tmp[32];
	if (!flash_read(FLASH_TGDB + tg_pool + rd32(rec + 4), (uint8_t *)tmp, sizeof tmp - 1)) return 0;
	tmp[sizeof tmp - 1] = 0;
	int n = 0; while (tmp[n] && n < max - 1) { name[n] = tmp[n]; n++; } name[n] = 0;
	return 1;
}
