// SPDX-License-Identifier: GPL-3.0-or-later
// Modifications Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: hosting the AMBE+2 codec (see codec.h). The slot, written by the installer:
//   +0x00 "WXCODEC1", then u32: code length, table length, run address, table RAM address, number of relocations,
//   eight relocation offsets (into the code), and the entry offsets: decode, encode, decoder init, decoder set,
//   encoder init, encoder set, FEC init; then the build tag (16 chars). The code follows at +0x80, the tables after it.
// The code runs only at its own address or moved by a constant with its three self-referencing words patched, and its
// tables at their modem RAM address (the Baofeng build's own layout).
// EA7JRS (phase 4 of the flash and RAM study): the code is all relative to itself but for those three words, and of
// them only one is on a path WAVE-X+ calls (a function's address, kept in the state and called through it). It never
// writes to itself. So a slot whose words are already those of its own flash address (the run address in the header
// is SLOT + 0x80: the installer writes it so now) can run where it lies, and the 81.5 KB RAM window is not needed.
// For now both are kept: the RAM copy runs the voice as before, and Radio check > OK measures the two (codec_measure)
// and can put the voice on the flash copy until the radio is switched off.
#include "codec.h"
#include "mini.h"
#include "board.h"

#define SLOT		0x030E8000u
#define WINDOW		0x00043A00u
#define WINDOW_END	0x00058000u

typedef struct {
	char magic[8];
	uint32_t code_len, table_len, run_addr, table_ram, nreloc, reloc[8];
	uint32_t e_decode, e_encode, e_dinit, e_dset, e_einit, e_eset, e_fec;
	char tag[16];
} slot_t;

typedef int (*decode_t)(int16_t *out, int n, int16_t *bits, int r3, int flags, int half, void *d);
typedef int (*encode_t)(int16_t *bits, int r1, const int16_t *in, int n, int flags, int half, int s8, void *e);
typedef void (*init2_t)(void *s, int a);
typedef void (*init3_t)(void *s, int a, int b);

static const slot_t *slot = (const slot_t *)SLOT;
static uint8_t state[0x1C00] __attribute__((aligned(8)));	// the decoder's or the encoder's state (voice is simplex)
static int16_t bitbuf[72] __attribute__((aligned(4)));
static int16_t pcmbuf[CODEC_FRAME] __attribute__((aligned(4)));
static int ready, half_built;	// 1 decoder, 2 encoder
static const char *status = "not loaded";

static uint32_t base = WINDOW;	// EA7JRS: where the code that runs is: the RAM window, or the slot itself
static void *at(uint32_t off) { return (void *)(base + off); }
static int16_t *h16(int off) { return (int16_t *)(state + off); }

static void dec_start(void)
{
	memset(state, 0, sizeof state);
	*h16(0x1152) = 0; *h16(0x116A) = 128; *h16(0x116C) = -20;
	((init2_t)at(slot->e_dinit))(state, 1);
	((init2_t)at(slot->e_fec))(state + 0xFD0, 1);
	((decode_t)at(slot->e_decode))(h16(0x12AE), 80, h16(0x1354), 0, 8, 0, state);
	((init3_t)at(slot->e_dset))(state, *h16(0x116A), *h16(0x116C));
	half_built = 1;
}
static void enc_start(void)
{
	static const int16_t p[][2] = { {0x172C,0x1840},{0x173A,0x2000},{0x173C,128},{0x173E,-20},{0x1740,-22},{0x1742,20},
		{0x1744,-10},{0x1746,-40},{0x1748,0x4000},{0x174A,3276},{0x174C,3276},{0x174E,1310},{0x1750,10},{0x1752,20} };
	memset(state, 0, sizeof state);
	for (unsigned i = 0; i < sizeof p / sizeof p[0]; i++) *h16(p[i][0]) = p[i][1];
	((init3_t)at(slot->e_einit))(state, 1, 1);
	((init2_t)at(slot->e_fec))(state + 0x16E0, 1);
	((init3_t)at(slot->e_eset))(state, *h16(0x173C), *h16(0x173E));
	half_built = 2;
}

