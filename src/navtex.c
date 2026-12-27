// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// NAVTEX / SITOR-B (CCIR 476), see navtex.h. The FEC (find_alpha, process_bytes, the alpha / rep time diversity) and the
// character set are fldigi's (navtex.cxx, GPL-3), by way of the Android app's Navtex.kt. The demodulator is dsc.c's MF /
// HF correlator (1615 / 1785 Hz, 100 baud), so the two GMDSS modes of the band share one front end.
#include "navtex.h"
#include <string.h>

// ---- CCIR 476: seven bits, four of them marks. The character for each code, in letters (NAV_L) and figures (NAV_F).
static const char NAV_L[129] =
	"_______________________J___F_CK________W___Y_PQ______G___MX_V__________A___S_IU____D_RE__N__ ______Z_L___H__\n____OB_T___\r_______";
static const char NAV_F[129] =
	"_______________________'___!_:(________2___6_01______&___./_;__________-___\007_87____$_43__,__ ______\"_)___#__\n____9?_5___\r_______";
enum { CODE_LTRS = 0x5a, CODE_FIGS = 0x36, CODE_ALPHA = 0x0f, CODE_BETA = 0x33, CODE_REP = 0x66, CODE_CHAR32 = 0x6a };

static int popcount7(int v) { int n = 0; v &= 0x7f; while (v) { n += v & 1; v >>= 1; } return n; }
int navtex_valid(int code) { return popcount7(code) == 4; }
char navtex_char(int code, int figs)
{
	char c = (figs ? NAV_F : NAV_L)[code & 0x7f];
	return c == '_' ? 0 : c;
}

// ---- the message assembler: ZCZC B1B2B3B4 ... NNNN, as fldigi / Navtex.kt
navtex_msg_t navtex_list[NAVTEX_MAX];
int nnavtex;
uint32_t navtex_msgs;
static uint32_t now_s;

static struct {
	char buf[2048]; int n;
	int header; char station, subject; uint8_t number;
} as;

// fldigi cleanup: runs of spaces to one space, line breaks to one '\n', trimmed
static void clean(const char *raw, char *out, int max)
{
	int o = 0, delim = 0, space = 0, seen = 0;
	for (const char *p = raw; *p && o < max - 2; p++) {
		char c = *p;
		if (c == '\n' || c == '\r') delim = 1;
		else if (c == ' ' || c == '\t') space = 1;
		else { if (seen) { if (delim) out[o++] = '\n'; else if (space) out[o++] = ' '; } delim = space = 0; seen = 1; out[o++] = c; }
	}
	out[o] = 0;
}

static void emit(int lost_header, int lost_trailer)
{
	if (as.n == 0) return;
	as.buf[as.n] = 0;
	char text[NAVTEX_TEXT]; clean(as.buf, text, NAVTEX_TEXT);
	as.n = 0;
	if ((int)strlen(text) < 3) return;
	navtex_msg_t *m;
	if (nnavtex < NAVTEX_MAX) m = &navtex_list[nnavtex++];
	else { m = &navtex_list[0]; memmove(&navtex_list[0], &navtex_list[1], (NAVTEX_MAX - 1) * sizeof *m); m = &navtex_list[NAVTEX_MAX - 1]; }
	memset(m, 0, sizeof *m);
	m->station = lost_header ? '?' : as.station;
	m->subject = lost_header ? '?' : as.subject;
	m->number = lost_header ? 0 : as.number;
	m->lost_header = (uint8_t)lost_header; m->lost_trailer = (uint8_t)lost_trailer;
	m->first_s = now_s;
	strncpy(m->text, text, NAVTEX_TEXT - 1);
	navtex_msgs++;
}

static void flush(int lost_header, int lost_trailer)
{
	if (as.n) emit(lost_header, lost_trailer);
	as.n = 0; as.header = 0; as.station = as.subject = '?'; as.number = 0;
}

