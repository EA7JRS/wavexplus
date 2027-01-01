// Copyright (C) 2026 Manuel - EA7JRS. SPDX-License-Identifier: GPL-3.0-or-later
// The fork's own settings sector (src/xplus.c) on the PC, over a flash made here: read back, two sectors used in turn,
// the record from before (one sector, no count) taken over, and a power cut in the middle of a save (the sector erased,
// nothing written yet) leaving the last good copy.
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../src/xplus.h"
#include "../src/flash.h"

static uint8_t mem[2][4096];
static int cut;				// the next save: erase only (the power goes)
static int idx(uint32_t a) { return a == FLASH_XPLUS ? 0 : a == FLASH_XPLUS2 ? 1 : -1; }
int flash_read(uint32_t addr, void *buf, uint32_t len) { int i = idx(addr & ~0xFFFu); if (i < 0) return 0; memcpy(buf, mem[i] + (addr & 0xFFF), len); return 1; }
int flash_save(uint32_t addr, const void *buf, uint32_t len)
{
	int i = idx(addr); if (i < 0) return 0;
	memset(mem[i], 0xFF, 4096);
	if (cut) { cut = 0; return 0; }
	memcpy(mem[i], buf, len); return 1;
}
// a fresh start: the module reads the flash again (it keeps what it read until then)
#define RESTART() do { extern void xplus_test_reload(void); xplus_test_reload(); } while (0)

static int fails, n;
static void check(const char *what, int ok) { n++; if (ok) printf("ok   %s\n", what); else { printf("FAIL %s\n", what); fails++; } }

