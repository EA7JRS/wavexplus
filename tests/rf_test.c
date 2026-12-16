// Copyright (C) 2026 Manuel - EA7JRS. SPDX-License-Identifier: GPL-3.0-or-later
// The FM chip (FD6818 / HR_C7000) and PA / band setup on the PC: every write to the radio's registers is logged,
// so the test checks the sequence of writes, not the hardware. It uses the same rf.c the firmware does, with
// the hardware drivers stubbed out.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include "../src/rf.h"
#include "../src/region.h"

// ---- stubs for what rf.c calls ----
#define PIN_AUDIO_SEL 1
#define PIN_VHF_PA    2
#define PIN_UHF_PA    3
static char section = 'A';
static uint32_t chip_id;
void pin_out(int p, int v) { (void)p; (void)v; }
void board_set_tone_pin(int on) { (void)on; }
void delay_ms(uint32_t ms) { (void)ms; }
void delay_us(uint32_t us) { (void)us; }
uint32_t millis(void) { return 0; }
int c7_tx_tone(int f, int amp) { (void)f; (void)amp; return 0; }
void c7_fm_tx(int wide) { (void)wide; }
void c7_ssb(int on) { (void)on; }
void c7_am(int on) { (void)on; }
void c7_rx_tone_off(void) {}
void c7_set_freq(uint32_t hz, int tx) { (void)hz; (void)tx; }
void c7_rx_start(int wide, int tone_hz, int dcs_code, int dcs_inv, int squelch, int ssb, int am)
{
	(void)wide; (void)tone_hz; (void)dcs_code; (void)dcs_inv; (void)squelch; (void)ssb; (void)am;
}
void c7_tx_start(int wide, int tone_hz, int dcs_code, int dcs_inv, int dcs_tail, int dcs_tx_tail)
{
	(void)wide; (void)tone_hz; (void)dcs_code; (void)dcs_inv; (void)dcs_tail; (void)dcs_tx_tail;
}
void cal_power_pa(int uhf, int high, uint8_t *pa_out, uint8_t *drive_out, uint8_t *c7_out)
{
	(void)uhf;
	*pa_out = high ? 120 : 40;
	*drive_out = high ? 60 : 20;
	*c7_out = 50;
}
void cal_power_pa_cw(int uhf, int high, uint8_t *pa_out, uint8_t *drive_out)
{
	(void)uhf;
	*pa_out = high ? 110 : 35;
	*drive_out = high ? 50 : 15;
}
int cal_fm_dev(int uhf, int wide) { (void)uhf; (void)wide; return 100; }

// ---- register log ----
typedef struct { uint8_t reg; uint16_t val; } wr_t;
static wr_t logv[256];
static int nlog;
static void log_clear(void) { nlog = 0; }

// ---- the FD6818 driver rf.c calls, through the test's macro ----
static int fd_wr_real(uint8_t reg, uint16_t val)
{
	if (nlog < 256) logv[nlog++] = (wr_t){ reg, val };
	return 1;
}
#define fd_wr(r, v) fd_wr_real((r), (v))

// pull rf.c in directly so static helpers (rx43, ...) and the test's fd_wr macro are in scope
#include "../src/rf.c"

// test helpers: find a register write in logv[from .. nlog)
static int find_wr(int from, uint8_t reg, uint16_t val)
{
	for (int i = from; i < nlog; i++)
		if (logv[i].reg == reg && logv[i].val == val) return i;
	return -1;
}
static uint16_t last(int from, uint8_t reg)
{
	for (int i = nlog - 1; i >= from; i--)
		if (logv[i].reg == reg) return logv[i].val;
	return 0xFFFF;
}
static const char *logstr(int from)
{
	static char buf[512];
	int p = 0;
	for (int i = from; i < nlog && p < 500; i++)
		p += snprintf(buf + p, sizeof buf - (size_t)p, "%s%02x=%04x", i > from ? " " : "", logv[i].reg, logv[i].val);
	buf[p] = 0;
	return buf;
}

static int fails;
static void check(const char *name, int cond, const char *detail)
{
	if (cond) { printf("ok   %s\n", name); }
	else { printf("FAIL %s -- %s\n", name, detail); fails++; }
}

