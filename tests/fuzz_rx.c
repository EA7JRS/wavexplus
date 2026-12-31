// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+ DM-32: what comes in from the air or the cable, damaged on purpose. Each reader gets its good examples with
// bytes changed, cut, doubled and swapped, and plain noise, built with the sanitizers (tests/fuzz_rx.sh): a read or a
// write outside a buffer, a shift too far or a signed overflow stops the run and shows the input that did it.
// A radio hears whatever anyone sends: none of these may take it down.
//   build/fuzz_rx [rounds per reader] [seed]
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aprs_fmt.h"
#include "ax25.h"
#include "il2p.h"
#include "fx25.h"
#include "ais.h"
#include "dsc.h"
#include "same.h"
#include "ssdv.h"
#include "dprs.h"
#include "ysf_gps.h"
#include "dmr_gps.h"
#include "rds.h"
#include "b406.h"
#include "gps.h"
#include "aprs.h"
#include "afsk.h"

static uint64_t rs = 88172645463325252ull;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (uint32_t)(rs >> 16); }
static int rn(int n) { return n > 0 ? (int)(rnd() % (uint32_t)n) : 0; }

static const char *cur = "";
static uint8_t in[1024];
static int in_n;
static long rounds_done;
void __asan_on_error(void);
void __asan_on_error(void)
{
	fprintf(stderr, "\nfuzz_rx: reader '%s', round %ld, input (%d bytes):\n", cur, rounds_done, in_n);
	for (int i = 0; i < in_n; i++) fprintf(stderr, "%02X", in[i]);
	fprintf(stderr, "\n\"");
	for (int i = 0; i < in_n; i++) fputc(in[i] >= 32 && in[i] < 127 ? in[i] : '.', stderr);
	fprintf(stderr, "\"\n");
}

// the bytes that mean something to one reader or another
static const uint8_t special[] = { 0, 0xFF, 0x7F, 0x80, ' ', ',', '.', '/', '\\', ':', ';', '!', '=', '@', '`', '\'', '{', '}', '|',
	'_', '*', '$', '#', '>', '<', ')', '(', '-', '+', 'A', 'z', '0', '9', 'N', 'S', 'E', 'W', '\r', '\n', 0x1C, 0x1D, 0x03, 0xF0 };
static int mutate(const uint8_t *seed, int sn, int max)
{
	int n = sn > max ? max : sn;
	if (seed != in) memcpy(in, seed, (size_t)n);
	int k = 1 + rn(4);
	if (!rn(20)) { n = rn(max + 1); for (int i = 0; i < n; i++) in[i] = (uint8_t)rnd(); return n; }	// plain noise
	while (k--) {
		int at = rn(n ? n : 1);
		switch (rn(9)) {
		case 0: if (n) in[at] = (uint8_t)rnd(); break;
		case 1: if (n) in[at] = special[rn((int)sizeof special)]; break;
		case 2: if (n) in[at] ^= (uint8_t)(1u << rn(8)); break;
		case 3: n = at; break;									// cut
		case 4: if (n < max) { memmove(in + at + 1, in + at, (size_t)(n - at)); in[at] = special[rn((int)sizeof special)]; n++; } break;
		case 5: if (n > 1) { memmove(in + at, in + at + 1, (size_t)(n - at - 1)); n--; } break;
		case 6: { int l = 1 + rn(8); if (at + l > n) l = n - at; if (n + l <= max && l > 0) { memmove(in + at + l, in + at, (size_t)(n - at)); n += l; } } break;	// doubled
		case 7: if (n) { int l = 1 + rn(12); if (at + l > n) l = n - at; memset(in + at, special[rn((int)sizeof special)], (size_t)l); } break;
		case 8: if (n) { int l = 1 + rn(6); if (at + l > n) l = n - at; for (int i = 0; i < l; i++) in[at + i] = (uint8_t)('0' + rn(10)); } break;
		}
	}
	return n;
}

