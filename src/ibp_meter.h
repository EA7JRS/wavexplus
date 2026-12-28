// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the IBP dash meter and the grid of what was heard (ibp.h has the beacons and the schedule). How well a beacon
// is heard comes from the signal level alone: no audio and no Morse decoding needed, so it works on any receiver that
// gives a level every 100 ms (dBm or dBuV). Kept apart from ibp.c so a radio that only shows the beacon (RT-880G) does
// not carry it.
#pragma once
#include "ibp.h"

extern const char *const ibp_where[IBP_N];      // where each beacon is (the full app shows it; the RT-880G, the locator)

#define IBP_BINS 100            // 100 ms bins in a 10 s slot

// One slot's levels: put a level (dB, any reference) for each 100 ms bin, then read
typedef struct { int16_t lv[IBP_BINS]; uint8_t got[(IBP_BINS + 7) / 8]; } ibp_meter_t;
void ibp_meter_clear(ibp_meter_t *m);
void ibp_meter_put(ibp_meter_t *m, int bin, int level_db);      // bin = ms since the slot started / 100
typedef struct {
	uint8_t heard;          // the callsign stands out of the noise (6 dB)
	uint8_t dashes;         // 0..4: 100 W, 10 W, 1 W, 100 mW heard in a row (0: callsign only, or not heard)
	int8_t snr;             // dB, key-down over key-up in the callsign
} ibp_result_t;
ibp_result_t ibp_meter_read(const ibp_meter_t *m);

// What has been heard: one cell per beacon and band
#define IBP_UNSEEN 0xFFu
typedef struct { uint8_t res; int8_t snr; uint16_t min; } ibp_cell_t;  // res: IBP_UNSEEN, 0 nothing, 1 callsign, 2..5 = 1..4 dashes; min: minute of the UTC day
extern ibp_cell_t ibp_grid[IBP_N][IBP_NB];
void ibp_grid_clear(void);
void ibp_grid_put(int beacon, int band, ibp_result_t r, uint32_t sod);
