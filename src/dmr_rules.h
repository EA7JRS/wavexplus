// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+ DM-32: two rules of the DMR standard (ETSI TS 102 361-2) kept apart from the radio so a PC test reads
// them (tests/dmr_rules_test.c):
//  - the transmit time-out (6.1, annex A): 0 (none) to 180 s for a Tier II radio. Settings > TX limit goes to 5 min,
//    which stays for FM and the other modes; on a DMR channel it is 180 s at most
//  - "feature not supported" (5.1.2, mandatory): a CSBK of the standard feature set (FID 0) sent to this radio's own
//    ID with an opcode it has no answer for is answered with NACK_Rsp (7.1.2.4), reason 0x21. Never to a group, to an
//    answer (another radio's acknowledgement or NACK), to what a base station or a trunked system sends, or to the
//    preambles before data
#pragma once
#include <stdint.h>
#define DMR_TOT_MAX_S 180u
static inline uint32_t dmr_tot_limit(uint32_t set_s) { return set_s > DMR_TOT_MAX_S ? DMR_TOT_MAX_S : set_s; }

// d: the 10 octets of a received CSBK (CRC taken off). handled: the radio already answers or uses this opcode.
// 1: out is the NACK_Rsp to send (to the asker, from us)
static inline int dmr_fns_nack(const volatile uint8_t *d, uint32_t my_id, int handled, uint8_t out[10])
{
	int op = d[0] & 0x3F;
	uint32_t to = (uint32_t)d[4] << 16 | (uint32_t)d[5] << 8 | d[6], from = (uint32_t)d[7] << 16 | (uint32_t)d[8] << 8 | d[9];
	if (handled || !my_id || d[1] != 0 || to != my_id) return 0;	// ours to answer, no ID, another feature set, not to us
	if (!from || from == my_id || from >= 0xFFFCE0u) return 0;	// nobody to answer: no source, our own, a gateway or an all-call ID
	if (op == 0x05 || (op >= 0x19 && op <= 0x23) || op == 0x26 || op >= 0x28) return 0;	// answers and acknowledgements;
	out[0] = 0x80 | 0x26;						// Tier III (trunking) and base station opcodes; the preamble (0x3D)
	out[1] = 0;
	out[2] = (uint8_t)(0x80 | 0x40 | op);				// additional information valid, from a radio, the service asked
	out[3] = 0x21;							// "MS does not support this service or feature"
	out[4] = (uint8_t)(my_id >> 16); out[5] = (uint8_t)(my_id >> 8); out[6] = (uint8_t)my_id;	// additional information: the source
	out[7] = d[7]; out[8] = d[8]; out[9] = d[9];			// target: who asked
	return 1;
}