// ---- APRS: the information field, and whole AX.25 frames ----
static const char *const aprs_seeds[] = {
	"!3636.00N/00612.00W>APRS LoRa+ 145.500MHz T088 -060 R25k",
	"=3636.00N\\00612.00W-PHG5132/A=000123 hello !W47!",
	"@092345z3636.00N/00612.00W_090/010g015t072r001p002P003h50b10153",
	"/092345h3636.00N/00612.00W>088/036/A=001234",
	"!/5L!!<*e7>7P[ comment |!!!!!!!!!!!!!!|",
	"=/5L!!<*e7> sT",
	"`(_fn\"Oj/]TEST=|3!|",
	"'(_fn\"Oj/`\"4T}146.520MHz_%",
	";LEADER   *092345z4903.50N/07201.75W>088/036",
	";146.94-R *111111z3636.00N/00612.00W r T100 +060",
	")AID #2!4903.50N/07201.75WA",
	")X_3636.00N/00612.00W>",
	">092345zStatus text here",
	":EA7JRS-9 :hello there{12}34",
	":EA7JRS-9 :ack12",
	":EA7JRS-9 :rej12}AB",
	":BLN1WX   :bulletin text",
	":EA7JRS   :PARM.Battery,Btemp,ATemp,Pres,Alt,Camra,Chut,Sun,10m,ATV",
	":EA7JRS   :EQNS.0,5.2,0,0,.53,-32,3,4.39,49,-32,3,18,1,2,3",
	":EA7JRS   :UNIT.v/100,deg.F,deg.F,Mbar,Kft,Click,OPEN,on,on,hi",
	":EA7JRS   :BITS.10110000,N0QBF's Big Balloon",
	"T#005,199,000,255,073,123,01101001",
	"T#MIC,199,000,255,073,123",
	"_10090556c220s004g005t077r000p000P000h50b09900wRSW",
	"$GPRMC,092345,A,3636.00,N,00612.00,W,022.4,084.4,230394,003.1,W*6A",
	"$GPGGA,092345,3636.00,N,00612.00,W,1,08,0.9,545.4,M,46.9,M,,*47",
	"?APRS?",
	"}EA1XXX>APRS,TCPIP,EA7JRS*:!3636.00N/00612.00W>third",
	"}EA1XXX>APRS,TCPIP,EA7JRS*:}EA2YYY>APRS:}EA3ZZZ>APRS::EA7JRS-9 :deep{1",
	"!3636.  N/00612.  W>ambiguous",
	"!0000.00S/00000.00E>",
	"!9000.00N/18000.00W>PHG9999",
	"<IGATE,MSG_CNT=1,LOC_CNT=2",
	"{{Zuser defined",
	",191146,V,4214.2466,N,07303.5181,W,417.238,114.5,091099,14.7,W/GPS FIX",
};
#define NAPRS ((int)(sizeof aprs_seeds / sizeof aprs_seeds[0]))
static void fz_aprs(void)
{
	aprs_pkt_t p; aprs_qsy_t q; char out[128], dest[8];
	const char *s = aprs_seeds[rn(NAPRS)];
	if (rn(2)) {						// the information field alone
		in_n = mutate((const uint8_t *)s, (int)strlen(s), 330);
		in[in_n] = 0;
		memset(&p, 0, sizeof p); strcpy(p.src, "EA7JRS-9"); strcpy(p.dst, rn(2) ? "APLJRT" : "S6S6T0");
		aprs_parse_info((const char *)in, in_n, &p);
	} else {						// a whole frame: addresses, control, PID, information
		uint8_t f[400]; int n = 0, via = rn(9);
		static const char *const dsts[] = { "APLJRT", "S6S6T0", "3V3V0P", "APRS", "GPSMV", "T7SVVW" };
		ax25_put_addr(f + n, dsts[rn(6)], rn(16), 0, 0); n += 7;
		ax25_put_addr(f + n, "EA7JRS", rn(16), via == 0, 0); n += 7;
		for (int i = 0; i < via; i++) { ax25_put_addr(f + n, rn(2) ? "WIDE2" : "EA7RKC", rn(16), i == via - 1, rn(2)); n += 7; }
		f[n++] = 0x03; f[n++] = 0xF0;
		int l = (int)strlen(s); memcpy(f + n, s, (size_t)l); n += l;
		in_n = mutate(f, n, 400);
		if (!aprs_parse(in, in_n, &p)) return;
	}
	// what the screens do with a packet: every string must end inside its field
	if (strlen(p.src) >= sizeof p.src || strlen(p.dst) >= sizeof p.dst || strlen(p.via) >= sizeof p.via || strlen(p.name) >= sizeof p.name ||
	    strlen(p.to) >= sizeof p.to || strlen(p.id) >= sizeof p.id || strlen(p.ackid) >= sizeof p.ackid || strlen(p.text) >= sizeof p.text) {
		fprintf(stderr, "a field without its end\n"); abort();
	}
	if (p.dev) (void)strlen(p.dev);
	if (p.mice >= MICE_N) { fprintf(stderr, "Mic-E status %d\n", p.mice); abort(); }
	aprs_qsy(p.name, p.text, &q);
	if (p.lat != APRS_NOPOS) {				// and back out, as the digipeater's and the beacon's writers would
		aprs_pos_t o = { p.lat, p.lon, p.course, p.speed, p.alt, p.sym_t, p.sym_c, p.msg_cap, (uint8_t)rn(2), (uint8_t)(p.mice % MICE_N), p.text, p.amb };
		aprs_info_pos(&o, rn(FMT_N), out, sizeof out, dest);
	}
}

