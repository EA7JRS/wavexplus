// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+ DM-32: src/dmr_rules.h on the PC: the DMR transmit time-out and the "feature not supported" answer
// (ETSI TS 102 361-2, 6.1 and 5.1.2 / 7.1.2.4).
#include <stdio.h>
#include <string.h>
#include "dmr_rules.h"
static int n, bad;
static void chk(int ok, const char *what) { n++; if (!ok) { bad++; printf("FAIL %s\n", what); } }
static void csbk(uint8_t *d, int op, int fid, uint32_t to, uint32_t from)
{
	memset(d, 0, 10); d[0] = (uint8_t)(0x80 | op); d[1] = (uint8_t)fid;
	d[4] = (uint8_t)(to >> 16); d[5] = (uint8_t)(to >> 8); d[6] = (uint8_t)to; d[7] = (uint8_t)(from >> 16); d[8] = (uint8_t)(from >> 8); d[9] = (uint8_t)from;
}
int main(void)
{
	const uint32_t me = 2147001, him = 2143002;
	uint8_t d[10], o[10];
	// the time-out: Off stays off, up to 3 min as set, 5 min is 3 on a DMR channel
	chk(dmr_tot_limit(0) == 0, "tot off"); chk(dmr_tot_limit(30) == 30, "tot 30"); chk(dmr_tot_limit(180) == 180, "tot 180"); chk(dmr_tot_limit(300) == 180, "tot 300");
	// an opcode the radio has nothing for, to us: NACK_Rsp, octet by octet (table 7.6)
	csbk(d, 0x07, 0, me, him); memset(o, 0xEE, 10);
	chk(dmr_fns_nack(d, me, 0, o) == 1, "nack sent");
	chk(o[0] == 0xA6 && o[1] == 0, "LB + CSBKO 100110, FID 0");
	chk(o[2] == (0x80 | 0x40 | 0x07), "AIV, MS sourced, the service asked");
	chk(o[3] == 0x21, "reason: not supported");
	chk(((uint32_t)o[4] << 16 | o[5] << 8 | o[6]) == me, "additional information: our ID");
	chk(((uint32_t)o[7] << 16 | o[8] << 8 | o[9]) == him, "target: who asked");
	// and when it must keep quiet
	memset(o, 0xEE, 10);
	csbk(d, 0x04, 0, me, him); chk(!dmr_fns_nack(d, me, 1, o), "handled (private call request)");
	csbk(d, 0x07, 0, me + 1, him); chk(!dmr_fns_nack(d, me, 0, o), "to another radio");
	csbk(d, 0x07, 0, 9, him); chk(!dmr_fns_nack(d, me, 0, o), "to a talk group number");
	csbk(d, 0x07, 0x10, me, him); chk(!dmr_fns_nack(d, me, 0, o), "a maker's feature set");
	csbk(d, 0x07, 0, me, him); chk(!dmr_fns_nack(d, 0, 0, o), "no ID of our own");
	csbk(d, 0x07, 0, me, 0); chk(!dmr_fns_nack(d, me, 0, o), "no source");
	csbk(d, 0x07, 0, me, me); chk(!dmr_fns_nack(d, me, 0, o), "our own");
	csbk(d, 0x07, 0, me, 0xFFFFFF); chk(!dmr_fns_nack(d, me, 0, o), "from an all-call ID");
	static const uint8_t quiet[] = { 0x05, 0x19, 0x1C, 0x1F, 0x20, 0x21, 0x23, 0x26, 0x28, 0x30, 0x38, 0x3D, 0x3F };
	for (unsigned i = 0; i < sizeof quiet; i++) { csbk(d, quiet[i], 0, me, him); chk(!dmr_fns_nack(d, me, 0, o), "an answer, a base station or a trunking opcode"); }
	int untouched = 1; for (int i = 0; i < 10; i++) if (o[i] != 0xEE) untouched = 0;
	chk(untouched, "nothing written when nothing is sent");
	static const uint8_t loud[] = { 0x00, 0x01, 0x18, 0x24, 0x25, 0x27 };
	for (unsigned i = 0; i < sizeof loud; i++) { csbk(d, loud[i], 0, me, him); chk(dmr_fns_nack(d, me, 0, o) && (o[2] & 0x3F) == loud[i], "answered, with its opcode"); }
	printf("dmr_rules: %d checks, %d failed\n", n, bad);
	return bad != 0;
}
