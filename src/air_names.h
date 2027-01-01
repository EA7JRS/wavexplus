// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the air band's channel names and what each frequency is for. Pure; the AIR app uses it, tests/air_names_test.c
// checks it.
//
// Channel names (EUROCONTROL's 8.33 kHz user guide): in the voice band, 117.975-137 MHz, each 25 kHz block starting at
// b (ending in .000, .025, .050, .075) holds one 25 kHz channel, named b, and three 8.33 kHz channels named b+5, b+10 and
// b+15 kHz, on b, b+8.333 and b+16.667 kHz. Controllers and charts give the name, not the frequency: 132.010 is on
// 132.00833. The name b and the name b+5 share a carrier; which one is meant is the step (25 or 8.33 kHz), which also
// sets the AM filter.
//
// What a frequency is for: ICAO Annex 10, Volume V (as tabled in COIT's "Elementos técnicos para la gestión de
// frecuencias en espacios complejos: entornos aeronáuticos", 2009): 121.5 emergency, 121.4 and 121.6 the nearest
// others; 121.6-121.9917 aerodrome surface; 122-123.05, 123.15-123.6917 and 129.7-130.8917 national; 123.1 SAR;
// 123.45 air to air; 136.9-136.975 data link. 108-111.975 ILS on odd tenths, VOR on the rest; 111.975-117.975 VOR.
// ACARS as EUROCONTROL lists it for Europe (SITA 131.525 and 131.725, ARINC 131.825). 243 MHz the military emergency
// frequency (ITU Radio Regulations); 225-400 MHz military aviation (UHF, AM).
#ifndef AIR_NAMES_H
#define AIR_NAMES_H
#include <stdint.h>

#define AIR_MIL_GUARD 243000000u
static inline int air_voice_band(uint32_t hz) { return hz >= 117975000u && hz <= 137000000u; }
static inline int air_uhf_band(uint32_t hz) { return hz >= 225000000u && hz < 400000000u; }

// the channel name (in Hz, whole kHz) of a frequency, for the step in use; a frequency off the 8.33 grid or outside the
// voice band is its own name
static inline uint32_t air_chan_name(uint32_t hz, int step833)
{
	if (!air_voice_band(hz)) return hz;
	uint32_t b = hz / 25000u * 25000u, r = hz - b;
	if (r == 0) return step833 ? b + 5000u : b;
	if (r >= 8330u && r <= 8336u) return b + 10000u;
	if (r >= 16664u && r <= 16670u) return b + 15000u;
	return hz;
}

// a frequency typed as a channel name: the real frequency. *kind: 0 not a channel name (left as typed), 1 a 25 kHz
// channel, 2 an 8.33 kHz one
static inline uint32_t air_name_to_hz(uint32_t name, int *kind)
{
	int k = 0; uint32_t hz = name;
	if (air_voice_band(name)) {
		uint32_t b = name / 25000u * 25000u, r = name - b;
		if (r == 0) k = 1;
		else if (r == 5000u) { k = 2; hz = b; }
		else if (r == 10000u) { k = 2; hz = b + 8333u; }
		else if (r == 15000u) { k = 2; hz = b + 16667u; }
	}
	if (kind) *kind = k;
	return hz;
}

// what the frequency is for, in a few words ("" when nothing special is known of it)
static inline const char *air_role(uint32_t hz)
{
	uint32_t n = air_chan_name(hz, 1);	// (the voice band by its name, so 8.33 channels fall in their part)
	if (hz == AIR_MIL_GUARD) return "Military emergency";
	if (air_uhf_band(hz)) return "Military UHF";
	if (hz >= 108000000u && hz < 117975000u) return hz < 112000000u && (hz / 100000u) % 2u ? "ILS localizer" : "VOR";
	if (!air_voice_band(hz)) return "";
	if (hz == 121500000u) return "Emergency";
	if (hz > 121400000u && hz < 121600000u) return "Emergency guard band";
	if (n >= 121600000u && n <= 121995000u) return "Aerodrome surface";
	if (hz == 123100000u) return "SAR auxiliary";
	if (hz == 123450000u) return "Air to air";
	if (hz == 131525000u || hz == 131725000u || hz == 131825000u) return "ACARS data";
	if (hz >= 136900000u && hz <= 136975000u) return "Data link (VDL)";
	if ((n >= 122000000u && n <= 123050000u) || (n >= 123150000u && n <= 123695000u) || (n >= 129700000u && n <= 130895000u)) return "National voice";
	return "ATC voice";
}
#endif