// ---- AIS sentences from the cable ----
static const char *const ais_seeds[] = {
	"!AIVDM,1,1,,A,13aEOK?P00PD2wVMdLDRhgvL289?,0*26",
	"!AIVDM,2,1,3,B,55P5TL01VIaAL@7WKO@mBplU@<PDhh000000001S;AJ::4A80?4i@E53,0*3E",
	"!AIVDM,2,2,3,B,1@0000000000000,2*55",
	"!AIVDM,1,1,,A,B52K>;h00Fc>jpUlNV@ikwpUoP06,0*4C",
	"!AIVDM,1,1,,B,C5N3SRgPEnJGEBT>NhWAwwo862PaLELTBJ:V00000000S0D:R220,0*0B",
	"!AIVDM,1,1,,A,E>jHC=c6:W2h22R`@1:WdP00000Opa@D?2NN800003v010,4*13",
	"!AIVDM,1,1,,A,H52KMeDU653hhhi0000000000000,0*1A",
	"!AIVDM,1,1,,A,>5?Per18=HB1U:1@E=B0m<L,2*51",
	"!AIVDO,1,1,,,13aEOK?P00PD2wVMdLDRhgvL289?,0*58",
};
static void fz_ais(void)
{
	static char buf[128]; static ais_asm_t a = { buf, sizeof buf, 0, 0, 0, 0 };
	ais_msg_t m;
	const char *s = ais_seeds[rn((int)(sizeof ais_seeds / sizeof ais_seeds[0]))];
	in_n = mutate((const uint8_t *)s, (int)strlen(s), 200); in[in_n] = 0;
	if (ais_sentence(&a, (const char *)in, &m)) {
		if (strlen(m.name) >= sizeof m.name || strlen(m.call) >= sizeof m.call || strlen(m.text) >= sizeof m.text) { fprintf(stderr, "AIS field\n"); abort(); }
		ais_sart(&m);
		uint32_t cpa; int32_t t;
		if (m.has_pos) ais_cpa(3660000, -620000, rn(400), rn(3600), m.lat_e5, m.lon_e5, m.sog_kn10, m.cog10, &cpa, &t);
	}
	in_n = mutate(in, in_n, 200); in[in_n] = 0;
	ais_decode((const char *)in, in_n, &m);
}

// ---- DSC: a call's symbols ----
static void fz_dsc(void)
{
	static const uint8_t alert[] = { 112, 22, 41, 23, 45, 60, 107, 13, 63, 60, 61, 20, 12, 34, 100, 127 };
	static const uint8_t indiv[] = { 120, 0, 22, 41, 23, 45, 100, 22, 40, 0, 0, 10, 100, 126, 90, 0, 6, 126, 126, 126, 117 };
	static const uint8_t area[] = { 102, 3, 60, 0, 61, 5, 5, 108, 22, 41, 23, 45, 60, 109, 126, 126, 126, 126, 126, 126, 127 };
	const uint8_t *s = rn(3) == 0 ? alert : rn(2) ? indiv : area;
	int sn = s == alert ? (int)sizeof alert : s == indiv ? (int)sizeof indiv : (int)sizeof area;
	in_n = mutate(s, sn, 80);
	if (rn(3)) for (int i = 0; i < in_n; i++) if (in[i] > 127 && in[i] != 0xFF) in[i] &= 127;
	dsc_call_t c;
	if (dsc_parse(in, in_n, &c)) {
		dsc_alarm(&c); dsc_ship(&c); dsc_fmt_name(c.fmt); dsc_cat_name(c.cat); dsc_nature_name(c.nature);
		dsc_for_me(&c, 224123450, 1, 3660000, -620000);
	}
	dsc_inject(in, in_n);
}

