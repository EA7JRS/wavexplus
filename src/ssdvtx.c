// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// SSDV transmit, the data layer (see ssdvtx.h). The frames come out byte-identical to what the APRS LoRa+ tracker sends,
// so the ecosystem receives them with no change; the HR_C7000 FSK modulator that puts them on the air is in ssdvtx.inc.
#include "ssdvtx.h"
#include "flash.h"
#include <string.h>

int ssdvtx_frame(const uint8_t pkt[SSDV_PKT], uint8_t out[SSDVTX_FRAME])
{
	memset(out, 0xAA, SSDVTX_PRE);			// the preamble that gives the receiver its bit clock
	out[SSDVTX_PRE] = 0x2D; out[SSDVTX_PRE + 1] = 0xD4;	// the sync word
	memcpy(out + SSDVTX_PRE + 2, pkt + 1, 255);	// the packet without its 0x55 first byte (the receiver puts it back)
	return SSDVTX_FRAME;
}

int ssdvtx_packet(int n, uint8_t pkt[SSDV_PKT])
{
	if (n < 0 || n >= SSDVTX_SLOTS) return 0;
	if (!flash_read(FLASH_SSDV + 256u * (uint32_t)n, pkt, SSDV_PKT)) return 0;
	if (pkt[1] != 0x66 || ssdv_check(pkt) < 0) return 0;	// 0x66: a packet with Reed-Solomon; ssdv_check puts 0x55 back
	return 1;
}

int ssdvtx_count(void)
{
	uint8_t pkt[SSDV_PKT]; int n = 0;
	for (int k = 0; k < SSDVTX_SLOTS; k++) if (ssdvtx_packet(k, pkt)) n++;
	return n;
}

// ---- the on-air bit source (phy.c calls ssdvtx_chunk a 144-symbol chunk at a time) ----
// The frames stream straight out of flash: one packet's 262-byte frame at a time, its bits MSB first, then the next
// valid packet. Each packet carries its own 0xAA preamble and 2D D4 sync, so the receiver resyncs on every one and no
// gap between them is needed.
static int tx_slot, tx_fb, tx_bit, tx_live;
static uint8_t tx_frame[SSDVTX_FRAME];

static int tx_load_next(void)		// build the next valid packet's frame; 1 ready, 0 no more
{
	uint8_t pkt[SSDV_PKT];
	while (tx_slot < SSDVTX_SLOTS) {
		int s = tx_slot++;
		if (ssdvtx_packet(s, pkt)) { ssdvtx_frame(pkt, tx_frame); tx_fb = 0; tx_bit = 7; return 1; }
	}
	return 0;
}

void ssdvtx_start(void)
{
	tx_slot = 0;
	tx_live = tx_load_next();
}

static int tx_next_bit(void)		// the next on-air bit (MSB first), or -1 at the end
{
	if (!tx_live) return -1;
	int b = (tx_frame[tx_fb] >> tx_bit) & 1;
	if (tx_bit == 0) { tx_bit = 7; if (++tx_fb >= SSDVTX_FRAME) tx_live = tx_load_next(); }
	else tx_bit--;
	return b;
}

int ssdvtx_chunk(uint8_t out[36])
{
	if (!tx_live) return 0;
	int ended = 0;
	for (int i = 0; i < 36; i++) {
		uint8_t byte = 0;
		for (int j = 0; j < 4; j++) {
			int b = tx_next_bit(), sym;
			if (b < 0) { ended = 1; sym = (4 * i + j) & 1 ? 1 : 3; }	// the tail of the last chunk: a steady 1010 idle
			else sym = b ? 1 : 3;					// bit 1 -> symbol 1, bit 0 -> symbol 3 (as D-STAR)
			byte = (uint8_t)(byte << 2 | sym);
		}
		out[i] = byte;
	}
	return ended || !tx_live ? 2 : 1;
}
