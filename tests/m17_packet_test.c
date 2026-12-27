// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// M17 packet mode: build an SMS packet, split it into packet frames, encode each (m17_frame_packet), turn the symbols
// into +-3/+-1 levels, decode (m17_decode_packet), reassemble by the EOF/number metadata, check the M17 CRC and read
// the text back. Symbol-level round trip (no audio, no fsk4): it exercises the convolution, the P3 puncture, the
// Viterbi, the interleaver, the randomizer and the CRC. A second run flips a few type-4 symbols to show the FEC corrects.
#include <stdio.h>
#include <string.h>
#include "../src/m17.h"

static int fails;
#define CHECK(c, m) do { if (!(c)) { printf("FAIL %s\n", m); fails++; } else printf("ok   %s\n", m); } while (0)
// stubs for m17.c's live path (not exercised here)
int voice_room(void) { return 1; }
void voice_out(const short *p) { (void)p; }
unsigned int board_ticks(void) { return 0; }

// one M17 symbol (dibit 0..3) -> its +-3/+-1 level
static signed char lvl(unsigned d) { return d == 1 ? 3 : d == 0 ? 1 : d == 2 ? -1 : -3; }

// assemble a packet from frames: EOF=0 frames carry 25 bytes, the EOF frame carries 'fn' bytes
static int reassemble(const unsigned char frames[][25], const int *eofs, const int *fns, int nframes, unsigned char *out)
{
	int n = 0;
	for (int f = 0; f < nframes; f++) {
		int take = eofs[f] ? fns[f] : 25;
		for (int i = 0; i < take && i < 25; i++) out[n++] = frames[f][i];
		if (eofs[f]) break;
	}
	return n;
}

int main(void)
{
	// the SMS packet: protocol byte 0x05 (SMS), the text, a NUL, then the 2-byte M17 CRC (MSB first)
	const char *msg = "CQ CQ de EA7JRS - M17 packet SMS test 123";
	unsigned char pkt[600]; int plen = 0;
	pkt[plen++] = 0x05;
	for (const char *p = msg; *p; p++) pkt[plen++] = (unsigned char)*p;
	pkt[plen++] = 0x00;
	unsigned short crc = m17_crc(pkt, plen);
	int content = plen;
	pkt[plen++] = (unsigned char)(crc >> 8);
	pkt[plen++] = (unsigned char)crc;
	printf("packet: %d bytes (%d content + 2 CRC), %d frames\n", plen, content, (plen + 24) / 25);

	for (int run = 0; run < 2; run++) {
		int nframes = (plen + 24) / 25;
		static unsigned char rxf[32][25]; int reofs[32], rfns[32];
		unsigned seed = 12345u;
		for (int f = 0; f < nframes; f++) {
			unsigned char frame[25]; memset(frame, 0, 25);
			int off = f * 25, left = plen - off, take = left > 25 ? 25 : left;
			memcpy(frame, pkt + off, take);
			int eof = (off + 25 >= plen), fn = eof ? take : f;	// last frame: byte count; else frame number
			unsigned char sym[192];
			m17_frame_packet(sym, frame, eof, fn);
			signed char pld[184];
			for (int k = 0; k < 184; k++) pld[k] = lvl(sym[8 + k]);
			if (run == 1) for (int k = 0; k < 6; k++) { seed = seed * 1103515245u + 12345u; int i = (int)(seed >> 9) % 184; pld[i] = (signed char)-pld[i]; }	// flip 6 symbols
			int reof = 0, rfn = 0;
			m17_decode_packet(pld, rxf[f], &reof, &rfn);
			reofs[f] = reof; rfns[f] = rfn;
		}
		unsigned char asm_[700]; int alen = reassemble(rxf, reofs, rfns, nframes, asm_);
		int ok_len = alen == plen;
		unsigned short rcrc = (unsigned short)(asm_[alen - 2] << 8 | asm_[alen - 1]);
		int crc_ok = alen >= 3 && m17_crc(asm_, alen - 2) == rcrc;
		char text[600]; int tn = 0;
		if (crc_ok && asm_[0] == 0x05) for (int i = 1; i < alen - 2 && asm_[i]; i++) text[tn++] = (char)asm_[i];
		text[tn] = 0;
		char m[200];
		snprintf(m, sizeof m, "%s: %d frames, reassembled %d/%d bytes, CRC %s, SMS \"%s\"",
			run ? "6 symbols flipped per frame" : "clean", nframes, alen, plen, crc_ok ? "ok" : "BAD", text);
		CHECK(ok_len && crc_ok && !strcmp(text, msg), m);
	}
	printf(fails ? "%d FAILED\n" : "all passed\n", fails);
	return fails;
}