// ---- SAME headers ----
static void fz_same(void)
{
	static const char *const seeds[] = { "ZCZC-WXR-TOR-036047-036081+0030-1051700-KOKX/NWS-", "ZCZC-EAS-RWT-012057-012081-012101-012103-012115+0030-2780415-WTSP/TV-",
		"ZCZC-CIV-EVI-000000+9959-3662359-A/B-", "ZCZC-PEP-EAN-000000+0015-0010000-WHITEHSE-" };
	const char *s = seeds[rn(4)];
	in_n = mutate((const uint8_t *)s, (int)strlen(s), 300); in[in_n] = 0;
	same_msg_t m;
	if (same_parse((const char *)in, &m)) {
		if (m.nloc > SAME_LOCS || strlen(m.org) >= sizeof m.org || strlen(m.ev) >= sizeof m.ev || strlen(m.sender) >= sizeof m.sender) { fprintf(stderr, "SAME field\n"); abort(); }
		same_event_name(m.ev); same_event_kind(m.ev); same_event_level(m.ev); same_org_name(m.org);
		uint32_t mine[2] = { 36047, 12000 }; same_matches(&m, mine, 2);
	}
}

// ---- SSDV: a packet whose check sums are right can still say anything ----
static int px_bad;
static uint16_t px_w, px_h;
static void px(int x, int y, int w, int h, const color_t *p)
{
	if (x < 0 || y < 0 || w <= 0 || h <= 0 || w > 16 || h > 16) px_bad = 1;
	volatile color_t sum = 0;
	for (int i = 0; i < w * h && i < 256; i++) sum = (color_t)(sum + p[i]);	// (the pixels are there to read)
	(void)px_w; (void)px_h;
}
static void fz_ssdv(void)
{
	static uint8_t pkt[SSDV_PKT]; static int have;
	if (!have || !rn(50)) { for (int i = 0; i < SSDV_PKT; i++) pkt[i] = (uint8_t)rnd(); pkt[0] = 0x55; pkt[1] = 0x66; have = 1; ssdv_dec_reset(); }
	// a header that mostly makes sense, then its fields pushed to their ends
	pkt[7] = (uint8_t)(rn(8) ? 0 : rnd()); pkt[8] = (uint8_t)rn(6);			// packet id
	pkt[9] = (uint8_t)(rn(6) ? 1 + rn(40) : rnd()); pkt[10] = (uint8_t)(rn(6) ? 1 + rn(30) : rnd());	// width, height in 16s
	pkt[11] = (uint8_t)rnd();								// flags: quality, EOI, mode
	pkt[12] = (uint8_t)(rn(4) ? rn(SSDV_PAYLOAD) : rnd());					// MCU offset
	pkt[13] = (uint8_t)(rn(4) ? 0 : rnd()); pkt[14] = (uint8_t)rnd();			// MCU id
	for (int k = rn(40); k > 0; k--) pkt[15 + rn(SSDV_PAYLOAD)] = (uint8_t)rnd();
	memcpy(in, pkt, SSDV_PKT); in_n = SSDV_PKT;
	ssdv_info_t i; ssdv_header(pkt, &i);
	if (strlen(i.call) >= sizeof i.call) { fprintf(stderr, "SSDV call\n"); abort(); }
	px_w = i.width; px_h = i.height; px_bad = 0;
	if (ssdv_dec_packet(pkt, px) < 0) { ssdv_dec_reset(); ssdv_dec_packet(pkt, px); }
	ssdv_dec_done();
	if (px_bad) { fprintf(stderr, "SSDV: an MCU outside what a block can be\n"); abort(); }
	uint8_t c[SSDV_PKT]; memcpy(c, pkt, SSDV_PKT); ssdv_check(c);
}

