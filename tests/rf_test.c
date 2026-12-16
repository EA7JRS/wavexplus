// Host test for src/rf.c: the FD6818's bus is decoded from the pin calls, so every register write and read of a
// receive tune, a squelch pass and a transmission can be checked against the stock firmware's words.
//   gcc -O1 -Isrc -o build/rf_test tests/rf_test.c && build/rf_test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/mman.h>
#include "../src/hw.h"
// the pins go to the bus model below instead of the GPIO registers
static void t_pin_write(int pin, int v);
static int t_pin_get(int pin);
#define pin_set(p, v) t_pin_write(p, v)
#define pin_out(p, v) t_pin_write(p, v)
#define pin_input(p) ((void)(p))
#define pin_get(p) t_pin_get(p)
#include "../src/rf.c"
#undef pin_set
#undef pin_out
#undef pin_input
#undef pin_get

// ---- the board: pins, time, interrupts ----
static uint16_t regs[128];
static struct { uint8_t r; uint16_t v; } wlog[4096]; static int nlog;
static int cs = 1, ck, dout, nbits, reading, rdbit; static uint32_t sh; static uint16_t rdval;
static int pins[128];
static uint16_t on_read(uint8_t r) { return regs[r]; }
static void frame_end(void) { if (!reading && nbits == 24) { uint8_t r = (sh >> 16) & 0x7F; uint16_t v = sh & 0xFFFF; if (r) regs[r] = v;	/* (register 0 keeps the chip's ID) */ if (nlog < 4096) { wlog[nlog].r = r; wlog[nlog].v = v; nlog++; } } }
static void t_pin_write(int pin, int v)
{
	pins[pin & 127] = v;
	if (pin == PIN_FD_CS) { if (!v && cs) { nbits = 0; sh = 0; reading = 0; } if (v && !cs) frame_end(); cs = v; }
	else if (pin == PIN_FD_DATA) dout = v;
	else if (pin == PIN_FD_CLK) {
		if (v && !ck && !cs) {
			if (!reading) { sh = (sh << 1) | (uint32_t)(dout & 1); nbits++; if (nbits == 8 && (sh & 0x80)) { reading = 1; rdval = on_read(sh & 0x7F); rdbit = 16; } }
			else rdbit--;
		}
		ck = v;
	}
}
static int t_pin_get(int pin) { if (pin == PIN_FD_DATA && reading) return (rdval >> rdbit) & 1; return pins[pin & 127]; }
void delay_us(uint32_t us) { (void)us; }
void delay_ms(uint32_t ms) { (void)ms; }
uint32_t irq_off(void) { return 0; }
void irq_restore(uint32_t p) { (void)p; }
static uint32_t t_ms; uint32_t millis(void) { return t_ms; }	// 1.5 (PR #86): the transmit time counted for the 50 % limit
static uint32_t duty_got; void radio_duty_add(uint32_t ms) { duty_got += ms; }
// ---- the HR_C7000 and the calibration ----
static int c7_tone_type = -1, c7_tx;
void c7_tx_tone(int type, uint16_t value) { (void)value; c7_tone_type = type; }
void c7_fm_tx(int wide) { (void)wide; c7_tx = 1; }
void c7_fm_idle(void) { c7_tx = 0; }
void c7_fm_rx(int wide) { (void)wide; }
void c7_play(int on) { (void)on; }
void c7_mod_bias(uint8_t c, uint16_t m) { (void)c; (void)m; }
int cal_valid(void) { return 1; }
uint8_t cal_tx_center(void) { return 0x80; }
uint16_t cal_modcal(uint32_t hz) { (void)hz; return 0x4D4D; }
uint16_t cal_drive(uint32_t hz, int level) { (void)hz; return (uint16_t)(1000 + 500 * level); }
uint8_t cal_reg40(uint32_t hz) { (void)hz; return 0xEA; }
uint8_t cal_sub_level(int dcs) { return (uint8_t)(dcs ? 0x2A : 0x42); }	// the owner's radio: page +0x201 = 42, +0x202 = 2A