int main(void)
{
	memset(mem, 0xFF, sizeof mem);
	uint8_t z[XP_N] = { 0 };
	check("erased flash: all zero", !memcmp(xplus(), z, XP_N));
	xplus()[XP_APRSHZ] = 0x42; xplus_save();
	RESTART();
	check("saved, read back after a restart", xplus()[XP_APRSHZ] == 0x42);
	xplus()[XP_MMSI1] = 7; xplus_save();
	RESTART();
	check("the second save, in the other sector, read back", xplus()[XP_MMSI1] == 7 && xplus()[XP_APRSHZ] == 0x42);
	check("both sectors written in turn", mem[0][0] != 0xFF && mem[1][0] != 0xFF);
	xplus()[XP_MMSI1] = 9; cut = 1; xplus_save();	// the power goes in the middle of this save
	RESTART();
	check("a power cut while saving: the last good copy", xplus()[XP_MMSI1] == 7 && xplus()[XP_APRSHZ] == 0x42);
	xplus()[XP_MMSI1] = 11; xplus_save();
	RESTART();
	check("saving again after it", xplus()[XP_MMSI1] == 11);
	// the record from before: "PLUS", the bytes, its sum (FNV-1a), one sector
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic; uint8_t b[XP_N2]; uint32_t sum; } o = { 0x53554C50u, { 0 }, 0 };
	o.b[XP_APRSHZ] = 0x5A; uint32_t h = 2166136261u; for (int i = 0; i < XP_N2; i++) h = (h ^ o.b[i]) * 16777619u; o.sum = h;
	memcpy(mem[0], &o, sizeof o);
	RESTART();
	check("the record from before taken over", xplus()[XP_APRSHZ] == 0x5A);
	xplus()[XP_MMSI2] = 3; xplus_save();
	RESTART();
	check("  and saved on in the new way", xplus()[XP_APRSHZ] == 0x5A && xplus()[XP_MMSI2] == 3);
	mem[1][10] ^= 1;			// the newest copy damaged: the other one
	RESTART();
	check("a damaged newest copy: the one before", xplus()[XP_APRSHZ] == 0x5A && xplus()[XP_MMSI2] == 0);
	// EA7JRS: the 16-byte record with its count ("LPS2", 5.x) taken over into the 48 bytes
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_N2]; uint32_t sum; } o2 = { 0x3253504Cu, 5, { 0 }, 0 };
	o2.b[XP_MMSI1] = 0x33; o2.b[XP_APRSHZ] = 0x44; h = 2166136261u ^ 5; for (int i = 0; i < XP_N2; i++) h = (h ^ o2.b[i]) * 16777619u; o2.sum = h;
	memcpy(mem[1], &o2, sizeof o2);
	RESTART();
	check("the 16-byte record taken over, the new bytes zero", xplus()[XP_MMSI1] == 0x33 && xplus()[XP_APRSHZ] == 0x44 && xplus()[XP_SIDE] == 0 && xplus()[XP_N - 1] == 0);
	xplus()[XP_N - 1] = 0x77; xplus_save();
	RESTART();
	check("  and the new bytes saved and read back", xplus()[XP_N - 1] == 0x77 && xplus()[XP_MMSI1] == 0x33);
	// EA7JRS: the 48-byte record ("LPS3", the two sides) taken over into the 52 (the APRS FSK 4800 frequency)
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_N3]; uint32_t sum; } o3 = { 0x3353504Cu, 9, { 0 }, 0 };
	o3.b[XP_SIDE + 1] = 0x21; o3.b[XP_N3 - 1] = 0x22; h = 2166136261u ^ 9; for (int i = 0; i < XP_N3; i++) h = (h ^ o3.b[i]) * 16777619u; o3.sum = h;
	memcpy(mem[1], &o3, sizeof o3);
	RESTART();
	check("the 48-byte record taken over, the FSK frequency zero", xplus()[XP_SIDE + 1] == 0x21 && xplus()[XP_N3 - 1] == 0x22 && xplus()[XP_FSKHZ] == 0 && xplus()[XP_FSKHZ + 3] == 0);
	xplus()[XP_FSKHZ] = 0x5C; xplus_save();
	RESTART();
	check("  and the FSK frequency saved and read back", xplus()[XP_FSKHZ] == 0x5C && xplus()[XP_SIDE + 1] == 0x21);
	// EA7JRS: the 175-byte record ("LPSE", the FM preset names) taken over into the 191 (Lone Worker, tone burst, AMS, revert)
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_NE]; uint32_t sum; } oe = { 0x4553504Cu, 11, { 0 }, 0 };
	oe.b[XP_FMPN] = 0x41; oe.b[XP_NE - 1] = 0x5A; h = 2166136261u ^ 11; for (int i = 0; i < XP_NE; i++) h = (h ^ oe.b[i]) * 16777619u; oe.sum = h;
	memcpy(mem[1], &oe, sizeof oe);
	RESTART();
	check("the 175-byte record taken over: preset names kept, the new feature bytes zero", xplus()[XP_FMPN] == 0x41 && xplus()[XP_NE - 1] == 0x5A && xplus()[XP_LONEWORK] == 0 && xplus()[XP_N - 1] == 0);
	xplus()[XP_LONEWORK] = 0x03; xplus()[XP_TBURST] = 1; xplus_save();
	RESTART();
	check("  and the new feature bytes saved and read back", xplus()[XP_LONEWORK] == 0x03 && xplus()[XP_TBURST] == 1 && xplus()[XP_FMPN] == 0x41);
	// EA7JRS 2.1.7: the 191-byte record ("LPSF") taken over into the 319 (the CW keyer's 4 memories, empty to start)
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_NF]; uint32_t sum; } of = { 0x4653504Cu, 13, { 0 }, 0 };
	of.b[XP_CWWEIGHT] = 5; of.b[XP_LANG] = 2; h = 2166136261u ^ 13; for (int i = 0; i < XP_NF; i++) h = (h ^ of.b[i]) * 16777619u; of.sum = h;
	memcpy(mem[0], &of, sizeof of);
	RESTART();
	{ int z = 1; for (int i = XP_CWMEM; i < XP_N; i++) z &= xplus()[i] == 0;
	  check("the 191-byte record taken over: CW weight kept, the CW memories zero", xplus()[XP_CWWEIGHT] == 5 && xplus()[XP_LANG] == 2 && z); }
	xplus()[XP_CWMEM] = 'C'; xplus()[XP_CWMEM + 1] = 'Q'; xplus_save();
	RESTART();
	check("  and a CW memory saved and read back", xplus()[XP_CWMEM] == 'C' && xplus()[XP_CWMEM + 1] == 'Q' && xplus()[XP_CWWEIGHT] == 5);
	// EA7JRS 2.1.7: the 319-byte record ("LPSG") taken over into the 320 (the CW offset trim, 0 to start)
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_NG]; uint32_t sum; } og = { 0x4753504Cu, 15, { 0 }, 0 };
	og.b[XP_CWMEM] = 'C'; og.b[XP_CWACS] = 1; h = 2166136261u ^ 15; for (int i = 0; i < XP_NG; i++) h = (h ^ og.b[i]) * 16777619u; og.sum = h;
	memcpy(mem[1], &og, sizeof og);
	RESTART();
	check("the 319-byte record taken over: CW memory and ACS kept, the CW offset zero", xplus()[XP_CWMEM] == 'C' && xplus()[XP_CWACS] == 1 && xplus()[XP_CWOFFSET] == 0);
	xplus()[XP_CWOFFSET] = 4; xplus_save();
	RESTART();
	check("  and the CW offset saved and read back", xplus()[XP_CWOFFSET] == 4 && xplus()[XP_CWMEM] == 'C');
	// EA7JRS 2.1.7: the 320-byte record ("LPSH") taken over into the 321 (the SSB offset, 0 = 1500 Hz to start)
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_NH]; uint32_t sum; } oh = { 0x4853504Cu, 16, { 0 }, 0 };
	oh.b[XP_CWMEM] = 'C'; oh.b[XP_CWOFFSET] = 4; h = 2166136261u ^ 16; for (int i = 0; i < XP_NH; i++) h = (h ^ oh.b[i]) * 16777619u; oh.sum = h;
	memcpy(mem[1], &oh, sizeof oh);
	RESTART();
	check("the 320-byte record taken over: CW offset kept, the SSB offset zero", xplus()[XP_CWMEM] == 'C' && xplus()[XP_CWOFFSET] == 4 && xplus()[XP_SSBBFO] == 0);
	xplus()[XP_SSBBFO] = 5; xplus_save();
	RESTART();
	check("  and the SSB offset saved and read back", xplus()[XP_SSBBFO] == 5 && xplus()[XP_CWOFFSET] == 4);
	// EA7JRS 2.1.48: the 413-byte record ("LPSJ") taken over into the 448 (AllStarLink: no nodes, the standard digits)
	memset(mem, 0xFF, sizeof mem);
	{ struct { uint32_t magic, seq; uint8_t b[XP_NJ]; uint32_t sum; } oj = { 0x4A53504Cu, 17, { 0 }, 0 };
	  oj.b[XP_SSBBFO] = 5; oj.b[XP_NJ - 1] = 0x42; h = 2166136261u ^ 17; for (int i = 0; i < XP_NJ; i++) h = (h ^ oj.b[i]) * 16777619u; oj.sum = h;
	  memcpy(mem[1], &oj, sizeof oj); }
	RESTART();
	{ int z = 1; for (int i = XP_ASL; i < XP_N; i++) z &= xplus()[i] == 0;
	  check("the 413-byte record taken over: SSB offset and TETRA memories kept, AllStarLink empty", xplus()[XP_SSBBFO] == 5 && xplus()[XP_NJ - 1] == 0x42 && z); }
	xplus()[XP_ASL] = 0x92; xplus()[XP_N - 1] = 7; xplus_save();
	RESTART();
	check("  and a node and a digit saved and read back", xplus()[XP_ASL] == 0x92 && xplus()[XP_N - 1] == 7 && xplus()[XP_NJ - 1] == 0x42);
	// saved later: nothing written until 3 s after the last change, then once
	xplus()[XP_SIDE] = 1; xplus_later(); xplus_tick(2000);
	xplus()[XP_SIDE] = 2; xplus_later(); xplus_tick(2900);
	RESTART();
	check("later: not yet written within 3 s of the last change", xplus()[XP_SIDE] == 0);
	xplus()[XP_SIDE] = 2; xplus_later(); xplus_tick(3000);
	RESTART();
	check("later: written 3 s after", xplus()[XP_SIDE] == 2);
	xplus()[XP_SIDE] = 3; xplus_later(); xplus_flush();
	RESTART();
	check("flush: written at once (power off)", xplus()[XP_SIDE] == 3);
	printf(fails ? "xplus_test: %d of %d failed\n" : "xplus_test: all %d passed\n", fails ? fails : n, n);
	// EA7JRS: the 70-byte record ("LPSA", 2.0.4) taken over into the 82 (the FM radio presets, empty to start)
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_NA]; uint32_t sum; } oa = { 0x4153504Cu, 7, { 0 }, 0 };
	oa.b[XP_LANG] = 1; oa.b[XP_NB] = 1; h = 2166136261u ^ 7; for (int i = 0; i < XP_NA; i++) h = (h ^ oa.b[i]) * 16777619u; oa.sum = h;
	memcpy(mem[0], &oa, sizeof oa);
	RESTART();
	{ int z = 1; for (int i = XP_FMP; i < XP_N; i++) z &= xplus()[i] == 0;
	  check("the 70-byte record taken over, no FM presets", xplus()[XP_LANG] == 1 && xplus()[XP_NB] == 1 && z); }
	xplus()[XP_FMP] = 0x6A; xplus()[XP_N - 1] = 0x15; xplus_save();
	RESTART();
	check("  and the presets saved and read back", xplus()[XP_FMP] == 0x6A && xplus()[XP_N - 1] == 0x15 && xplus()[XP_NB] == 1);
	// EA7JRS: the 82-byte record ("LPSB", 2.0.5) taken over into the 93 (the marine favourites, none), and the 61-byte
	// one ("LPS7"), whose sum sits on a word after an odd count of bytes
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_NB_]; uint32_t sum; } ob = { 0x4253504Cu, 3, { 0 }, 0 };
	ob.b[XP_FMP] = 0x6A; ob.b[XP_NB_ - 1] = 0x15; h = 2166136261u ^ 3; for (int i = 0; i < XP_NB_; i++) h = (h ^ ob.b[i]) * 16777619u; ob.sum = h;
	memcpy(mem[1], &ob, sizeof ob);
	RESTART();
	check("the 82-byte record taken over, the FM presets kept, no marine favourites", xplus()[XP_FMP] == 0x6A && xplus()[XP_NB_ - 1] == 0x15 && xplus()[XP_MARFAV] == 0 && xplus()[XP_N - 1] == 0);
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_N7]; uint32_t sum; } o7 = { 0x3753504Cu, 2, { 0 }, 0 };
	o7.b[XP_LANG] = 2; o7.b[XP_N7 - 1] = 4; h = 2166136261u ^ 2; for (int i = 0; i < XP_N7; i++) h = (h ^ o7.b[i]) * 16777619u; o7.sum = h;
	memcpy(mem[0], &o7, sizeof o7);
	RESTART();
	check("the 61-byte record taken over", xplus()[XP_LANG] == 2 && xplus()[XP_N7 - 1] == 4 && xplus()[XP_N - 1] == 0);
	// EA7JRS 2.0.8: the 93-byte record ("LPSC", 2.0.5 to 2.0.7) taken over into the 95 (CW sidetone and practice, off)
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_NC]; uint32_t sum; } oc = { 0x4353504Cu, 4, { 0 }, 0 };
	oc.b[XP_FMP] = 0x6A; oc.b[XP_MARFAV + 2] = 0x01; oc.b[XP_NC - 1] = 0x80; h = 2166136261u ^ 4; for (int i = 0; i < XP_NC; i++) h = (h ^ oc.b[i]) * 16777619u; oc.sum = h;
	memcpy(mem[0], &oc, sizeof oc);
	RESTART();
	check("the 93-byte record taken over: presets and marine favourites kept, CW sidetone and practice off", xplus()[XP_FMP] == 0x6A && xplus()[XP_MARFAV + 2] == 0x01 && xplus()[XP_NC - 1] == 0x80 && xplus()[XP_CWSIDE] == 0 && xplus()[XP_CWPRAC] == 0);
	xplus()[XP_CWSIDE] = 2; xplus()[XP_CWPRAC] = 1; xplus_save();
	RESTART();
	check("  and the two saved and read back", xplus()[XP_CWSIDE] == 2 && xplus()[XP_CWPRAC] == 1 && xplus()[XP_FMP] == 0x6A);
	// EA7JRS 2.0.11: the 95-byte record ("LPSD", 2.0.8 to 2.0.10) taken over into the 175 (the FM presets' names, empty)
	memset(mem, 0xFF, sizeof mem);
	{ struct { uint32_t magic, seq; uint8_t b[XP_ND]; uint32_t sum; } od = { 0x4453504Cu, 6, { 0 }, 0 };
	  od.b[XP_FMP] = 0x3C; od.b[XP_CWPRAC] = 1; h = 2166136261u ^ 6; for (int i = 0; i < XP_ND; i++) h = (h ^ od.b[i]) * 16777619u; od.sum = h;
	  memcpy(mem[0], &od, sizeof od); }
	RESTART();
	check("the 95-byte record taken over: presets and CW practice kept, the presets' names empty", xplus()[XP_FMP] == 0x3C && xplus()[XP_CWPRAC] == 1 && xplus()[XP_FMPN] == 0 && xplus()[XP_N - 1] == 0);
	memcpy(xplus() + XP_FMPN, "RNE 1", 5); xplus_save();
	RESTART();
	check("  and a name saved and read back", !memcmp(xplus() + XP_FMPN, "RNE 1", 6) && xplus()[XP_FMP] == 0x3C);
	return fails != 0;
}