// ---- IL2P and FX.25 blocks, as the bit readers hand them over ----
static void fz_il2p(void)
{
	static const uint8_t ui[] = { 0x82, 0xA0, 0x98, 0x94, 0xA4, 0xA8, 0x60, 0x8A, 0x82, 0x6E, 0x94, 0xA4, 0xA6, 0x73, 0x03, 0xF0, '!', '3', '6', '3', '6', '.', '0', '0', 'N', '/', '0', '0', '6', '1', '2', '.', '0', '0', 'W', '>' };
	uint8_t enc[IL2P_HDR_ALL + IL2P_RX_ENC + IL2P_CRC + 64], hdr[IL2P_HDR], frame[400];
	int n = il2p_encode(ui, (int)sizeof ui, enc, (int)sizeof enc);
	in_n = mutate(enc, n > 0 ? n : 0, (int)sizeof enc - 8);
	memcpy(enc, in, (size_t)in_n); memset(enc + in_n, (int)rnd(), sizeof enc - (size_t)in_n);
	if (il2p_header(enc, hdr) < 0 && rn(4)) return;
	int ps = il2p_payload_size(hdr), fixed = 0;
	if (ps < 0 || ps > IL2P_RX_ENC) return;
	il2p_decode(hdr, enc + IL2P_HDR_ALL, enc + IL2P_HDR_ALL + ps, frame, (int)sizeof frame, &fixed);
}
static void fz_fx25(void)
{
	uint8_t b[FX25_BLOCK + 8];
	for (int i = 0; i < FX25_BLOCK; i++) b[i] = (uint8_t)(rn(3) ? 0x7E : rnd());
	int tag = FX25_TAG_MIN + rn(FX25_TAG_MAX - FX25_TAG_MIN + 1);
	memcpy(in, b, FX25_BLOCK); in_n = FX25_BLOCK;
	fx25_decode_block(fx25_tag_check(tag), b, rn(FX25_BLOCK + 1));
	fx25_match_tag(((uint64_t)rnd() << 32) | rnd());
	uint8_t out[FX25_MAX_DATA]; fx25_stuff(in, rn(FX25_MAX_DATA + 40), out);
	char call[16]; ax25_get_addr(in + rn(200), call); ax25_addr_end(in, rn(FX25_BLOCK)); ax25_is_ui(in, rn(FX25_BLOCK));
	int ssid; char c2[10]; ax25_parse_call((const char *)in, rn(20), c2, &ssid);
}

// ---- D-STAR's D-PRS lines, Yaesu's and DMR's positions ----
static void fz_gpsx(void)
{
	static const char *const seeds[] = { "$$CRC6F1C,EA7JRS-9>API51,DSTAR*:!3636.00N/00612.00W>hello\r", "$GPRMC,092345.00,A,3636.0000,N,00612.0000,W,0.0,0.0,311226,,,A*6B\r",
		"$GNRMC,092345.00,A,3636.0000,N,00612.0000,W,0.0,0.0,311226,,,A*75" };
	const char *s = seeds[rn(3)];
	in_n = mutate((const uint8_t *)s, (int)strlen(s), 200); in[in_n] = 0;
	char t[96]; int32_t la, lo; const char *radio;
	dprs_check((const char *)in, in_n, t, 16 + rn(80));
	dprs_rmc((const char *)in, in_n, &la, &lo);
	char o[64]; dprs_make((const char *)in, o, 8 + rn(56));
	ysf_gps_decode(in, rn(24), &la, &lo, &radio);
	dmr_gps_lc_read(in, &la, &lo);
}

