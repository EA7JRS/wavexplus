// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Decode a file of 256-byte SSDV packets with the firmware's own decoder (src/ssdv.c) and write the image as a PPM.
// Used to check that the installer's JPEG->SSDV encoder (tools/ssdv_enc.mjs) produces packets this radio decodes.
//   ssdv_dec_harness <packets.bin> <out.ppm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "ssdv.h"

static int W, H; static uint8_t *img;		// RGB888
static void px(int x, int y, int w, int h, const color_t *p)	// color_t is RGB565
{
	for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
		int X = x + i, Y = y + j; if (X >= W || Y >= H) continue;
		uint16_t c = p[j * w + i];
		uint8_t r = (uint8_t)(((c >> 11) & 31) * 255 / 31), g = (uint8_t)(((c >> 5) & 63) * 255 / 63), b = (uint8_t)((c & 31) * 255 / 31);
		uint8_t *o = img + 3 * (Y * W + X); o[0] = r; o[1] = g; o[2] = b;
	}
}

int main(int argc, char **argv)
{
	if (argc < 3) { fprintf(stderr, "usage: %s packets.bin out.ppm\n", argv[0]); return 2; }
	FILE *f = fopen(argv[1], "rb"); if (!f) { perror("open"); return 2; }
	uint8_t pkt[SSDV_PKT]; int npkt = 0, good = 0, drawn_total = 0;
	ssdv_info_t first; int have_first = 0;
	ssdv_dec_reset();
	// a first pass to learn the size (the header has it)
	while (fread(pkt, 1, SSDV_PKT, f) == SSDV_PKT) {
		npkt++;
		if (ssdv_check(pkt) < 0) continue;
		if (!have_first) { ssdv_header(pkt, &first); have_first = 1; }
	}
	if (!have_first) { fprintf(stderr, "no good packet in %d\n", npkt); return 1; }
	W = first.width; H = first.height; img = calloc((size_t)W * H * 3, 1);
	rewind(f);
	ssdv_dec_reset();
	while (fread(pkt, 1, SSDV_PKT, f) == SSDV_PKT) {
		if (ssdv_check(pkt) < 0) continue;
		good++;
		int dr = ssdv_dec_packet(pkt, px);
		if (dr > 0) drawn_total += dr;
	}
	fclose(f);
	FILE *o = fopen(argv[2], "wb"); if (!o) { perror("out"); return 2; }
	fprintf(o, "P6\n%d %d\n255\n", W, H); fwrite(img, 1, (size_t)W * H * 3, o); fclose(o);
	fprintf(stderr, "packets %d, good %d, MCUs drawn %d, %dx%d, done=%d\n", npkt, good, drawn_total, W, H, ssdv_dec_done());
	return 0;
}
