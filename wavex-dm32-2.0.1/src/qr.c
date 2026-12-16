// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX+ DM-32: ISO/IEC 18004 QR Code encoder (Versions 1-6, Byte mode, ECC-L, up to 134 bytes).
// Evaluates all 8 standard masks for optimal scannability. Zero static RAM.
#include <string.h>
#include "qr.h"

// Version 1..6 ECC-L parameters (ISO/IEC 18004 Table 9):
// total data bytes, EC bytes per block, number of blocks, alignment pattern center (0 for V1).
typedef struct { uint8_t data_bytes, ec_per_blk, nblk, align; } qr_ver_t;
static const qr_ver_t VER[QR_MAX_VER] = {
	{  19,  7, 1,  0 },	// V1 (21x21): max 17 byte-mode chars
	{  34, 10, 1, 18 },	// V2 (25x25): max 32 byte-mode chars
	{  55, 15, 1, 22 },	// V3 (29x29): max 53 byte-mode chars
	{  80, 20, 1, 26 },	// V4 (33x33): max 78 byte-mode chars
	{ 108, 26, 1, 30 },	// V5 (37x37): max 106 byte-mode chars
	{ 136, 18, 2, 34 },	// V6 (41x41): 2 blocks of (68 data + 18 EC), max 134 byte-mode chars
};

// Precomputed 15-bit format info for ECC-L (01) + mask 0..7, XORed with 0x5412 (ISO/IEC 18004 Annex C)
static const uint16_t FMT_L[8] = {
	0x77C4, 0x72F3, 0x7DAA, 0x789D, 0x662F, 0x6318, 0x6C41, 0x6976
};

// GF(256) multiply with primitive polynomial 0x11D
static uint8_t gf_mul(uint8_t a, uint8_t b)
{
	uint8_t r = 0;
	for (int i = 0; i < 8; i++) {
		if (b & 1) r ^= a;
		uint8_t hi = (uint8_t)(a & 0x80);
		a <<= 1;
		if (hi) a ^= 0x1D;
		b >>= 1;
	}
	return r;
}

// Compute Reed-Solomon EC codewords (degree = ec_len, max 26)
static void rs_encode(const uint8_t *data, int data_len, uint8_t *ec, int ec_len)
{
	uint8_t gen[27];
	memset(gen, 0, sizeof gen);
	gen[0] = 1;
	uint8_t root = 1;
	for (int i = 0; i < ec_len; i++) {
		for (int j = i + 1; j > 0; j--)
			gen[j] = (uint8_t)(gen[j - 1] ^ gf_mul(gen[j], root));
		gen[0] = gf_mul(gen[0], root);
		root = gf_mul(root, 2);
	}
	// gen[ec_len] == 1 (highest degree), gen[0] == lowest
	memset(ec, 0, (size_t)ec_len);
	for (int i = 0; i < data_len; i++) {
		uint8_t factor = (uint8_t)(data[i] ^ ec[0]);
		memmove(ec, ec + 1, (size_t)(ec_len - 1));
		ec[ec_len - 1] = 0;
		for (int j = 0; j < ec_len; j++)
			ec[j] ^= gf_mul(gen[ec_len - 1 - j], factor);
	}
}

static inline void bit_set(uint8_t *buf, int size, int x, int y, int v)
{
	int idx = y * size + x;
	if (v) buf[idx >> 3] |= (uint8_t)(1u << (idx & 7));
	else   buf[idx >> 3] &= (uint8_t)~(1u << (idx & 7));
}
static inline int bit_get(const uint8_t *buf, int size, int x, int y)
{
	int idx = y * size + x;
	return (buf[idx >> 3] >> (idx & 7)) & 1;
}

static void draw_finder(uint8_t *mod, uint8_t *func, int sz, int cx, int cy)
{
	for (int dy = -4; dy <= 4; dy++) {
		for (int dx = -4; dx <= 4; dx++) {
			int x = cx + dx, y = cy + dy;
			if (x < 0 || y < 0 || x >= sz || y >= sz) continue;
			int adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
			int d = adx > ady ? adx : ady;
			bit_set(func, sz, x, y, 1);
			bit_set(mod, sz, x, y, (d != 2 && d != 4) ? 1 : 0);
		}
	}
}

static void draw_align(uint8_t *mod, uint8_t *func, int sz, int cx, int cy)
{
	for (int dy = -2; dy <= 2; dy++) {
		for (int dx = -2; dx <= 2; dx++) {
			int adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
			int d = adx > ady ? adx : ady;
			bit_set(func, sz, cx + dx, cy + dy, 1);
			bit_set(mod, sz, cx + dx, cy + dy, d != 1 ? 1 : 0);
		}
	}
}