static int fails, oks;
static void check(const char *name, int ok, const char *detail) { if (ok) { oks++; printf("ok   %s\n", name); } else { fails++; printf("FAIL %s -- %s\n", name, detail); } }
static char *logstr(int from)
{
	static char b[8192]; char *p = b; *p = 0;
	for (int i = from; i < nlog; i++) p += sprintf(p, "%s%02x=%04x", i > from ? " " : "", wlog[i].r, wlog[i].v);
	return b;
}
static int wrote(int from, uint8_t r, uint16_t v) { for (int i = from; i < nlog; i++) if (wlog[i].r == r && wlog[i].v == v) return i; return -1; }
static int last(int from, uint8_t r) { for (int i = nlog - 1; i >= from; i--) if (wlog[i].r == r) return wlog[i].v; return -1; }
static void quiet(void) { regs[0x65] = 55; regs[0x67] = 96; }		// no signal: noise 55, about -112 dBm
static void carrier(void) { regs[0x65] = 8; regs[0x67] = 200; }	// a strong carrier
static void flags(uint16_t f) { regs[0x0C] = (uint16_t)(0x0200 | f); }	// the lock bit stays
static void polls(int n) { for (int i = 0; i < n; i++) rf_poll(3); }

static void start(uint16_t id)
{
	memset(regs, 0, sizeof regs); nlog = 0;
	regs[0] = id; flags(0); quiet();
	section = '-'; cur_hz = 0; cur_am = cur_wide = open_now = forced_mute = 0; cur_tone = 0; cur_dcs = 0; txing = 0; napping = 0; dmr_mode = 0;
	memset(&rf, 0, sizeof rf); memset(quiet_db, 0, sizeof quiet_db);
	rf_init();
	regs[0] = id;		// (the reset write cleared the model's word)
}
// a write to register 0 must not change the chip's ID in the model
static uint16_t id_keep;