// EA7JRS: the AMBE state lent while M17 plays (Codec 2's frame synthesis, c2/codec2_hifi_3200_dec.c): its big arrays
// took more stack than the radio has. Only one digital mode receives at a time; the next AMBE frame starts its decoder
// or encoder afresh, as it does after the other one has had the state
void *c2_scratch(unsigned bytes) { (void)bytes; half_built = 0; return state; }
void codec_decode(const uint8_t bits[49], int16_t pcm[CODEC_FRAME])
{
	if (!ready) { memset(pcm, 0, CODEC_FRAME * 2); return; }
	if (half_built != 1) dec_start();
	for (int i = 0; i < 49; i++) bitbuf[i] = bits[i] & 1;
	decode_t dec = (decode_t)at(slot->e_decode);
	for (int h = 0; h < 2; h++) dec(&pcmbuf[h * 80], 80, bitbuf, *h16(0x1166), 0, h, state);
	memcpy(pcm, pcmbuf, sizeof pcmbuf);
}

void codec_encode(const int16_t pcm[CODEC_FRAME], uint8_t bits[49])
{
	if (!ready) { memset(bits, 0, 49); return; }
	if (half_built != 2) enc_start();
	memcpy(pcmbuf, pcm, sizeof pcmbuf);
	encode_t enc = (encode_t)at(slot->e_encode);
	for (int h = 0; h < 2; h++) enc(bitbuf, *h16(0x1736), &pcmbuf[h * 80], 80, 0x1840, h, *h16(0x173A), state);
	for (int i = 0; i < 49; i++) bits[i] = (uint8_t)(bitbuf[i] & 1);
}

int codec_start(void)
{
	ready = 0;
	if (memcmp(slot->magic, "WXCODEC1", 8)) { status = "not installed: reinstall with your Baofeng file"; return 0; }
	if (slot->code_len > WINDOW_END - WINDOW || slot->table_len > 0x4000 || slot->nreloc > 8 ||
	    slot->table_ram < 0x18000800u || slot->table_ram + slot->table_len > 0x18004000u) { status = "codec slot damaged"; return 0; }
	const uint8_t *code = (const uint8_t *)SLOT + 0x80;
	memcpy((void *)WINDOW, code, slot->code_len);
	uint32_t delta = WINDOW - slot->run_addr;
	for (uint32_t i = 0; i < slot->nreloc; i++) {
		uint32_t o = slot->reloc[i];
		if (o + 4 > slot->code_len || (o & 3)) { status = "codec slot damaged"; return 0; }
		*(volatile uint32_t *)(WINDOW + o) += delta;
	}
	uint32_t *w = (uint32_t *)WINDOW;
	if (w[0] != 0x152514D8u || w[1] != 0x74C776CDu) { status = "codec signature wrong"; return 0; }
	memcpy((void *)slot->table_ram, code + slot->code_len, slot->table_len);
	__asm__ volatile("sync" ::: "memory");
	ready = 1;
	status = "installed (OK here runs a test)";	// first run: Tools > Radio check > OK, or the first digital call
	return 1;
}

int codec_selftest(void)	// one decode and one encode; returns 1 when both came back
{
	if (!ready) return 0;
	static uint8_t bits[49];
	static int16_t pcm[CODEC_FRAME];
	memset(bits, 0, sizeof bits);
	codec_decode(bits, pcm);
	for (int i = 0; i < CODEC_FRAME; i++) pcm[i] = (int16_t)((i & 16) ? 4000 : -4000);	// a 250 Hz square
	codec_encode(pcm, bits);
	int ones = 0;
	for (int i = 0; i < 49; i++) ones += bits[i];
	status = ones ? "ready, self-test passed" : "ran, but encoded nothing";
	return ones != 0;
}

int codec_ready(void) { return ready; }