static void write_format(uint8_t *mod, uint8_t *func, int sz, int mask)
{
	uint16_t bits = FMT_L[mask & 7];
	// Around top-left finder
	static const uint8_t fx[15] = { 8,8,8,8,8,8,8,8, 7,5,4,3,2,1,0 };
	static const uint8_t fy[15] = { 0,1,2,3,4,5,7,8, 8,8,8,8,8,8,8 };
	for (int i = 0; i < 15; i++) {
		int v = (bits >> i) & 1;
		bit_set(func, sz, fx[i], fy[i], 1);
		bit_set(mod, sz, fx[i], fy[i], v);
		// Second copy: bottom-left (bits 0..6) and top-right (bits 7..14)
		int x2 = i < 8 ? (sz - 1 - i) : 8;
		int y2 = i < 8 ? 8 : (sz - 15 + i);
		bit_set(func, sz, x2, y2, 1);
		bit_set(mod, sz, x2, y2, v);
	}
	// Dark module at (8, sz - 8)
	bit_set(func, sz, 8, sz - 8, 1);
	bit_set(mod, sz, 8, sz - 8, 1);
}

static int mask_bit(int m, int x, int y)
{
	switch (m) {
	case 0: return ((x + y) & 1) == 0;
	case 1: return (y & 1) == 0;
	case 2: return (x % 3) == 0;
	case 3: return ((x + y) % 3) == 0;
	case 4: return (((y / 2) + (x / 3)) & 1) == 0;
	case 5: return ((x * y) % 2 + (x * y) % 3) == 0;
	case 6: return ((((x * y) % 2) + ((x * y) % 3)) & 1) == 0;
	default: return ((((x + y) & 1) + ((x * y) % 3)) & 1) == 0;
	}
}

// ISO/IEC 18004 Section 7.8.3.1 penalty score (lower is better)
static int penalty_score(const uint8_t *mod, int sz)
{
	int score = 0;
	// Rule 1: 5+ same-color modules in a row/col
	for (int y = 0; y < sz; y++) {
		int run = 1, prev = bit_get(mod, sz, 0, y);
		for (int x = 1; x < sz; x++) {
			int cur = bit_get(mod, sz, x, y);
			if (cur == prev) { if (++run == 5) score += 3; else if (run > 5) score += 1; }
			else { prev = cur; run = 1; }
		}
	}
	for (int x = 0; x < sz; x++) {
		int run = 1, prev = bit_get(mod, sz, x, 0);
		for (int y = 1; y < sz; y++) {
			int cur = bit_get(mod, sz, x, y);
			if (cur == prev) { if (++run == 5) score += 3; else if (run > 5) score += 1; }
			else { prev = cur; run = 1; }
		}
	}
	// Rule 2: 2x2 same-color blocks
	for (int y = 0; y < sz - 1; y++) {
		for (int x = 0; x < sz - 1; x++) {
			int c = bit_get(mod, sz, x, y);
			if (c == bit_get(mod, sz, x + 1, y) && c == bit_get(mod, sz, x, y + 1) && c == bit_get(mod, sz, x + 1, y + 1))
				score += 3;
		}
	}
	// Rule 3: finder-like 1:1:3:1:1 patterns (10111010000 or 00001011101)
	for (int y = 0; y < sz; y++) {
		uint16_t bits = 0;
		for (int x = 0; x < sz; x++) {
			bits = (uint16_t)(((bits << 1) | (uint16_t)bit_get(mod, sz, x, y)) & 0x7FFu);
			if (x >= 10 && (bits == 0x5D0u || bits == 0x05Du)) score += 40;
		}
	}
	for (int x = 0; x < sz; x++) {
		uint16_t bits = 0;
		for (int y = 0; y < sz; y++) {
			bits = (uint16_t)(((bits << 1) | (uint16_t)bit_get(mod, sz, x, y)) & 0x7FFu);
			if (y >= 10 && (bits == 0x5D0u || bits == 0x05Du)) score += 40;
		}
	}
	// Rule 4: dark/light balance
	int dark = 0, total = sz * sz;
	for (int y = 0; y < sz; y++)
		for (int x = 0; x < sz; x++)
			dark += bit_get(mod, sz, x, y);
	int k = (dark * 20 - total * 10);
	if (k < 0) k = -k;
	score += (k / total) * 10;
	return score;
}