int main(void)
{
	// the DACs and the IO mux the code touches, at their real addresses
	if (mmap((void *)0x140F0000, 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED ||
	    mmap((void *)0x11000000, 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { perror("mmap"); return 2; }
	(void)id_keep;
	char d[256];
	for (int sec = 0; sec < 2; sec++) {
		const char S = sec ? 'B' : 'A';
		char nm[160];
#define N(s) (snprintf(nm, sizeof nm, "%c: %s", S, s), nm)
		start(sec ? 0x4829 : 0x4819);
		snprintf(d, sizeof d, "section %c id %04x", section, rf.chip_id);
		check(N("the chip's ID picks the section"), section == S, d);

		// ---- receive, D023 normal
		int n0 = nlog;
		rf_tune_tone(146550000, 1, 0, 0x13);
		int i7 = wrote(n0, 0x07, 0x0AD7), i8a = wrote(n0, 0x08, 0x0813), i8b = wrote(n0, 0x08, 0x8763), i51 = wrote(n0, 0x51, 0x802A), irx = wrote(n0, 0x30, 0xBFF1);
		check(N("receive D023N: 07=0AD7, 08=0813, 08=8763, 51=802A (this radio's level), in that order, before the receiver is on"),
		      i7 >= 0 && i7 < i8a && i8a < i8b && i8b < i51 && i51 < irx, logstr(n0));
		check(N("receive: 52=028F (tail generator off)"), last(n0, 0x52) == 0x028F, logstr(n0));
		if (sec) check(N("B: 2E=9608, 2F=9890 with a code"), last(n0, 0x2E) == 0x9608 && last(n0, 0x2F) == 0x9890, logstr(n0));
		// the squelch: carrier but no code
		carrier(); flags(0); polls(30);
		check(N("a carrier without the code: shut, and counted as a carrier (saver, dual watch, busy lock)"), !rf.open && rf.carrier, "");
		flags(0x0400); polls(20);
		check(N("the 134.4 Hz flag alone (bit 10): shut"), !rf.open, "");
		flags(0x8000); polls(20);
		check(N("the inverted code's flag (bit 15) on a normal channel: shut"), !rf.open, "");
		flags(0x4000); polls(1);
		check(N("the code's flag (bit 14): open at the next look"), rf.open, "");
		flags(0); polls(10);
		check(N("the flag gone for 200 ms: still open (the stock firmware's hold)"), rf.open, "");
		polls(8);
		check(N("gone for 360 ms: shut"), !rf.open, "");
		flags(0x4000); polls(2); flags(0x0400); polls(1);
		check(N("open again; then the turn-off code (bit 10, code gone): shut at the next look"), !rf.open, "");
		flags(0x4400); polls(2);
		check(N("code and turn-off flag together: open (the code wins)"), rf.open, "");
		// a flag that shows only between two looks
		flags(0); polls(20);
		flags(0x4000); rf_sub_peek(); flags(0); polls(1);
		check(N("a found flag seen only between two looks (the 3 ms peek): open"), rf.open, "");
		snprintf(d, sizeof d, "sub %04x n %u found %u tail %u", rf.sub, rf.sub_n, rf.sub_found, rf.sub_tail);
		check(N("Radio check numbers count looks, found and tail"), rf.sub_n > 50 && rf.sub_found >= 4 && rf.sub_tail >= 20, d);
		quiet(); flags(0); polls(40);
		check(N("the carrier gone: shut, no carrier"), !rf.open && !rf.carrier, "");

		// ---- receive, D023 inverted
		n0 = nlog; rf_tune_tone(146550000, 1, 0, 0x8013);
		check(N("receive D023I: 51=A02A"), wrote(n0, 0x51, 0xA02A) >= 0, logstr(n0));
		carrier(); flags(0x4000); polls(20);
		int a = rf.open; flags(0x8000); polls(2);
		check(N("inverted channel: shut on bit 14, open on bit 15"), !a && rf.open, "");
		quiet(); flags(0); polls(40);

		// ---- receive, CTCSS 100.0 and none
		n0 = nlog; rf_tune_tone(146550000, 1, 1000, 0);
		i7 = wrote(n0, 0x07, 0x0811); int i7b = wrote(n0, 0x07, 0x21CE); i51 = wrote(n0, 0x51, 0x9042); irx = wrote(n0, 0x30, 0xBFF1);
		check(N("receive 100.0 Hz: 07=0811, 07=21CE, 51=9042, before the receiver is on"), i7 >= 0 && i7 < i7b && i7b < i51 && i51 < irx, logstr(n0));
		if (sec) check(N("B: 2E=8608, 2F=1890 with a tone"), last(n0, 0x2E) == 0x8608 && last(n0, 0x2F) == 0x1890, logstr(n0));
		carrier(); flags(0x4000); polls(20); a = rf.open; flags(0x0400); polls(1);
		int b = rf.open; flags(0x0800); polls(1);
		check(N("tone channel: a code flag does nothing; bit 10 opens; the 55 Hz tail (bit 11) shuts at the next look"), !a && b && !rf.open, "");
		quiet(); flags(0); polls(40);
		n0 = nlog; rf_tune_tone(146550000, 1, 0, 0);
		check(N("no tone: 07=0470, 07=21CE, 51=0000 (the stock firmware's)"), wrote(n0, 0x07, 0x0470) >= 0 && wrote(n0, 0x07, 0x21CE) >= 0 && last(n0, 0x51) == 0, logstr(n0));
		carrier(); polls(3);
		check(N("no tone: the carrier opens"), rf.open, "");
		quiet(); polls(40);

		// ---- 1.3 test6: section B's DMR receive set-ups (rf_dmr_b_set). The DMR entry leaves the power-on frequency
		// control alone;
