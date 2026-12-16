// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX+ DM-32: Reusable ISO/IEC 18004 QR Code encoder (Versions 1-6, Byte mode, ECC-L, up to 134 bytes).
// Zero static RAM: qr_t is allocated on the stack on demand.
#pragma once
#include <stdint.h>

#define QR_MAX_VER  6
#define QR_MAX_SIZE (17 + 4 * QR_MAX_VER)	// 41x41 modules
#define QR_MAX_BYTES 134			// Version 6-L byte-mode capacity

typedef struct {
	uint8_t ver;				// 1..6 (0 on error)
	uint8_t size;				// 21..41 modules per side
	uint8_t mask;				// chosen mask 0..7
	uint8_t mod[(QR_MAX_SIZE * QR_MAX_SIZE + 7) / 8];	// 1 bit per module (1 = dark)
} qr_t;

// Encode raw bytes (len: 1..134) into q using the smallest Version 1..6 (ECC-L) and best mask (0..7).
// Returns version (1..6) on success, 0 on error (len <= 0 or len > QR_MAX_BYTES).
int qr_encode(qr_t *q, const uint8_t *data, int len);

// Convenience wrapper for NUL-terminated strings.
int qr_encode_str(qr_t *q, const char *s);

// Read module at (x, y): 1 = dark, 0 = light (out-of-bounds returns 0 = quiet zone).
static inline int qr_get(const qr_t *q, int x, int y)
{
	if (!q || x < 0 || y < 0 || x >= q->size || y >= q->size) return 0;
	int idx = y * q->size + x;
	return (q->mod[idx >> 3] >> (idx & 7)) & 1;
}
