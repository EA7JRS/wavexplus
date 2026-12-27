// SPDX-License-Identifier: GPL-3.0-or-later
// Modifications Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: a 4-level FSK demodulator for the receive audio tap (8 kHz): NXDN (2400 symbols/s) and P25 (4800)
#pragma once
#include <stdint.h>
typedef void (*fsk4_frame_fn)(const int8_t *sym, int n);	// symbols -3, -1, +1, +3, the sync first
typedef struct {
	int sps;			// upsampled (24 kHz) samples per symbol: 10 for 2400, 5 for 4800
	const int8_t *sync; int nsync;	// the frame sync's symbols
	int frame_syms;			// symbols per frame, the sync included
	fsk4_frame_fn frame;
	// Optional, for modes whose frames differ in length (P25): once head_syms symbols of a frame are in, head()
	// says how long the frame is (symbols), or 0 to hunt for the next sync from here (it has used the frame)
	int (*head)(const int8_t *sym, int n);
	int head_syms;
	int rrc5;			// the RRC matched filter at 5 samples a symbol: 1 M17's (0.5), 2 NXDN 9600's (0.2)
	int idump;			// EA7JRS: P25 (C4FM): integrate and dump over each symbol, clicks clipped
	int gmsk;			// EA7JRS: D-STAR GMSK matched filter (integrate and dump over the symbol centre)
	int (*gmsk_voice)(int j);	// EA7JRS: with gmsk, 1 if symbol j of the chunk is a voice bit (filter it); the slow-data
					// bits are left on a single sample so the matched filter's spill doesn't touch them
	// EA7JRS: D-STAR: a real sync only every this many frames (its data sync starts every third 672-symbol chunk). The
	// frames between are taken where they fall, with no sync looked for; only a missing real sync counts as a miss, and
	// there, where it must be, a weaker match is enough (0 or 1: a sync every frame, as before)
	int sync_every;
	// EA7JRS: an optional second sync, correlated only while tracking and only where the main sync was not found. When
	// it matches there, fsk4_alt is set for the frame handed over next (M17: the EOT burst 555D that ends a stream a
	// sender like MMDVMHost leaves without the stop bit). NULL (every other mode): off, nothing changes.
	const int8_t *sync2; int nsync2;
	// EA7JRS: an optional second PRIMARY sync, hunted for alongside the main one (same length). When a lock begins on
	// it, fsk4_which is 1 and tracking follows it (M17: the packet sync 75FF, so a packet transmission locks where a
	// voice one does not). NULL (every other mode): off, only the main sync is hunted, nothing changes.
	const int8_t *sync_b; int nsync_b;
} fsk4_cfg_t;
void fsk4_start(const fsk4_cfg_t *cfg);
void fsk4_samples(const int16_t *x, int n);
int fsk4_locked(void);
void fsk4_resync(void);
extern uint32_t fsk4_syncs, fsk4_lost;
extern int fsk4_next_ok;
extern int fsk4_alt;	// EA7JRS: the frame being handed over was followed by the cfg's sync2, not its main sync (see sync2)
extern int fsk4_which;	// EA7JRS: 0 the main sync locked, 1 the cfg's sync_b (see sync_b)
extern int fsk4_pol;
// EA7JRS: what came before the first sync of a lock: fsk4_pre_syms symbols, sliced back from it at its level and
// timing, handed to fsk4_pre (D-STAR: its radio header and the first voice frame; M17: its LSF frame). Set after
// fsk4_start (which clears it). It returns 1 when this was no sync after all (M17: its LSF sync, the stream's upside
// down, right after the preamble): the hunt goes on
extern int (*fsk4_pre)(const int8_t *sym, int n);
extern int fsk4_pre_syms;
const uint8_t *fsk4_rel_of(const int8_t *s);	// EA7JRS: each symbol's sureness (sign bit high nibble, size bit low)
void *fsk4_borrow(uint32_t *bytes);	// EA7JRS (TETRA phase 2)
