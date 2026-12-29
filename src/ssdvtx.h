// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// SSDV transmit: build the on-air frames and send the image kept in flash (FLASH_SSDV) -- the last one received, or one
// loaded with the web installer. On the air exactly as the APRS LoRa+ tracker sends it (so the tracker and the Android
// app receive it): per packet, a 0xAA preamble, the sync word 2D D4, then the 255 bytes of the packet without its 0x55
// first byte, MSB first, NRZ; 4800 Bd GFSK, +/-1.2 kHz (D-STAR's physical layer). The modulator rides the HR_C7000's FSK
// PHY (ssdvtx.inc / c7000.c); this file is the data layer: which packets are in flash and how each frame is laid out.
#pragma once
#include <stdint.h>
#include "ssdv.h"

#define SSDVTX_PRE   5				// 0xAA preamble bytes before each packet
#define SSDVTX_FRAME (SSDVTX_PRE + 2 + 255)	// preamble + 2D D4 + the packet without its 0x55 (262 bytes)
#define SSDVTX_SLOTS 112			// FLASH_SSDV holds up to this many 256-byte packets (7 sectors)

// Build one packet's on-air frame into out (preamble, sync, the 255 bytes after the 0x55). Returns SSDVTX_FRAME.
int ssdvtx_frame(const uint8_t pkt[SSDV_PKT], uint8_t out[SSDVTX_FRAME]);
// Read and check packet number n from FLASH_SSDV. 1: a good packet is in pkt; 0: that slot is empty or corrupt.
int ssdvtx_packet(int n, uint8_t pkt[SSDV_PKT]);
// How many good packets are stored (0: no image to send). Counts valid slots, gaps included.
int ssdvtx_count(void);

// ---- the on-air bit source for the HR_C7000 FSK PHY (phy.c), same shape as dstartx_chunk ----
// Start sending the image in flash: load the first packet's frame. Call before phy_tx_begin with ssdvtx_chunk.
void ssdvtx_start(void);
// Fill one 144-symbol chunk (36 bytes, 4 two-bit symbols each). Each on-air bit -> a 2-level symbol the same way D-STAR
// maps it (bit 1 -> symbol 1, bit 0 -> symbol 3). Returns 1 a chunk, 2 the last one, 0 nothing to send. phy_source_t.
int ssdvtx_chunk(uint8_t out[36]);
