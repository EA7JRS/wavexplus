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

	// the streaming bit source (ssdvtx_chunk): reconstruct the on-air bits and check they are the frames, back to back
	static uint8_t got[VEC_PKTS * SSDVTX_FRAME * 8 + 2000]; int ng = 0, ret, chunks = 0;
	ssdvtx_start();
	while ((ret = ssdvtx_chunk(frame /*reuse as out[36]*/)) != 0) {
		for (int i = 0; i < 36 && ng < (int)sizeof got; i++)
			for (int j = 0; j < 4; j++) {
				int sym = (frame[i] >> (6 - 2 * j)) & 3;
				got[ng++] = sym == 1 ? 1 : sym == 3 ? 0 : 0xFF;	// 1->bit1, 3->bit0, else padding
			}
		if (++chunks > 10000) break;
		if (ret == 2) break;
	}
	// the expected bits: every packet's frame, MSB first, concatenated
	int expect_bits = VEC_PKTS * SSDVTX_FRAME * 8, ok_bits = 1;
	CHECK(ng >= expect_bits, "the chunks produced at least the whole image");
	for (int p = 0; p < VEC_PKTS && ok_bits; p++) {
		uint8_t fr[SSDVTX_FRAME]; uint8_t pk[256]; memcpy(pk, vec_pkts + 256 * p, 256); ssdvtx_frame(pk, fr);
		for (int bytei = 0; bytei < SSDVTX_FRAME; bytei++)
			for (int bit = 7; bit >= 0; bit--) {
				int idx = (p * SSDVTX_FRAME + bytei) * 8 + (7 - bit);
				if (idx < ng && got[idx] != ((fr[bytei] >> bit) & 1)) { ok_bits = 0; break; }
			}
	}
	CHECK(ok_bits, "the streamed bits are the packet frames, back to back");
	CHECK(chunks == (expect_bits + 143) / 144, "one 144-symbol chunk per 30 ms slot, padded to the end");

	printf("ssdvtx_test: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
