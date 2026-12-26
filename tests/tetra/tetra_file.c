// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// TETRA receive on a recording: FM discriminator samples (signed 16-bit, 32 kHz, mono) into src/tetra's receiver,
// what it sees once a second. For recordings that can't be in the repository: build with make tetrafile, then
//   build/tetra_file rec.raw COUNTS_PER_KHZ [invert]
// (an MP3 or WAV: ffmpeg -i in.mp3 -f s16le -ac 1 -ar 32000 rec.raw). The scale matters: try 700 to 1300
#include <stdio.h>
#include <stdlib.h>
#include "tetra/tetra_rx.h"
static tetra_rx_t m; static tetra_view_t v;
static void tune(void *c, uint32_t hz) { (void)c; (void)hz; }
int main(int argc, char **argv)
{
	if (argc < 3) { puts("tetra_file rec.raw COUNTS_PER_KHZ [invert]"); return 2; }
	FILE *f = fopen(argv[1], "rb"); if (!f) { perror(argv[1]); return 2; }
	int inv = argc > 3;
	if (!tetra_rx_open(&m, 32000, (uint16_t)atoi(argv[2]), NULL, 0, tune, NULL)) { puts("open failed"); return 1; }
	tetra_rx_start(&m, 390000000, 0);
	int16_t b[640]; uint32_t now = 0; size_t n;
	while ((n = fread(b, 2, 640, f)) > 0) {
		if (inv) for (size_t i = 0; i < n; i++) b[i] = (int16_t)(b[i] == -32768 ? 32767 : -b[i]);
		tetra_rx_samples(&m, b, (uint16_t)n); now += 20; tetra_rx_tick(&m, now, -70);
		if (now % 1000) continue;
		tetra_rx_view(&m, &v);
		printf("%3us lock %d q %3u MCC %u MNC %u LA %u CC %u main %u.%04u air-enc %d call %u from %u crc %u/%u\n", now / 1000,
		       tetra_rx_locked(&m), v.quality, v.mcc, v.mnc, v.la, v.cc, v.main_hz / 1000000u, v.main_hz / 100u % 10000u, v.air_enc,
		       v.ssi, v.party, (unsigned)m.dl.crc_good, (unsigned)m.dl.crc_bad);
	}
	return 0;
}
