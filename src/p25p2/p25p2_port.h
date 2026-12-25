// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: what the P25 Phase 2 files taken from RadioFoundry / M17Forge (MIT: p25p2.h, p25p2_burst.c, p25p2_mac.c,
// p25p2_scramble.c, p25p2_rx.c, rs63.c, gf64.c, air_syms.h) expect of their own tree, given here by this firmware:
// their build switches, two P25 constants and the DMR vocoder frame's code words (src/ambe.c).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "../ambe.h"

#define CONFIG_P25_PHASE2 1
#define CONFIG_P25_AES    0		// no keys here: an encrypted call is shown, never played

#define P25_ALGID_CLEAR   0x80
#define P25_SVC_PROTECTED 0x40		// service options: the call is encrypted

// The half-rate vocoder frame as DMR carries it (72 bits on air, 49 voice bits): RadioFoundry's ambeFec.h names
#define AMBE_FRAME_BYTES 9
#define AMBE_PARAM_BITS  49
typedef struct { uint8_t c0_errors, c1_errors; bool c0_failed; uint8_t errors; } ambe_fec_result_t;
static inline int ambeFecDecode(const uint8_t frame[AMBE_FRAME_BYTES], uint8_t bits[AMBE_PARAM_BITS], ambe_fec_result_t *res)
{
	int e0 = 0, r = ambe_decode_e0(frame, bits, &e0);	// bit errors corrected, -1: C0 uncorrectable
	if (res) { res->c0_failed = r < 0; res->c0_errors = (uint8_t)(r < 0 ? 0 : e0); res->c1_errors = (uint8_t)(r < 0 ? 0 : r - e0); res->errors = (uint8_t)(r < 0 ? 7 : r); }
	return r < 0 ? 7 : r;
}
// Code words <-> air frame (the interleaving alone): c[0] = C0 (24 bits), c[1] = C1 (23, as sent), c[2] = C2 (11),
// c[3] = C3 (14). Written one after the other they are S0..S71; air bit 4k = S(k), 4k+1 = S(18+k), 4k+2 = S(36+k),
// 4k+3 = S(54+k), air bit 0 the most significant of byte 0
static inline uint8_t ambe_air_of_seq(unsigned n) { return (uint8_t)(4 * (n % 18) + n / 18); }
static inline void ambeInterleave(const uint32_t c[4], uint8_t frame[AMBE_FRAME_BYTES])
{
	static const uint8_t len[4] = { 24, 23, 11, 14 };
	unsigned n = 0;
	memset(frame, 0, AMBE_FRAME_BYTES);
	for (int w = 0; w < 4; w++)
		for (int b = len[w] - 1; b >= 0; b--, n++)
			if ((c[w] >> b) & 1u) { unsigned a = ambe_air_of_seq(n); frame[a >> 3] |= (uint8_t)(0x80u >> (a & 7)); }
}
static inline void ambeDeinterleave(const uint8_t frame[AMBE_FRAME_BYTES], uint32_t c[4])
{
	static const uint8_t len[4] = { 24, 23, 11, 14 };
	unsigned n = 0;
	for (int w = 0; w < 4; w++) {
		uint32_t v = 0;
		for (int b = 0; b < len[w]; b++, n++) { unsigned a = ambe_air_of_seq(n); v = v << 1 | ((frame[a >> 3] >> (7 - (a & 7))) & 1u); }
		c[w] = v;
	}
}