static int isalnum_(char c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
static int isdigit_(char c) { return c >= '0' && c <= '9'; }

static void as_push(char c)
{
	if (as.n >= (int)sizeof as.buf - 1) { flush(!as.header, 1); }
	as.buf[as.n++] = c;
	int n = as.n;
	if (n >= 10) {
		char *h = as.buf + n - 10;
		if (h[0] == 'Z' && h[1] == 'C' && h[2] == 'Z' && h[3] == 'C' && h[4] == ' ' &&
		    isalnum_(h[5]) && isalnum_(h[6]) && isdigit_(h[7]) && isdigit_(h[8]) && (h[9] == '\n' || h[9] == '\r')) {
			as.n = n - 10;
			if (as.n) emit(!as.header, 1);
			as.n = 0; as.header = 1; as.station = h[5]; as.subject = h[6];
			as.number = (uint8_t)((h[7] - '0') * 10 + (h[8] - '0'));
			return;
		}
	}
	if (n >= 4 && as.buf[n - 4] == 'N' && as.buf[n - 3] == 'N' && as.buf[n - 2] == 'N' && as.buf[n - 1] == 'N') {
		as.n = n - 4; flush(!as.header, 0);
	}
}
static int as_bad(void)		// a character that could not be read: '*', but only inside a message
{
	if (!as.header) return 0;
	if (as.n < (int)sizeof as.buf - 1) as.buf[as.n++] = '*';
	return 1;
}

// ---- the SITOR-B decoder over the soft bits
#define NB 100				// one second of soft bits
static int bits[NB];
static int cursor, alpha_phase, shift_figs, errors, last_char;
static int rx_state;			// 0 sync setup, 1 sync, 2 reading
static int reverse;

void navtex_reverse(int on) { reverse = on ? 1 : 0; }

static int code_at(const int *a, int p) { int c = 0; for (int i = 0; i < 7; i++) if (a[p + i] > 0) c |= 1 << i; return c; }
static int valid_at(int p) { int k = 0; for (int i = 0; i < 7; i++) if (bits[p + i] > 0) k++; return k == 4; }

// where in the last second the characters line up with their repeats 35 bits back (fldigi find_alpha_characters)
static int find_alpha(void)
{
	int best_off = 0, best_score = 0;
	for (int off = 35; off < 35 + 14; off++) {
		int score = 0, reps = 0;
		for (int i = off; i < NB - 7; i += 7) {
			if (!valid_at(i)) continue;
			int code = code_at(bits, i), rep = code_at(bits, i - 35);
			score++;
			if (code == rep) {
				if (code == CODE_ALPHA || code == CODE_REP) { score = 0; continue; }
				reps++;
			} else if (code == CODE_ALPHA && code_at(bits, i - 7) == CODE_REP) reps++;
		}
		if (reps >= 3 && score + reps > best_score) { best_score = score + reps; best_off = off; }
	}
	return best_score > 8 ? best_off : -1;
}

static void flip_smallest(int *a, int p)
{
	int min_zero = -0x7fffffff, min_one = 0x7fffffff, zpos = -1, opos = -1, zeros = 0, ones = 1;	// fldigi starts ones at 1
	for (int i = 0; i < 7; i++) {
		int v = a[p + i];
		if (v < 0) { zeros++; if (v > min_zero) { min_zero = v; zpos = i; } }
		else { ones++; if (v < min_one) { min_one = v; opos = i; } }
	}
	if (zeros == 4 && zpos >= 0) a[p + zpos] = -a[p + zpos];
	else if (ones == 5 && opos >= 0) a[p + opos] = -a[p + opos];
}

static void out_char(int code);

// 1 good alpha, 0 rep used as is, -1 repaired, -2 lost (fldigi process_bytes)
static int do_bytes(int p)
{
	int code = code_at(bits, p);
	if (navtex_valid(code)) { out_char(code); return 1; }
	int rp = p - 35;
	if (rp < 0) return -1;
	int rep = code_at(bits, rp);
	if (navtex_valid(rep)) { if (rep == CODE_REP) return 0; out_char(rep); return 0; }
	int avg[7]; for (int i = 0; i < 7; i++) avg[i] = bits[p + i] + bits[rp + i];
	code = code_at(avg, 0); if (navtex_valid(code)) { out_char(code); return -1; }
	flip_smallest(bits, p); code = code_at(bits, p); if (navtex_valid(code)) { out_char(code); return -1; }
	flip_smallest(bits, rp); code = code_at(bits, rp); if (navtex_valid(code)) { out_char(code); return -1; }
	flip_smallest(avg, 0); code = code_at(avg, 0); if (navtex_valid(code)) { out_char(code); return -1; }
	return -2;
}

static void out_char(int code)
{
	switch (code) {
	case CODE_REP: if (last_char == CODE_REP) alpha_phase = 0; break;		// two reps: the phase was wrong
	case CODE_ALPHA: case CODE_BETA: case CODE_CHAR32: break;
	case CODE_LTRS: shift_figs = 0; break;
	case CODE_FIGS: shift_figs = 1; break;
	default: { char c = navtex_char(code, shift_figs); if (c) { if (c != '\r') as_push(c == '\007' ? '\'' : c); } } break;
	}
	last_char = code;
}

static void sitor_bit(int value)
{
	memmove(&bits[0], &bits[1], (NB - 1) * sizeof bits[0]);
	bits[NB - 1] = value;
	if (cursor > 0) cursor--;
	if (rx_state == 1) { int off = find_alpha(); if (off >= 0) { rx_state = 2; cursor = off; alpha_phase = 1; } else rx_state = 0; }
	if (rx_state == 2 && cursor < NB - 7) {
		if (alpha_phase) {
			int got = do_bytes(cursor);
			if (got == -2 && as_bad()) { /* '*' pushed */ }
			errors -= got;
			if (errors > 5) rx_state = 0;
			if (errors < 0) errors = 0;
		}
		alpha_phase = !alpha_phase;
		cursor += 7;
	}
}

// ---- the demodulator: dsc.c's MF / HF correlator (1615 / 1785 Hz, 100 baud, 8 kHz), soft bit -> sitor_bit
static const int16_t sintab[64] = { 0,1606,3196,4756,6270,7723,9102,10393,11585,12664,13622,14449,15136,15678,16068,16304,16383,16304,16068,15678,15136,14449,13622,12664,11585,10393,9102,7723,6270,4756,3196,1606,0,-1606,-3196,-4756,-6270,-7723,-9102,-10393,-11585,-12664,-13622,-14449,-15136,-15678,-16068,-16304,-16383,-16304,-16068,-15678,-15136,-14449,-13622,-12664,-11585,-10393,-9102,-7723,-6270,-4756,-3196,-1606 };
#define SIN(p) sintab[((p) >> 26) & 63]
#define COS(p) sintab[(((p) >> 26) + 16) & 63]
#define NW 80				// 8000 / 100
#define SPB 20480			// 80 x 256
#define W1 958314578u			// 1785 Hz (mark)
#define W0 867046523u			// 1615 Hz (space)
static struct {
	int32_t re1[NW], im1[NW], re0[NW], im0[NW], sr1, si1, sr0, si0, env1, env0, cc;
	uint32_t ph1, ph0, count; uint8_t pos, data;
} dm;

void navtex_start(void)
{
	memset(&dm, 0, sizeof dm); dm.cc = -SPB / 2;
	memset(bits, 0, sizeof bits);
	cursor = 0; alpha_phase = 0; shift_figs = 0; errors = 0; last_char = 0; rx_state = 0;
	as.n = 0; as.header = 0; as.station = as.subject = '?'; as.number = 0;
}

static int32_t mag(int32_t a, int32_t b) { if (a < 0) a = -a; if (b < 0) b = -b; return a > b ? a + (b * 3 >> 3) : b + (a * 3 >> 3); }

void navtex_samples(const int16_t *x, int n)
{
	if (!NAV_L[0]) return;
	for (int i = 0; i < n; i++) {
		int32_t v = x[i];
		int32_t a1 = v * COS(dm.ph1) >> 6, b1 = -v * SIN(dm.ph1) >> 6, a0 = v * COS(dm.ph0) >> 6, b0 = -v * SIN(dm.ph0) >> 6;
		dm.ph1 += W1; dm.ph0 += W0;
		dm.sr1 += a1 - dm.re1[dm.pos]; dm.si1 += b1 - dm.im1[dm.pos]; dm.sr0 += a0 - dm.re0[dm.pos]; dm.si0 += b0 - dm.im0[dm.pos];
		dm.re1[dm.pos] = a1; dm.im1[dm.pos] = b1; dm.re0[dm.pos] = a0; dm.im0[dm.pos] = b0;
		if (++dm.pos == NW) dm.pos = 0;
		if (dm.count < NW) { dm.count++; continue; }
		int32_t l1 = mag(dm.sr1, dm.si1), l0 = mag(dm.sr0, dm.si0);
		dm.env1 += l1 > dm.env1 ? (l1 - dm.env1) * 5 / 8 : (l1 - dm.env1) / 128;
		dm.env0 += l0 > dm.env0 ? (l0 - dm.env0) * 5 / 8 : (l0 - dm.env0) / 128;
		int32_t dd = (l1 - dm.env1 / 2) - (l0 - dm.env0 / 2);
		int32_t den = ((dm.env1 + dm.env0) >> 12) + 1, sv = dd / den;
		if (sv > 32767) sv = 32767; else if (sv < -32767) sv = -32767;
		uint8_t prev = dm.data; dm.data = dd > 0;
		if (dm.data != prev) dm.cc -= dm.cc * (rx_state ? 13 : 51) / 256;
		dm.cc += 256;
		if (dm.cc >= SPB / 2 - 256) {
			if (rx_state == 0) { errors = 0; shift_figs = 0; rx_state = 1; }
			sitor_bit(reverse ? -sv : sv);
			dm.cc -= SPB;
		}
	}
}

void navtex_tick_s(uint32_t s)
{
	static uint32_t last_push_s;
	now_s = s;
	if (as.n > 0) { if (s - last_push_s > 600) flush(!as.header, 1); }	// ten minutes of silence ends it
	else last_push_s = s;
}

#ifdef NAVTEX_TEST
static int ltrs_code[128], figs_code[128], tables_done;
static void build_tables(void)
{
	for (int c = 0; c < 128; c++) if (navtex_valid(c)) {
		if (NAV_L[c] != '_') ltrs_code[(int)NAV_L[c]] = c;
		if (NAV_F[c] != '_') figs_code[(int)NAV_F[c]] = c;
	}
	tables_done = 1;
}
static char upper(char c) { return c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
int navtex_text_to_codes(const char *t, int *out, int max)
{
	if (!tables_done) build_tables();
	int n = 0, figs = 0;
	for (const char *p = t; *p && n < max - 2; p++) {
		int ch = (unsigned char)upper(*p); if (ch >= 128) continue;
		if (figs && figs_code[ch]) out[n++] = figs_code[ch];
		else if (!figs && ltrs_code[ch]) out[n++] = ltrs_code[ch];
		else if (figs_code[ch]) { figs = 1; out[n++] = CODE_FIGS; out[n++] = figs_code[ch]; }
		else if (ltrs_code[ch]) { figs = 0; out[n++] = CODE_LTRS; out[n++] = ltrs_code[ch]; }
	}
	return n;
}
int navtex_interleave(const int *codes, int nc, int *out, int phasing, int tail)
{
	int pairs = phasing + nc + 2 + tail;
	for (int j = 0; j < pairs; j++) {
		int k = j - phasing;
		out[2 * j] = k < 0 ? CODE_REP : k < nc ? codes[k] : CODE_ALPHA;
		int r = j - 2 - phasing;
		out[2 * j + 1] = (r >= 0 && r < nc) ? codes[r] : CODE_ALPHA;
	}
	return pairs * 2;
}
#endif