// EA7JRS: ---- the codec run where it lies in the flash: can it, is it the same, how long does it take ----
#define INPLACE (SLOT + 0x80)
int codec_inplace(void) { return ready && slot->run_addr == INPLACE; }
int codec_on_flash(void) { return base == INPLACE; }
void codec_use_flash(int on)	// the copy that runs the voice (the state holds an address of the code: started afresh)
{
	base = on && codec_inplace() ? INPLACE : WINDOW; half_built = 0;
}
static uint32_t fnv(uint32_t h, const void *d, int n) { const uint8_t *b = d; while (n--) { h ^= *b++; h *= 16777619u; } return h; }
#define MEAS_FRAMES 8
static void measure_one(uint16_t us[4], uint32_t *sum)	// decode and encode, mean and worst frame in tenths of a ms
{
	static uint8_t bits[49]; static int16_t pcm[CODEC_FRAME];
	uint32_t h = 2166136261u, tot = 0, worst = 0;
	half_built = 0;
	for (int f = 0; f < MEAS_FRAMES; f++) {		// frames that differ: bits from a small generator
		uint32_t x = 0x9E3779B9u * (uint32_t)(f + 1);
		for (int i = 0; i < 49; i++) { x = x * 1664525u + 1013904223u; bits[i] = (uint8_t)(x >> 31); }
		if (!f) codec_decode(bits, pcm);		// (the first call also starts the decoder: not timed)
		uint32_t t0 = board_ticks(); codec_decode(bits, pcm); uint32_t t = board_ticks() - t0;
		tot += t; if (t > worst) worst = t;
		h = fnv(h, pcm, sizeof pcm);
	}
	us[0] = (uint16_t)(tot / MEAS_FRAMES / 8400); us[1] = (uint16_t)(worst / 8400);
	tot = 0; worst = 0;
	for (int f = 0; f < MEAS_FRAMES; f++) {		// a tone that moves, 300 Hz and up
		for (int i = 0; i < CODEC_FRAME; i++) pcm[i] = (int16_t)(((i * (3 + f)) & 63) < 32 ? 5000 : -5000);
		if (!f) codec_encode(pcm, bits);
		uint32_t t0 = board_ticks(); codec_encode(pcm, bits); uint32_t t = board_ticks() - t0;
		tot += t; if (t > worst) worst = t;
		h = fnv(h, bits, sizeof bits);
	}
	us[2] = (uint16_t)(tot / MEAS_FRAMES / 8400); us[3] = (uint16_t)(worst / 8400);
	*sum = h;
}
void codec_measure(codec_meas_t *m)
{
	memset(m, 0, sizeof *m);
	if (!ready) return;
	uint32_t was = base, hr = 0, hf = 0;
	const uint8_t *code = (const uint8_t *)SLOT + 0x80;
	base = WINDOW; measure_one(m->ram, &hr);
	m->inplace = (uint8_t)codec_inplace();
	if (m->inplace) { base = INPLACE; measure_one(m->flash, &hf); m->same = hr == hf; }
	base = was; half_built = 0;
	// after all that use: the RAM copy against the slot (its moved words apart), and the tables against theirs
	uint32_t delta = WINDOW - slot->run_addr, diff = 0;
	for (uint32_t o = 0; o < slot->code_len; o += 4) {
		uint32_t a, b; memcpy(&a, (const void *)(WINDOW + o), 4); memcpy(&b, code + o, 4);
		for (uint32_t i = 0; i < slot->nreloc; i++) if (slot->reloc[i] == o) b += delta;
		if (a != b) diff++;
	}
	m->code_diff = diff > 65535 ? 65535 : (uint16_t)diff;
	diff = 0;
	const uint8_t *tr = (const uint8_t *)slot->table_ram, *tf = code + slot->code_len;
	for (uint32_t o = 0; o < slot->table_len; o++) if (tr[o] != tf[o]) diff++;
	m->table_diff = diff > 65535 ? 65535 : (uint16_t)diff;
	m->done = 1;
}
const char *codec_status(void) { return status; }
