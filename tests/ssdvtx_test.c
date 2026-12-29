// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// SSDV transmit, the data layer: the on-air frame layout and reading the image from FLASH_SSDV. The frames this builds
// are byte-identical to what tests/ssdv_test.c puts through the FSK receiver (ssdvrx) and decodes, so the on-air format
// is already proven there; here we check the framing and the flash reads are exact.
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../src/ssdvtx.h"
#include "../src/flash.h"
#include "ssdv_vec.h"

static int fails, checks;
#define CHECK(c, m) do { checks++; if (!(c)) { printf("FAIL %s\n", m); fails++; } else printf("ok   %s\n", m); } while (0)

// a flash with VEC_PKTS good packets at FLASH_SSDV, the rest erased (0xFF)
int flash_read(uint32_t addr, void *buf, uint32_t len)
{
	if (addr < FLASH_SSDV || addr + len > FLASH_SSDV + 256u * SSDVTX_SLOTS) return 0;
	uint32_t off = addr - FLASH_SSDV; int slot = (int)(off / 256);
	if (off % 256 != 0 || len != 256) return 0;
	if (slot < VEC_PKTS) memcpy(buf, vec_pkts + 256 * slot, 256);
	else memset(buf, 0xFF, 256);
	return 1;
}

int main(void)
{
	uint8_t pkt[SSDV_PKT], frame[SSDVTX_FRAME];

	// the frame layout: 5x 0xAA, the 2D D4 sync, then the 255 bytes after the packet's 0x55
	memcpy(pkt, vec_pkts, 256);
	CHECK(ssdvtx_frame(pkt, frame) == SSDVTX_FRAME, "frame length is preamble + sync + 255");
	int pre_ok = 1; for (int i = 0; i < SSDVTX_PRE; i++) if (frame[i] != 0xAA) pre_ok = 0;
	CHECK(pre_ok, "the 0xAA preamble");
	CHECK(frame[SSDVTX_PRE] == 0x2D && frame[SSDVTX_PRE + 1] == 0xD4, "the 2D D4 sync word");
	CHECK(frame[SSDVTX_PRE + 2] == pkt[1] && !memcmp(frame + SSDVTX_PRE + 2, pkt + 1, 255), "the packet without its 0x55");
	CHECK(pkt[0] == 0x55, "the stored packet keeps its 0x55 (the receiver relies on it)");

	// reading the image from flash
	CHECK(ssdvtx_count() == VEC_PKTS, "every stored packet is counted");
	CHECK(ssdvtx_packet(0, pkt) == 1 && ssdvtx_packet(VEC_PKTS - 1, pkt) == 1, "the first and last packets read back good");
	CHECK(ssdvtx_packet(VEC_PKTS, pkt) == 0, "an empty slot is not a packet");
	CHECK(ssdvtx_packet(SSDVTX_SLOTS, pkt) == 0 && ssdvtx_packet(-1, pkt) == 0, "out-of-range slots are rejected");

	// a read packet matches the stored bytes and its frame is the on-air one
	CHECK(ssdvtx_packet(3, pkt) == 1, "packet 3 reads");
	uint8_t want[256]; memcpy(want, vec_pkts + 256 * 3, 256);
	CHECK(!memcmp(pkt, want, 256), "packet 3 is byte-for-byte the stored one");
	ssdvtx_frame(pkt, frame);
	CHECK(!memcmp(frame + SSDVTX_PRE + 2, want + 1, 255), "its on-air payload matches ssdv_test's air() format");

	printf("ssdvtx_test: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
