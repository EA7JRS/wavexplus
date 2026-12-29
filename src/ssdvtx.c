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