// ---- the GPS module's serial line ----
static void fz_nmea(void)
{
	static const char *const seeds[] = {
		"GNRMC,092345.000,A,3636.0000,N,00612.0000,W,0.52,84.40,311226,,,A", "GNGGA,092345.000,3636.0000,N,00612.0000,W,1,08,0.9,545.4,M,46.9,M,,",
		"GPGSV,3,1,11,03,03,111,00,04,15,270,00,06,01,010,00,13,06,292,00", "BDGSV,1,1,04,201,45,120,38,202,30,200,35,203,60,300,40,204,10,050,20",
		"GNGSA,A,3,04,05,09,12,24,25,29,31,,,,,1.8,1.0,1.5,1", "GPTXT,01,01,01,ANTENNA OPEN", "GPTXT,01,01,02,IC=AT6558-5N-32-1C510800",
		"GNZDA,092345.000,31,12,2026,00,00", "GNVTG,84.40,T,,M,0.52,N,0.96,K,A", "GNGLL,3636.0000,N,00612.0000,W,092345.000,A,A",
	};
	const char *s = seeds[rn(10)];
	in_n = mutate((const uint8_t *)s, (int)strlen(s), 160);
	for (int i = 0; i < in_n; i++) if (in[i] == '*' || in[i] == '\r' || in[i] == '\n' || !in[i]) in[i] = ',';
	uint8_t x = 0; for (int i = 0; i < in_n; i++) x ^= in[i];
	char line[200]; int n = snprintf(line, sizeof line, "$%.*s*%02X\r\n", in_n, (const char *)in, x);
	if (!rn(30)) for (int i = 0; i < n; i++) if (!rn(8)) line[i] = (char)rnd();	// and now and then, line noise
	for (int i = 0; i < n; i++) gps_byte(line[i]);
}

// ---- 406 MHz beacons and broadcast RDS ----
static void fz_misc(void)
{
	in_n = 18; for (int i = 0; i < 18; i++) in[i] = (uint8_t)rnd();
	uint8_t bits[144]; for (int i = 0; i < 144; i++) bits[i] = (in[i >> 3] >> (7 - (i & 7))) & 1;
	b406_msg_t m; int nb = rn(2) ? 144 : 112;
	b406_parse(bits, nb, &m); b406_valid(&m); b406_distress(&m);
	if (!rn(8)) { b406_inject(bits, nb); int k = b406_new(); if (k >= 0 && !rn(3)) b406_del(k); }
	uint16_t g[4]; for (int i = 0; i < 4; i++) g[i] = (uint16_t)rnd();
	if (rn(3)) g[1] = (uint16_t)((rn(16) << 12) | (rn(2) << 11) | (rnd() & 0x7FF));
	in_n = 8; memcpy(in, g, 8);
	rds_group((uint16_t)(rn(8) ? 15 : rn(16)), g[0], g[1], g[2], g[3]);
	(void)strlen(rds_name()); (void)strlen(rds_text()); (void)strlen(rds_call());
	uint32_t af[32]; rds_af(af, 1 + rn(32));
	char o[72]; rds_rtplus(rn(70), o, 1 + rn(70));
	for (int i = 0; i < 8; i++) { const rds_on_t *on = rds_on(i); if (on) (void)on; }
	int y, mo, d, h, mi, off; rds_ct(&y, &mo, &d, &h, &mi, &off); rds_on_traffic();
	if (!rn(500)) rds_reset();
}