int qr_encode(qr_t *q, const uint8_t *data, int len)
{
	if (!q || !data || len <= 0 || len > QR_MAX_BYTES) {
		if (q) memset(q, 0, sizeof *q);
		return 0;
	}
	int v = 0;
	for (int i = 0; i < QR_MAX_VER; i++) {
		if (len <= VER[i].data_bytes - 2) { v = i + 1; break; }
	}
	if (!v) { memset(q, 0, sizeof *q); return 0; }

	const qr_ver_t *vp = &VER[v - 1];
	int sz = 17 + 4 * v;

	// Build data codewords: 4-bit mode (0100 = Byte), 8-bit length, payload, 4-bit terminator, pad bytes 0xEC/0x11
	uint8_t cw[136];
	memset(cw, 0, sizeof cw);
	int bitpos = 0;
	#define PUT_BITS(val, nbits) do { \
		for (int _b = (nbits) - 1; _b >= 0; _b--) { \
			if (((val) >> _b) & 1) cw[bitpos >> 3] |= (uint8_t)(1u << (7 - (bitpos & 7))); \
			bitpos++; \
		} \
	} while (0)
	PUT_BITS(0x4, 4);
	PUT_BITS(len, 8);
	for (int i = 0; i < len; i++) PUT_BITS(data[i], 8);
	int cap_bits = vp->data_bytes * 8;
	int term = cap_bits - bitpos;
	if (term > 4) term = 4;
	PUT_BITS(0, term);
	while (bitpos & 7) bitpos++;
	uint8_t pad = 0xEC;
	while (bitpos < cap_bits) {
		cw[bitpos >> 3] = pad;
		pad = (pad == 0xEC) ? 0x11 : 0xEC;
		bitpos += 8;
	}
	#undef PUT_BITS

	// Reed-Solomon EC & interleaving (V1-V5: 1 block; V6: 2 blocks of 68 data + 18 EC)
	uint8_t final_cw[172];	// max V6 = 136 + 36 = 172 bytes
	int nblk = vp->nblk;
	int dblen = vp->data_bytes / nblk;
	int eclen = vp->ec_per_blk;
	uint8_t ec_blk[2][26];
	for (int b = 0; b < nblk; b++)
		rs_encode(cw + b * dblen, dblen, ec_blk[b], eclen);
	int fpos = 0;
	for (int i = 0; i < dblen; i++)
		for (int b = 0; b < nblk; b++)
			final_cw[fpos++] = cw[b * dblen + i];
	for (int i = 0; i < eclen; i++)
		for (int b = 0; b < nblk; b++)
			final_cw[fpos++] = ec_blk[b][i];

	// Base matrix with function patterns
	uint8_t base[sizeof q->mod], func[sizeof q->mod];
	memset(base, 0, sizeof base);
	memset(func, 0, sizeof func);

	draw_finder(base, func, sz, 3, 3);
	draw_finder(base, func, sz, sz - 4, 3);
	draw_finder(base, func, sz, 3, sz - 4);
	if (vp->align) draw_align(base, func, sz, vp->align, vp->align);
	// Timing patterns
	for (int i = 8; i < sz - 8; i++) {
		bit_set(func, sz, i, 6, 1); bit_set(base, sz, i, 6, !(i & 1));
		bit_set(func, sz, 6, i, 1); bit_set(base, sz, 6, i, !(i & 1));
	}
	// Reserve format info & dark module
	write_format(base, func, sz, 0);

	// Place data bits in zigzag columns
	int bidx = 0, total_bits = fpos * 8, up = 1;
	for (int x = sz - 1; x >= 1; x -= 2) {
		if (x == 6) x = 5;
		for (int step = 0; step < sz; step++) {
			int y = up ? (sz - 1 - step) : step;
			for (int dx = 0; dx < 2; dx++) {
				int cx = x - dx;
				if (bit_get(func, sz, cx, y)) continue;
				int bit = 0;
				if (bidx < total_bits) {
					bit = (final_cw[bidx >> 3] >> (7 - (bidx & 7))) & 1;
					bidx++;
				}
				bit_set(base, sz, cx, y, bit);
			}
		}
		up = !up;
	}

	// Evaluate all 8 masks and keep the lowest-penalty one
	int best_m = 0, best_score = 0x7FFFFFFF;
	uint8_t cand[sizeof q->mod];
	for (int m = 0; m < 8; m++) {
		memcpy(cand, base, sizeof cand);
		for (int y = 0; y < sz; y++) {
			for (int x = 0; x < sz; x++) {
				if (!bit_get(func, sz, x, y) && mask_bit(m, x, y))
					bit_set(cand, sz, x, y, !bit_get(cand, sz, x, y));
			}
		}
		write_format(cand, func, sz, m);
		int sc = penalty_score(cand, sz);
		if (sc < best_score) {
			best_score = sc;
			best_m = m;
			memcpy(q->mod, cand, sizeof q->mod);
		}
	}
	q->ver = (uint8_t)v;
	q->size = (uint8_t)sz;
	q->mask = (uint8_t)best_m;
	return v;
}

int qr_encode_str(qr_t *q, const char *s)
{
	if (!s) return 0;
	return qr_encode(q, (const uint8_t *)s, (int)strlen(s));
}
