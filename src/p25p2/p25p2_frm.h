// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: P25 Phase 2 receive, from symbols to bursts. The outbound carrier never stops: a burst is 180 symbols, and
// the 20-symbol ISCH sits across each boundary, its last 10 symbols opening the burst. A sync ISCH (S-ISCH) is at most
// three bursts away; the others carry the burst's place (I-ISCH) and are read by the engine (p25p2_rx.c).
#pragma once
#include "p25p2_rx.h"

typedef struct {
	uint16_t locks, syncs, misses, slips, lost;	// searches that ended in a lock; boundaries with a sync or a good ISCH; without; re-aligned; given up
} p25p2_frm_stats_t;
typedef struct {
	p25p2_rx_t *rx;
	uint64_t reg;				// the last 20 symbols, the newest in bits 1-0
	uint16_t run;				// symbols since the last reset (saturates): how much of reg is real
	uint8_t locked, miss;
	uint16_t at;				// symbols of the burst in hand
	uint8_t burst[P25P2_BURST_BYTES];
	p25p2_frm_stats_t stats;
} p25p2_frm_t;

void p25p2_frm_init(p25p2_frm_t *f, p25p2_rx_t *rx);
void p25p2_frm_reset(p25p2_frm_t *f);		// after a retune or a gap in the samples: search again (the engine is told)
void p25p2_frm_sym(p25p2_frm_t *f, uint8_t dibit);
static inline int p25p2_frm_locked(const p25p2_frm_t *f) { return f->locked; }