// ---- the AX.25 / FX.25 / IL2P bit receiver: good frames with bits wrong, missing and added, and noise ----
static int ax_frames;
static void ax_cb(const uint8_t *f, int len, int kind, int fixed, void *ctx)
{
	(void)ctx; (void)fixed;
	if (len < 0 || len > AX25_MAX || kind < 0 || kind > 2) { fprintf(stderr, "AX.25 receiver: a frame of %d bytes, kind %d\n", len, kind); abort(); }
	aprs_pkt_t p; char t[600];
	aprs_parse(f, len, &p); ax25_to_tnc2(f, len, t, 40 + rn(560)); ax25_addr_end(f, len);
	ax_frames++;
}
static void fz_axrx(void)
{
	static ax25_rx_t rx; static ax25_fec_t fec; static int up;
	static uint8_t bits[AX25_MAX * 8 * 2 + 4096];
	if (!up || !rn(200)) { ax25_rx_init(&rx, rn(8) ? &fec : 0, ax_cb, 0); rx.nofix = (uint8_t)!rn(4); up = 1; }
	uint8_t f[AX25_MAX + 8]; int n = 0;
	ax25_put_addr(f + n, "APLJRT", 0, 0, 0); n += 7; ax25_put_addr(f + n, "EA7JRS", rn(16), 1, 0); n += 7;
	f[n++] = 0x03; f[n++] = 0xF0;
	const char *s = aprs_seeds[rn(NAPRS)]; int l = (int)strlen(s); memcpy(f + n, s, (size_t)l); n += l;
	if (!rn(6)) { int more = rn(AX25_MAX - n); for (int i = 0; i < more; i++) f[n++] = (uint8_t)rnd(); }	// up to the longest frame
	in_n = n > (int)sizeof in ? (int)sizeof in : n; memcpy(in, f, (size_t)in_n);
	int nb = ax25_tx_bits(f, n, rn(6), 2 + rn(30), bits, (int)sizeof bits);
	int wrong = rn(4) ? rn(6) : rn(200);
	for (int i = 0; i < wrong && nb; i++) bits[rn(nb)] ^= 1;
	int skip = rn(10) ? -1 : rn(nb ? nb : 1), soft = rn(2);
	for (int i = 0; i < nb; i++) {
		if (i == skip) { if (rn(2)) continue; ax25_rx_bit(&rx, (int)(rnd() & 1)); }	// a bit lost, or one too many
		if (soft) ax25_rx_bitq(&rx, bits[i], rn(256)); else ax25_rx_bit(&rx, bits[i]);
	}
	for (int k = rn(3) ? 0 : rn(3000); k > 0; k--) ax25_rx_bit(&rx, (int)(rnd() & 1));	// noise between frames
	if (!rn(5)) for (int k = 0; k < 400; k++) ax25_rx_bit2(&rx, (int)(rnd() & 1), (int)(rnd() & 1));
}

