// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: P25 Phase 2 receive, from symbols to bursts (p25p2_frm.h).
#include "p25p2_frm.h"
#include "air_syms.h"

#define ISCH_MASK   0xFFFFFFFFFFull
#define FIND_ERRS   3	// bits off a sync taken while searching (noise gives one in about 10^4 s)
#define SLIP_ERRS   2	// ... to move a lock to a sync found where none was due
#define LOST_BURSTS 6	// boundaries in a row with neither a sync nor a readable ISCH: 180 ms

static int pop40(uint64_t v) { int n = 0; for (v &= ISCH_MASK; v; v &= v - 1) n++; return n; }
static int sync_errs(uint64_t reg)
{
	int a = pop40(reg ^ P25P2_S_ISCH), b = pop40(reg ^ P25P2_S_ISCH_CCH);
	return a < b ? a : b;
}
void p25p2_frm_init(p25p2_frm_t *f, p25p2_rx_t *rx) { memset(f, 0, sizeof *f); f->rx = rx; }
void p25p2_frm_reset(p25p2_frm_t *f)
{
	if (f->locked) { f->stats.lost++; p25p2_rx_lost(f->rx); }
	f->locked = 0; f->run = 0; f->miss = 0; f->at = 0;
}
// The sync just ended: its last 10 symbols are the burst's first
static void align(p25p2_frm_t *f)
{
	for (int i = 0; i < P25P2_ISCH_SYMS; i++) air_sym_put(f->burst, (uint16_t)i, (uint8_t)((f->reg >> (2 * (P25P2_ISCH_SYMS - 1 - i))) & 3));
	f->at = P25P2_ISCH_SYMS; f->miss = 0;
}
void p25p2_frm_sym(p25p2_frm_t *f, uint8_t dibit)
{
	f->reg = (f->reg << 2 | (dibit & 3u)) & ISCH_MASK;
	if (f->run < 0xFFFF) f->run++;
	if (!f->locked) {
		if (f->run >= 2 * P25P2_ISCH_SYMS && sync_errs(f->reg) <= FIND_ERRS) { f->locked = 1; f->stats.locks++; f->stats.syncs++; align(f); }
		return;
	}
	air_sym_put(f->burst, f->at, dibit);
	f->at++;
	if (f->at == P25P2_ISCH_SYMS) {		// the ISCH ahead of this burst is whole: a sync, a place, or neither
		uint16_t info; uint8_t errs;
		if (p25p2_isch_decode(f->reg, &info, &errs) != P25P2_ISCH_NONE) { f->stats.syncs++; f->miss = 0; }
		else {
			f->stats.misses++;
			if (++f->miss >= LOST_BURSTS) { f->locked = 0; f->run = 0; f->at = 0; f->stats.lost++; p25p2_rx_lost(f->rx); return; }
		}
	} else if (f->at != P25P2_ISCH_SYMS && f->at < P25P2_BURST_SYMS && sync_errs(f->reg) <= SLIP_ERRS && f->miss) {
		// a clean sync where none was due, after boundaries that showed none: the symbol clock slipped. From here
		f->stats.slips++; p25p2_rx_lost(f->rx); align(f);
		return;
	}
	if (f->at == P25P2_BURST_SYMS) { p25p2_rx_burst(f->rx, f->burst); f->at = 0; }
}
