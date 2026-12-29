// SPDX-License-Identifier: GPL-3.0-or-later
// Modifications Copyright (C) 2026 Manuel - EA7JRS
#pragma once
#include <stdint.h>
int flash_read(uint32_t addr, void *buf, uint32_t len);	// the data flash, read only
uint32_t flash_id(void);
#define FLASH_SETTINGS  0x71E000u	// WaveX settings: two 4 KB sectors used in turn, the only ones WaveX writes
#define FLASH_SETTINGS2 0x71F000u	// (above the stock codeplug, contacts and calibration; RadioFoundry's spare gap)
#define FLASH_SETTINGS_OLD 0xFFF000u	// before 0.6.5 (the stock firmware's "unallocated block" sentinel: left alone now)
#define FLASH_SYMS     0x750000u	// EA7JRS: the APRS symbols' pictures (symdb.c), right above the start-up picture; were 63 KB of program flash
#define FLASH_SYMS_END 0x770000u	// (32 sectors; the package takes 17)
#define FLASH_TXPIC    0x770000u	// APRS+ (EA7JRS): the picture to send by SSTV, 240x320 "WXTX" (the splash stays the firmware's own); 40 sectors
#define FLASH_TXPIC_END 0x79A000u
#define FLASH_IDDB     0x800000u	// the DMR ID database (header sector, then 24-byte records sorted by ID)
#define FLASH_IDDB_END 0xF68000u	// (was 0xF78000; the top 64 KB now holds the talkgroup names; 0xFB0000 before 1.1)
#define FLASH_TGDB     0xF68000u	// EA7JRS: DMR talkgroup names (tgdb.c), 16 sectors; was ~49 KB compiled into the program flash
#define FLASH_TGDB_END 0xF78000u
#define FLASH_TRACK    0xF78000u	// the GPS track (1.1): 12-byte points, a ring over 8 sectors
#define FLASH_TRACK_END 0xF80000u
#define FLASH_CH       0xF80000u	// your channels and zones (1.1): header, two sectors of zone member lists, 40-byte records
#define FLASH_CH_END   0xFB0000u
#define FLASH_TLE      0xFB0000u	// satellites from the website: "WXTL", count, then 176-byte records (one sector)
#define FLASH_SSDV     0xFB1000u	// APRS+ (EA7JRS): the last SSDV image, its 256-byte packets by number (7 sectors, 112)
#define FLASH_SSDV_END 0xFB8000u
#define FLASH_APRS     0xFB8000u	// APRS+: the APRS settings (aprs.c), two sectors used in turn (unused before)
#define FLASH_APRS2    0xFB9000u
#define FLASH_APMSG    0xFBA000u	// APRS+: the APRS messages, two sectors used in turn
#define FLASH_APMSG2   0xFBB000u
// WaveX 1.7 compatibility: 0xFBC000 (FLASH_CONTACTS) and 0xFBD000 (FLASH_WAYPT) kept free of WAVE-X+ sectors
#define FLASH_CONTACTS 0xFBC000u	// WaveX 1.7: DMR contacts made on the radio (one sector)
#define FLASH_WAYPT    0xFBD000u	// WaveX 1.7: waypoints (one sector)
#define FLASH_XPLUS_OLD  0xFBC000u	// legacy WAVE-X+ <= 2.0.13 xplus.c sectors (migrated once on boot)
#define FLASH_XPLUS2_OLD 0xFBD000u
#define FLASH_INBOX_OLD  0xFBE000u	// legacy WAVE-X+ <= 2.0.13 inbox.c sectors (migrated once on boot)
#define FLASH_INBOX2_OLD 0xFBF000u
#define FLASH_RPT      0xFC0000u	// repeaters from the website: "WXRP" header sector, then 32-byte records
#define FLASH_RPT_END  0xFF0000u
// WAVE-X+ dedicated area (0xFF0000..0xFFEFFF, 60 KB free below FLASH_SETTINGS_OLD, zero overlap with WaveX 1.7)
#define FLASH_XPLUS    0xFF0000u	// WAVE-X+ fork settings (xplus.c), two sectors used in turn
#define FLASH_XPLUS2   0xFF1000u
#define FLASH_INBOX    0xFF2000u	// WAVE-X+ MESSAGES > Inbox kept over power-off (inbox.c), two sectors used in turn
#define FLASH_INBOX2   0xFF3000u
#define FLASH_CARD     0xFF4000u	// WAVE-X+ Contact QR / ICE card (card.c), dedicated 4 KB sector
#define FLASH_VOR      0xFF5000u	// WAVE-X+ the VOR list from tools/vor.html (vordb.c): a header sector, then nine of records
#define FLASH_VOR_END  0xFFF000u
int flash_save(uint32_t addr, const void *buf, uint32_t len);
int flash_erase(uint32_t addr);			// a sector to FF
int flash_program(uint32_t addr, const void *buf, uint32_t len);	// into erased bytes (within one sector)
