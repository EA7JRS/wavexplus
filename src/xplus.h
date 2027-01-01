// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: this fork's own few settings that have no room in saved.x since WaveX 1.5 (its SAME county codes
// took x[178..187]): kept in their own flash sector (FLASH_XPLUS, the one the fork's SAME codes had), read once at
// power on and written when one changes (they change seldom: typed or toggled by hand).
#pragma once
#include <stdint.h>

enum { XP_MMSI1 = 0, XP_MMSI2 = 4, XP_APRSHZ = 12, XP_ROWS2 = 16, XP_SIDE = 24, XP_FSKHZ = 48, XP_PAGERHZ = 52, XP_LANG = 56, XP_CWKEYER = 57, XP_CWWPM = 58, XP_CWPADDLE = 59, XP_CWHANG = 60, XP_LAST_H = 61, XP_LAST_M = 62, XP_LAST_OK = 63, XP_TXRANGE = 64, XP_APPORDER = 65, XP_CWFLT = 66, XP_CWPITCH = 67, XP_DSPAGC = 68, XP_NB = 69, XP_FMP = 70, XP_MARFAV = 82, XP_CWSIDE = 93, XP_CWPRAC = 94, XP_FMPN = 95,
	// EA7JRS: Settings rows 117 on (the slot map was full): Lone Worker timer, auto 1750 Hz tone burst, AMS, Emergency revert (mode, zone, u16 channel)
	XP_LONEWORK = 175, XP_TBURST = 176, XP_AMS = 177, XP_EREV = 178, XP_EREVZ = 179, XP_EREVC = 180, XP_EXTKEY = 182, XP_FMMONO = 183, XP_FMBASS = 184, XP_FMSEEK = 185, XP_FMTA = 186, XP_SMUTE = 187, XP_SCRAMBLE = 188, XP_CWWEIGHT = 189,	// EA7JRS 2.1.7: CW keyer weight (was XP_SPARE1; existing records have 0 here = index 0 = 3.0)
	XP_CWACS = 190,	// EA7JRS 2.1.7: CW auto character spacing on/off (was free; existing records have 0 = off)
	XP_CWMEM = 191,	// EA7JRS 2.1.7: the CW keyer's 4 message memories, 32 bytes each (zero-filled on existing records)
	XP_CWOFFSET = 319,	// EA7JRS 2.1.7: CW offset trim index (0 = 0 Hz; existing records read 0 = none)
	XP_SSBBFO = 320,	// EA7JRS 2.1.7: SSB offset (BFO) index (0 = 1500 Hz, the prior fixed value; existing records read 0 = 1500)
	XP_TETKEY = 321,	// EA7JRS: TETRA SCKs, 4 networks x 15 bytes (MCC u16, MNC u16, alg u8, key[10]); 0 alg = empty
	XP_TETMEM = 381,	// EA7JRS: TETRA frequency memories, 8 x u32 LE (Hz; 0 empty)
	XP_ASL = 413,	// EA7JRS 2.1.48: AllStarLink (asl.h): the last 8 nodes (u32 LE) and the three command digits; 0 on existing records = none, the standard digits
	XP_N = 448, XP_NJ = 413, XP_NI = 321, XP_NH = 320, XP_NG = 319, XP_NF = 191, XP_NE = 175, XP_ND = 95, XP_NC = 93, XP_NB_ = 82, XP_NA = 70, XP_N9 = 66, XP_N8 = 64, XP_N2 = 16, XP_N3 = 48, XP_N4 = 52, XP_N5 = 56, XP_N6 = 57, XP_N7 = 61 };
#define XP_TETKEY_N 4
#define XP_TETKEY_LEN 15
#define XP_TETMEM_N 8
#define XP_CWMEM_N 4
#define XP_CWMEM_LEN 32	// Marine DSC's two MMSIs (LE u32), the custom APRS frequency (Hz, LE u32); 8-11: Settings rows 91-94 (EA7JRS: SSB filter, AM filter, FM narrow, RX DSP; ui.c slot); 16-23: rows 95 on (dual watch hold and TX side); 24-47: the other side's own settings (ui.c side_*). XP_N2: the size before (records of 16 bytes are read and taken over); 48-51: the APRS FSK 4800 frequency (Hz, LE u32); XP_N3: the size before that (LPS3)
// 70-81: the FM radio's 10 presets (fmpre.h, 12 bytes). They were at saved.x[166..177], the bytes of Settings rows 80-90
// (Roger level to About) and of Marine DSC's Auto channel: each wrote over the other. XP_NA: the size before (LPSA)
// 82-92: the marine channels marked as favourites, a bit a channel number 1-88 (marvfo.inc). XP_NB_: the size before (LPSB)
// 93-94: Settings > CW sidetone and CW practice (2.0.8). XP_NC: the size before (LPSC)
// 95-174: the FM presets' names, 8 bytes each, as the station sent it (2.0.11). XP_ND: the size before (LPSD)
uint8_t *xplus(void);			// the bytes (loaded on first use)
void xplus_save(void);			// after a change
void xplus_later(void);			// a change made often (the A/B swap): saved a few seconds later, one write for a run
void xplus_tick(uint32_t ms);		// (settings_tick)
void xplus_flush(void);			// now, if one is waiting (power off)
