// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// M17 packet mode over the air, on the PC: a preamble, the LSF (packet type, 55F7) and the packet frames (75FF) are
// RRC-shaped, FM-sampled at 8 kHz and fed to the receiver (fsk4 + m17.c). fsk4 must hunt the packet sync (sync_b), the
// LSF must be read by pre() for the callsign, and the SMS must arrive in the inbox with its CRC good. Both polarities.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/m17.h"
#include "../src/inbox.h"

int voice_room(void) { return 1; }
void voice_out(const short *p) { (void)p; }
static unsigned tk; unsigned board_ticks(void) { return tk; }
extern uint32_t m17_pkts;

static char rx_text[128]; static char rx_from[16]; static int rx_n;
void inbox_add(int type, const char *from, const char *text)	// strong: overrides m17.c's weak stub
{
	if (type == IN_M17) { strncpy(rx_text, text, sizeof rx_text - 1); strncpy(rx_from, from, sizeof rx_from - 1); rx_n++; }
}

static double lvl(unsigned d) { return d == 1 ? 3 : d == 0 ? 1 : d == 2 ? -1 : -3; }
static int fails;
#define CHECK(c, m) do { if (!(c)) { printf("FAIL %s\n", m); fails++; } else printf("ok   %s\n", m); } while (0)

int main(void)
{
	const char *msg = "DE EA7JRS: M17 packet over the air";
	for (int run = 0; run < 2; run++) {
		int inv = run & 1;
		m17_start(); m17_pkts = 0; rx_n = 0; rx_text[0] = 0; rx_from[0] = 0; tk += 840000u * 100;

		// build the packet: 0x05 (SMS) + text + NUL + 2-byte M17 CRC
		unsigned char pkt[400]; int plen = 0;
		pkt[plen++] = 0x05;
		for (const char *p = msg; *p; p++) pkt[plen++] = (unsigned char)*p;
		pkt[plen++] = 0x00;
		unsigned short crc = m17_crc(pkt, plen);
		pkt[plen++] = (unsigned char)(crc >> 8); pkt[plen++] = (unsigned char)crc;

		// the LSF, packet type (TYPE = 0, no encryption), CRC re-set
		unsigned char lsf[30];
		m17_lsf(lsf, "EA7JRS", "@ALL", 0);
		lsf[12] = 0x00; lsf[13] = 0x00;
		unsigned short lc = m17_crc(lsf, 28); lsf[28] = (unsigned char)(lc >> 8); lsf[29] = (unsigned char)lc;

		// symbols: preamble (192), the LSF frame (192), then the packet frames (192 each)
		static unsigned char sym[40000]; int ns = 0;
		for (int i = 0; i < 192; i++) sym[ns++] = (i & 1) ? 3 : 1;	// +3 -3 ... preamble
		{ unsigned char fsym[192]; m17_frame_lsf(fsym, lsf); for (int i = 0; i < 192; i++) sym[ns++] = fsym[i]; }
		int nframes = (plen + 24) / 25;
		for (int f = 0; f < nframes; f++) {
			unsigned char fr[25]; memset(fr, 0, 25);
			int off = f * 25, left = plen - off, take = left > 25 ? 25 : left;
			memcpy(fr, pkt + off, take);
			int eof = (off + 25 >= plen), fn = eof ? take : f;
			unsigned char fsym[192]; m17_frame_packet(fsym, fr, eof, fn);
			for (int i = 0; i < 192; i++) sym[ns++] = fsym[i];
		}
		for (int i = 0; i < 400; i++) sym[ns++] = (unsigned char)(((1103515245u * (unsigned)(ns + i) + 12345u) >> 16) & 3);	// the carrier drops: a tail of noise so fsk4 slices the last frame

		// RRC (0.5) shaping to 8 kHz, as m17_loop does, with a little noise; then feed the receiver
		static short au[80000]; int na = (int)((double)ns * 8000 / 4800); unsigned rnd = 1 + run;
		for (int nn = 0; nn < na; nn++) {
			double t = nn * 4800.0 / 8000, acc = 0; int k0 = (int)t;
			for (int k = k0 - 6; k <= k0 + 6; k++) {
				if (k < 0 || k >= ns) continue;
				double x = t - k, a = 0.5, h;
				if (fabs(x) < 1e-6) h = 1 - a + 4 * a / M_PI;
				else if (fabs(fabs(x) - 0.5) < 1e-6) h = a / sqrt(2) * ((1 + 2 / M_PI) * sin(M_PI / 2) + (1 - 2 / M_PI) * cos(M_PI / 2));
				else h = (sin(M_PI * x * (1 - a)) + 4 * a * x * cos(M_PI * x * (1 + a))) / (M_PI * x * (1 - 16 * a * a * x * x));
				acc += lvl(sym[k]) * h;
			}
			if (inv) acc = -acc;
			rnd = rnd * 1103515245u + 12345u;
			au[nn] = (short)(acc * 1800 + ((int)(rnd >> 16) % 400) - 200);
		}
		for (int nn = 0; nn < na; nn += 80) { m17_samples(au + nn, na - nn < 80 ? na - nn : 80); tk += 840000; m17_poll(); }

		char m[200];
		snprintf(m, sizeof m, "%s: packets %u, inbox %d, from \"%s\", SMS \"%s\"", inv ? "inverted" : "normal", m17_pkts, rx_n, rx_from, rx_text);
		CHECK(m17_pkts >= 1 && rx_n >= 1 && !strcmp(rx_text, msg) && !strcmp(rx_from, "EA7JRS"), m);
	}
	printf(fails ? "%d FAILED\n" : "all passed\n", fails);
	return fails;
}