// ---- APRS as the radio lives it: the station list, messages and their acknowledgements, queries, the digipeater,
// the group watch, the KISS port, and time going by between one frame and the next ----
static void fz_state(void)
{
	static int up; static char me[12];
	if (!up) {
		aprs_init(); up = 1; aprs_my_call(me);
		aprs_cfg.digi = 1; aprs_cfg.queries = 1; aprs_cfg.eai = 1; strcpy(aprs_cfg.eai_code, "ABCD"); aprs_cfg.team_poll = 1; aprs_cfg.rng_km = 50;
		strcpy(aprs_cfg.team[0], "EA7ABC"); strcpy(aprs_cfg.team[1], "EA1XXX-9"); strcpy(aprs_cfg.grp[0], "REMER"); strcpy(aprs_cfg.bln[0], "BLN");
		aprs_cfg.pop_on = aprs_cfg.ring_on = aprs_cfg.list_on = 0xFFFF;
	}
	if (!rn(2000)) { aprs_cfg.digi = (uint8_t)rn(2); aprs_cfg.queries = (uint8_t)rn(2); aprs_cfg.fec = (uint8_t)rn(5); aprs_cfg.fmt = (uint8_t)rn(FMT_N); }
	static const char *const calls[] = { "EA7ABC", "EA1XXX", "EB7ZZZ", "N0CALL", "EA7JRS", "A", "EA7RKC", "ED7YAA", "WIDE1" };
	uint8_t f[400]; int n = 0, via = rn(5);
	char to[12]; snprintf(to, sizeof to, "%-9s", rn(3) ? me : rn(2) ? "REMER" : "BLN1");
	char info[200];
	switch (rn(8)) {
	case 0: snprintf(info, sizeof info, ":%s:%s{%d", to, rn(3) ? "hello" : rn(2) ? "EAI ABCD" : "?APRSP", rn(100000)); break;
	case 1: snprintf(info, sizeof info, ":%s:ack%d", to, rn(40)); break;
	case 2: snprintf(info, sizeof info, ":%s:rej%d", to, rn(40)); break;
	case 3: snprintf(info, sizeof info, ":%s:%s", to, rn(2) ? "?APRSD" : rn(2) ? "?APRST" : "?PING?"); break;
	case 4: snprintf(info, sizeof info, "%s", rn(2) ? "?APRS?" : "?IGATE?"); break;
	default: snprintf(info, sizeof info, "%s", aprs_seeds[rn(NAPRS)]); break;
	}
	ax25_put_addr(f + n, rn(4) ? "APLJRT" : "S6S6T0", 0, 0, 0); n += 7;
	ax25_put_addr(f + n, rn(12) ? calls[rn(9)] : me, rn(16), via == 0, 0); n += 7;
	for (int i = 0; i < via; i++) { ax25_put_addr(f + n, rn(3) == 0 ? me : rn(2) ? "WIDE1" : calls[rn(9)], rn(3), i == via - 1, !rn(3)); n += 7; }
	f[n++] = 0x03; f[n++] = 0xF0;
	int l = (int)strlen(info); memcpy(f + n, info, (size_t)l); n += l;
	in_n = rn(3) ? mutate(f, n, 400) : (memcpy(in, f, (size_t)n), n);
	switch (rn(12)) {
	case 0: { char t[700]; if (ax25_to_tnc2(in, in_n, t, sizeof t)) { if (rn(2)) aprs_heard_tnc2(t, rn(3)); else aprs_inject(t, rn(3)); } } break;
	case 1: aprs_kiss_in(rn(4) ? 0 : (int)(rnd() & 0xFF), in, in_n); break;
	case 2: { ais_msg_t m; memset(&m, 0, sizeof m); m.mmsi = rn(2) ? 970000000u + (uint32_t)rn(1000) : rnd(); m.type = (uint8_t)rn(28); m.has_pos = (uint8_t)rn(2); m.lat_e5 = 3600000 + rn(100000); m.lon_e5 = -600000 - rn(100000);
		m.has_name = (uint8_t)rn(2); memset(m.name, 'A' + rn(26), sizeof m.name - 1); m.sog_kn10 = (int16_t)rn(1023); m.cog10 = (int16_t)rn(3600); aprs_heard_ais(&m); aprs_ais_new(); } break;
	default: aprs_fsk_frame(in, in_n, rn(3), rn(2), 0); break;
	}
	char c[10]; int isnew, ty;
	aprs_new(); aprs_msg_new(); aprs_emerg_new(c); aprs_heard_last(c, &isnew); aprs_ring_new(); aprs_rng_event(c); aprs_va_event(c); aprs_heard_kind();
	if (nstations < 0 || nstations > NSTATIONS) { fprintf(stderr, "stations: %d\n", nstations); abort(); }
	if (nstations) { const char *r = aprs_raw_of(stations[rn(nstations)].call, &ty); if (r) (void)strlen(r); }
	if (!rn(40) && nstations) aprs_station_del(rn(nstations));
	if (!rn(60)) aprs_msg_send(calls[rn(9)], rn(2) ? "test message" : "a much longer text for a message that goes to the very end of what fits in one, yes");
	for (int k = rn(4); k > 0; k--) aprs_tick((uint32_t)(rn(8) ? rn(200) : rn(70000)));
}

static const struct { const char *name; void (*fn)(void); } readers[] = {
	{ "aprs", fz_aprs }, { "ais", fz_ais }, { "dsc", fz_dsc }, { "same", fz_same }, { "ssdv", fz_ssdv }, { "il2p", fz_il2p },
	{ "fx25", fz_fx25 }, { "dprs", fz_gpsx }, { "nmea", fz_nmea }, { "b406+rds", fz_misc }, { "ax25rx", fz_axrx },
	{ "aprs-live", fz_state },
};
int main(int argc, char **argv)
{
	long rounds = argc > 1 ? atol(argv[1]) : 20000;
	if (argc > 2) rs ^= (uint64_t)atol(argv[2]) * 0x9E3779B97F4A7C15ull;
	const char *only = argc > 3 ? argv[3] : 0;
	dsc_start(); b406_reset(); rds_reset(); ssdv_dec_reset();
	for (unsigned r = 0; r < sizeof readers / sizeof readers[0]; r++) {
		if (only && strcmp(only, readers[r].name)) continue;
		cur = readers[r].name;
		for (rounds_done = 0; rounds_done < rounds; rounds_done++) readers[r].fn();
		printf("ok   %s: %ld damaged inputs\n", cur, rounds);
	}
	return 0;
}
