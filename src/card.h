// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX+ DM-32: Contact QR (MECARD:) & ICE (In Case of Emergency) card storage and formatting.
// Dedicated 4 KB SPI flash sector FLASH_CARD (0xFF0000u, from flash.h); saved_t untouched; 0 B static RAM.
#pragma once
#include <stdint.h>

#ifndef FLASH_CARD
#define FLASH_CARD 0xFF0000u	// EA7JRS: off FLASH_XPLUS (0xFBC000); flash.h is the real source of truth
#endif

#define CARD_MAGIC 0x31435857u	// "WXC1"

typedef struct {
	uint32_t magic;
	uint16_t version;
	uint8_t  ice_on_lock;	// 1: allow opening read-only ICE card while keypad is locked
	uint8_t  flags;		// reserved
	// Contact QR fields
	char name[28];
	char phone[20];
	char email[36];
	char qth[28];
	// ICE (In Case of Emergency) fields
	char ice_name[28];
	char ice_phone[20];
	char blood[8];
	char med_note[48];
	uint32_t crc32;
} card_t;

void card_defaults(card_t *c);
uint32_t card_crc32(const card_t *c);
int  card_valid(const card_t *c);
int  card_load(card_t *c);		// returns 1 if valid from flash, 0 if defaults loaded
int  card_save(card_t *c);		// updates magic/version/crc32 and writes FLASH_CARD; returns 1 on OK

// Format MECARD: string (max 134 bytes for QR V6-L) with proper escaping of reserved chars (: ; , backslash)
// Prioritizes N (name + callsign), TEL, EMAIL, ADR (QTH). Sets *truncated = 1 if anything was trimmed.
int  card_fmt_mecard(const card_t *c, const char *callsign, char *out, int cap, int *truncated);

// Format compact ICE text for scannable ICE QR (max 134 bytes). Sets *truncated = 1 if trimmed.
int  card_fmt_ice(const card_t *c, const char *callsign, char *out, int cap, int *truncated);