// ---- the test cases ----
static void run_section(char sec, uint32_t id)
{
	char label[120];
	section = sec;
	chip_id = id;
	rf_init();
	log_clear();

	rf_rx_on(0, 0, 0, 0, 0, 0);
	snprintf(label, sizeof label, "%c: the chip's ID picks the section", sec);
	check(label, (sec == 'A' && rx43(0, 0) == 0x3008) || (sec == 'B' && rx43(0, 0) == 0x2048),
	      sec == 'A' ? "expected A (0x3008)" : "expected B (0x2048)");

	// DCS receive: 0x07, 0x08 (twice), 0x51 in that order, before 0x30 turns the receiver on; 0x52 tail off
	log_clear();
	rf_rx_on(0, 0, 23, 0, 0, 0);
	int i07 = find_wr(0, 0x07, 0x0AD7);
	int i08a = find_wr(0, 0x08, 0x0813);
	int i08b = find_wr(i08a + 1, 0x08, 0x8763);
	int i51 = find_wr(0, 0x51, sec == 'B' ? 0x802A : 0xA02A);
	int i30 = find_wr(0, 0x30, 0xC4DF);
	snprintf(label, sizeof label, "%c: receive D023N: 07=0AD7, 08=0813, 08=8763, 51=%04x (this radio's level), in that order, before the receiver is on",
	         sec, sec == 'B' ? 0x802A : 0xA02A);
	check(label, i07 >= 0 && i08a > i07 && i08b > i08a && i51 > i08b && i30 > i51, logstr(0));

	snprintf(label, sizeof label, "%c: receive: 52=028F (tail generator off)", sec);
	check(label, find_wr(0, 0x52, 0x028F) >= 0, logstr(0));

	// squelch and tone/code flags on the receive path: a carrier without the code is shut, but counted as a carrier
	// (saver, dual watch, busy lock). A found flag seen only between two looks (the 3 ms peek) must still open it
	static const uint16_t raw_no_code[16]    = { 0x0100, 0x0100, 0x0100, 0x0100 };
	static const uint16_t raw_turnoff_only[16] = { 0x0500, 0x0500, 0x0500, 0x0500 }; // bit 10 (134.4 Hz), no code
	static const uint16_t raw_inv_only[16]   = { 0x8100, 0x8100, 0x8100, 0x8100 }; // bit 15 (inverted), no code
	static const uint16_t raw_code_ok[16]    = { 0x4100, 0x4100, 0x4100, 0x4100 }; // bit 14 (code matched)
	static const uint16_t raw_both[16]       = { 0x4500, 0x4500, 0x4500, 0x4500 }; // code + turn-off flag together
	static const uint16_t raw_inv_ok[16]     = { 0x8100, 0x8100, 0x8100, 0x8100 }; // bit 15 on inverted channel

	rf_rx_on(0, 0, 23, 0, 0, 0);
	rf_tone_peek(raw_no_code, 4);
	int open, carr, found, tail;
	rf_tone_open(0, 0, 0, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: a carrier without the code: shut, and counted as a carrier (saver, dual watch, busy lock)", sec);
	check(label, !open && carr, "");

	rf_tone_peek(raw_turnoff_only, 4);
	rf_tone_open(0, 0, 0, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: the 134.4 Hz flag alone (bit 10): shut", sec);
	check(label, !open, "");

	rf_tone_peek(raw_inv_only, 4);
	rf_tone_open(0, 0, 0, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: the inverted code's flag (bit 15) on a normal channel: shut", sec);
	check(label, !open, "");

	rf_tone_peek(raw_code_ok, 4);
	rf_tone_open(0, 0, 0, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: the code's flag (bit 14): open at the next look", sec);
	check(label, open, "");

	// the flag gone for 200 ms: still open (the stock firmware's hold); gone for 360 ms: shut
	rf_tone_peek(raw_no_code, 4);
	rf_tone_open(0, 0, 200, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: the flag gone for 200 ms: still open (the stock firmware's hold)", sec);
	check(label, open, "");
	rf_tone_peek(raw_no_code, 4);
	rf_tone_open(0, 0, 160, &open, &carr, &found, &tail); // 200 + 160 = 360 ms
	snprintf(label, sizeof label, "%c: gone for 360 ms: shut", sec);
	check(label, !open, "");

	// open again; then the turn-off code (bit 10, code gone): shut at the next look; code + turn-off together: open
	rf_tone_peek(raw_code_ok, 4);
	rf_tone_open(0, 0, 0, &open, &carr, &found, &tail);
	rf_tone_peek(raw_turnoff_only, 4);
	rf_tone_open(0, 0, 20, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: open again; then the turn-off code (bit 10, code gone): shut at the next look", sec);
	check(label, !open, "");

	rf_tone_peek(raw_both, 4);
	rf_tone_open(0, 0, 0, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: code and turn-off flag together: open (the code wins)", sec);
	check(label, open, "");

	// a found flag seen only between two looks (the 3 ms peek)
	rf_tone_peek(raw_no_code, 4);
	rf_tone_peek(raw_code_ok, 4);  // caught by the 3 ms peek
	rf_tone_peek(raw_no_code, 4);
	rf_tone_open(0, 0, 20, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: a found flag seen only between two looks (the 3 ms peek): open", sec);
	check(label, open && found, "");

	// Radio check numbers count looks, found and tail
	uint32_t looks0 = tone_looks, found0 = tone_found, tails0 = tone_tails;
	rf_tone_peek(raw_turnoff_only, 4);
	rf_tone_open(0, 0, 20, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: Radio check numbers count looks, found and tail", sec);
	check(label, tone_looks > looks0 && tone_found > found0 && tone_tails > tails0, "");

	// no carrier: shut and not a carrier
	rf_rx_on(0, 0, 23, 0, 0, 0);
	rf_tone_open(1, 0, 0, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: the carrier gone: shut, no carrier", sec);
	check(label, !open && !carr, "");

	// inverted DCS receive
	log_clear();
	rf_rx_on(0, 0, 23, 1, 0, 0);
	snprintf(label, sizeof label, "%c: receive D023I: 51=A02A", sec);
	check(label, find_wr(0, 0x51, 0xA02A) >= 0, logstr(0));

	rf_tone_peek(raw_code_ok, 4);
	rf_tone_open(0, 1, 0, &open, &carr, &found, &tail);
	snprintf(label, sizeof label, "%c: inverted channel: shut on bit 14, open on bit 15", sec);
	check(label, !open, "");
	rf_tone_peek(raw_inv_ok, 4);
	rf_tone_open(0, 1, 0, &open, &carr, &found, &tail);
	check(label, open, "");

	// CTCSS receive: 0x07, 0x07, 0x51 before receiver on
	log_clear();
	rf_rx_on(0, 1000, 0, 0, 0, 0);
	int c07a = find_wr(0, 0x07, 0x0811);
	int c07b = find_wr(c07a + 1, 0x07, 0x21CE);
	int c51  = find_wr(0, 0x51, 0x9042);
	int c30  = find_wr(0, 0x30, 0xC4DF);
	snprintf(label, sizeof label, "%c: receive 100.0 Hz: 07=0811, 07=21CE,
