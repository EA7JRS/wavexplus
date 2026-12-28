// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: NCDXF / IARU International Beacon Project (IBP). 18 beacons take turns on 14.100, 18.110, 21.150, 24.930 and
// 28.200 MHz: 10 s each (the callsign at 22 WPM, then four 1 s dashes at 100 W, 10 W, 1 W and 100 mW), a 3-minute cycle
// aligned to UTC midnight; each beacon starts on 14.100 and steps up one band every slot. The same table and schedule as
// the APRS LoRa+ app (HamLayers.kt), so both show the same beacon at the same time.
// Which beacon is on the air comes from the clock (GPS); how well it is heard, from the signal level alone: no audio
// and no Morse decoding needed, so it works on any receiver that gives a level every 100 ms (dBm or dBuV).
// Pure C, shared with the RT-880G firmware (core/wavexplus): copied, not edited there.
#pragma once
#include <stdint.h>

#define IBP_N    18             // beacons
#define IBP_NB   5              // bands
#define IBP_BINS 100            // 100 ms bins in a 10 s slot

typedef struct { const char *call, *grid, *where; } ibp_beacon_t;
extern const ibp_beacon_t ibp_beacons[IBP_N];   // in slot order, as www.ncdxf.org/beacon lists them
extern const uint32_t ibp_hz[IBP_NB];           // 14100000 .. 28200000
extern const char *const ibp_band_name[IBP_NB]; // "20m" .. "10m"

int ibp_band(uint32_t hz);                      // the band whose frequency is within 1 kHz of hz, or -1
int ibp_slot(uint32_t sod);                     // seconds of the UTC day -> slot 0..17 of the cycle
int ibp_on_air(int band, uint32_t sod);         // the beacon on that band now
int ibp_band_of(int beacon, uint32_t sod);      // the band that beacon is on now, or -1 (off: 13 of 18 slots)
int ibp_wait(int beacon, int band, uint32_t sod); // seconds until it starts on that band (0: on the air now)
int ibp_pos(int beacon, int32_t *lat_e5, int32_t *lon_e5); // centre of its 6-character locator; 0 if none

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
