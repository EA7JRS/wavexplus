// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: channels and zones, the VFO, scan, dual watch and the band scope (see radio.h)
// APRS changes (beacons and timers to aprs.c): Copyright (C) 2026 Manuel - EA7JRS
#include "radio.h"
#include "m17.h"
#include "dstar.h"
#include "t3.h"
#include "rf.h"
#include "iddb.h"
#include "flash.h"
#include "ui.h"
#include "mini.h"
#include "cal.h"
#include "b406.h"
#include "dsc.h"
#include "port.h"
#include "dlog.h"
#include "sinad.h"		// EA7JRS: the SINAD meter on the Debug log
#include "bandplan.h"
static int plan_ok(uint32_t hz, int kind, int automatic);	// EA7JRS: the band plan (below)
static int share_gps;		// EA7JRS: Settings > Share GPS (radio_set_share_gps, below)
#include "board.h"
#include "settings.h"
#include "chans.h"
#include "c7000.h"
#include "voice.h"
#include "fsk4.h"
#include "tetra/tetra_rx.h"
#include "xplus.h"
#include "adsp.h"
#include "p25tx.h"
#include "phy.h"
#include "nxdntx.h"
#include "hw.h"
#include "codec.h"
#include "analog.h"
#include "ysf.h"
#include "ysftx.h"
#include "wxtext.h"
#include "repeaters.h"
#include "crypt.h"
#include "aprs.h"
#include "dprs.h"
#include "afsk.h"
#include "afsk12.h"		// EA7JRS: afsk12_ocupado (the new 1200 decoder)
#include "fsk48.h"		// EA7JRS: APRS on FSK 4800 (the APRS LoRa+ trackers' FSK profile at 4.8 kbps)
#include "pocsag.h"
#include "same.h"
#include "ssdv.h"		// APRS+ (EA7JRS): SSDV images in FSK (tap 12)
#include "ssdvtx.h"		// APRS+ (EA7JRS): sending the image in flash back out
#include "sstv.h"
#include "tonefind.h"
#include "selcall.h"
#include "region.h"
#include "net.h"
#include "flex.h"
#include "gps.h"
#include "dmr_rules.h"
#include "dmr.h"
#include "nxdn.h"
#include "p25.h"
#include "p25p2r.h"

// ---- WaveX's own channels (zone 0) ----
#define W 1
#define NW 0
#define CH(n, hz, w) { n, hz, hz, 0, 0, 0, w, 0, 1, 1, 0, 0, 0, 0, 0, 0 }
static const chan_t builtin[] = {
	CH("2M CALL", 146520000, W), CH("70CM CALL", 446000000, W), CH("APRS", 144390000, W), CH("ISS VOICE", 145800000, W),
	CH("NOAA 1", 162550000, W), CH("NOAA 2", 162400000, W), CH("NOAA 3", 162475000, W), CH("NOAA 4", 162425000, W),
	CH("NOAA 5", 162450000, W), CH("NOAA 6", 162500000, W), CH("NOAA 7", 162525000, W),
	// (EA7JRS: the GMRS and MURS channels, 11-37 in WaveX, taken out of this fork: not amateur)
	CH("MARINE 16", 156800000, W), CH("AIR GUARD", 121500000, W),
};
#define NBUILTIN ((int)(sizeof builtin / sizeof builtin[0]))

// ---- the codeplug: channels and zones as the stock firmware left them in the data flash ----
static chan_t cp_ch[MAX_CH];
static int cp_n;
static struct { char name[17]; uint8_t n; uint8_t ch[64]; } cp_zone[MAX_ZONES - 1];
static int cp_zones;

static uint32_t bcd10(uint32_t w)	// 8 BCD digits of 10 Hz -> Hz
{
	uint32_t v = 0;
	for (int i = 7; i >= 0; i--) {
		uint32_t d = (w >> (i * 4)) & 15;
		if (d > 9) return 0;
		v = v * 10 + d;
	}
	return v * 10;
}
static uint16_t tone_bcd(uint16_t w)	// CTCSS 4 BCD digits of 0.1 Hz; DCS bit 15 + three octal digits (BCD)
{
	if (w == 0xFFFF || w == 0) return 0;
	if (w & 0x8000) {
		uint16_t a = (w >> 8) & 15, b = (w >> 4) & 15, c = w & 15;
		if (a > 7 || b > 7 || c > 7) return 0;
		return (uint16_t)(0x8000 | (a << 6 | b << 3 | c));
	}
	uint16_t v = 0;
	for (int i = 3; i >= 0; i--) { uint16_t d = (w >> (i * 4)) & 15; if (d > 9) return 0; v = (uint16_t)(v * 10 + d); }
	return v;
}
static void text(char *dst, const uint8_t *src, int n)
{
	int i = 0;
	for (; i < n && src[i] && src[i] != 0xFF; i++) dst[i] = (char)(src[i] >= 32 && src[i] < 127 ? src[i] : '?');
	dst[i] = 0;
}
static uint32_t page_of(uint8_t block)	// the 4 KB page holding a logical block, 0 if none
{
	for (uint32_t p = 0x1000; p < 0xC9000; p += 0x1000) {
		uint8_t b = 0;
		if (!flash_read(p + 0xFFF, &b, 1)) return 0;
		if (b == block) return p;
	}
	return 0;
}
static void codeplug_read(void)
{
	static uint8_t buf[256];
	uint32_t p = page_of(0x12);
	if (!p || !flash_read(p, buf, 2)) return;
	int n = buf[0] | buf[1] << 8;
	if (n > MAX_CH) n = MAX_CH;
	for (int i = 0; i < n; i++) {
		uint8_t r[48];
		if (!flash_read(p + 0x10 + 48u * (uint32_t)i, r, 48)) break;
		chan_t *c = &cp_ch[cp_n];
		uint32_t rx = r[0x10] | r[0x11] << 8 | (uint32_t)r[0x12] << 16 | (uint32_t)r[0x13] << 24;
		uint32_t tx = r[0x14] | r[0x15] << 8 | (uint32_t)r[0x16] << 16 | (uint32_t)r[0x17] << 24;
		c->rx = bcd10(rx); c->tx = bcd10(tx);
		if (c->rx < 16000000 || c->rx > 1300000000) { c->rx = 0; }
		text(c->name, r, 16);
		c->digital = (r[0x18] >> 4) & 1;
		c->wide = r[0x19] >> 7;
		c->cc = r[0x1D] & 15; c->ts = (r[0x1D] >> 4) & 1 ? 2 : 1;
		c->rx_tone = tone_bcd((uint16_t)(r[0x21] | r[0x22] << 8));
		c->tx_tone = tone_bcd((uint16_t)(r[0x23] | r[0x24] << 8));
		cp_n++;		// kept even when empty so zone numbers line up
	}
	// each channel's TX contact (block 0x42: byte 1 = contact number) -> the contact's ID and type (block 0x44)
	uint32_t pc = page_of(0x42), pk = page_of(0x44);
	for (int i = 0; pc && pk && i < cp_n; i++) {
		uint8_t two[2], rec[24];
		if (!flash_read(pc + 2u * (uint32_t)i, two, 2) || !two[1]) continue;
		if (!flash_read(pk + 24u * (uint32_t)(two[1] - 1), rec, 24)) continue;
		cp_ch[i].tg = rec[0x13] | rec[0x14] << 8 | (uint32_t)rec[0x15] << 16;
		cp_ch[i].group = rec[0x16] != 3;
	}
	// your radio ID (block 0x67: count, then 16-byte records, ID first) when none is set yet
	uint32_t pid = page_of(0x67);
	uint8_t idr[19];
	if (pid && !saved.dmr_id && flash_read(pid, idr, 19) && idr[0] && idr[0] != 0xFF) {
		uint32_t id = idr[16] | idr[17] << 8 | (uint32_t)idr[18] << 16;
		if (id >= 1000000 && id < 0xFFFFFF) saved.dmr_id = id;	// real IDs have 7 digits (not the demo's)
	}
	p = page_of(0x5C);
	if (!p || !flash_read(p, buf, 1)) return;
	int nz = buf[0];
	if (nz > MAX_ZONES - 1) nz = MAX_ZONES - 1;
	for (int z = 0; z < nz; z++) {
		uint8_t r[145];
		if (!flash_read(p + 0x10 + 145u * (uint32_t)z, r, 145)) break;
		text(cp_zone[cp_zones].name, r, 16);
		int k = 0, cnt = r[16] > 64 ? 64 : r[16];
		for (int i = 0; i < cnt; i++) {
			int ch = r[17 + 2 * i] | r[18 + 2 * i] << 8;
			if (ch >= 1 && ch <= cp_n && cp_ch[ch - 1].rx) cp_zone[cp_zones].ch[k++] = (uint8_t)(ch - 1);
		}
		cp_zone[cp_zones].n = (uint8_t)k;
		if (k) cp_zones++;
	}
}

int codeplug_found(void) { return cp_zones; }
// Zone 1: your own memories (saved.mem), compacted into this list when it changes
static chan_t mem_ch[NMEM];
static uint8_t mem_slot[NMEM];
static int mem_n;
static void mem_build(void)
{
	mem_n = 0;
	for (int i = 0; i < NMEM; i++) {
		const mem_t *m = &saved.mem[i];
		if (!m->used) continue;
		chan_t *c = &mem_ch[mem_n];
		memset(c, 0, sizeof *c);		// 1.1.3: the newer fields (power, squelch, AM, receive list) at the radio's settings
		memcpy(c->name, m->name, 12); c->name[12] = 0;
		c->rx = m->rx; c->tx = m->tx; c->rx_tone = m->rx_tone; c->tx_tone = m->tx_tone;
		c->wide = m->wide; c->digital = 0; c->cc = 1; c->ts = 1; c->tg = 0; c->group = 1;
		c->skip = (m->used & 2) != 0;		// 1.3: left out of scans (bit 1 of the slot's "used")
		mem_slot[mem_n++] = (uint8_t)i;
	}
}
static const chan_t empty_mem = { "(empty)", 146520000, 146520000, 0, 0, 0, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0 };
// Zone 2: the repeaters, nearest first once GPS has a fix. From the website's list in the data flash (FLASH_RPT: "WXRP",
// count, record size 32; records: rx, tx (u32 Hz), tone (u16, CTCSS 0.1 Hz or DCS 0x8000|octal), lat, lon (i32, 1e-5 deg),
// name 13, wide) when there is one, else the built-in list (empty in the public build). The NRPT nearest are kept here.
// EA7JRS: record size 48 as well: a channel record as your own channels' (chans.h: name 14, rx, tx, receive and transmit
// tones, flags, the mode (FM, DMR, NXDN, P25, YSF, M17, D-STAR), DMR color code, timeslot and talk group), then lat, lon
// (i32, 1e-5 deg). A DMR, D-STAR or C4FM repeater then opens in its mode, with its own tones each way.
// 1.2: 250 of them (32 before: a user who loaded his 300 nearest saw 32), kept as list positions and distances; a
// channel is read from the list when it's asked for, into a small ring of copies
#define NRPT 250
static uint16_t rnear_i[NRPT];
static uint16_t rnear_km10[NRPT];
static rpt_t rnear_c[8];			// the last few channels asked for (zone_chan's pointers stay good for 7 more calls)
static uint16_t rnear_ci[8];
static uint8_t rnear_cn;
static int rpt_get(int i, rpt_t *o);
static const chan_t *rnear_chan(int k)	// the k-th nearest
{
	uint16_t li = rnear_i[k];
	for (int j = 0; j < 8; j++) if (rnear_ci[j] == li + 1u) return &rnear_c[j].c;
	int j = rnear_cn++ & 7;
	if (!rpt_get(li, &rnear_c[j])) { rnear_ci[j] = 0; return NULL; }
	rnear_ci[j] = (uint16_t)(li + 1u);
	return &rnear_c[j].c;
}
static int rnear_n, rdb_n = -1, rdb_size = 32;
static int32_t isq(int64_t v) { int64_t r = 0, b = (int64_t)1 << 52;	/* (was 1 << 40: right only up to 2097 km, every repeater past that read 2097) */ while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (int32_t)r; }
int radio_repeaters_web(void)		// repeaters loaded from the website (0: WaveX's own list)
{
	if (rdb_n < 0) {
		uint8_t h[12]; rdb_n = 0;
		if (flash_read(FLASH_RPT, h, sizeof h) && !memcmp(h, "WXRP", 4) && (h[8] == 32 || h[8] == 48)) {
			uint32_t n = (uint32_t)(h[4] | h[5] << 8 | h[6] << 16);
			rdb_size = h[8];
			if (n <= (FLASH_RPT_END - FLASH_RPT - 4096u) / (uint32_t)rdb_size) rdb_n = (int)n;
		}
	}
	return rdb_n;
}
int radio_repeaters_rec(void) { radio_repeaters_web(); return rdb_size; }	// EA7JRS: the list's record size, 32 or 48 (the PC's read-back)
void radio_repeaters_reload(void) { rdb_n = -1; radio_sort_repeaters(saved.last_lat != 0x7FFFFFFF ? saved.last_lat : 0, saved.last_lon != 0x7FFFFFFF ? saved.last_lon : 0); }
// EA7JRS: the FM channel width the band plan sets at this frequency. Repeater lists rarely carry the bandwidth (the
// installer DB defaults to wide), so narrow it where the plan allows narrow FM but not wide (the 12.5 kHz segments,
// e.g. 2 m / 70 cm in Region 1). Never widens: a record that already says narrow stays narrow. Unknown region: no change.
static void rpt_bw_fix(chan_t *c)
{
	const char *w = 0;
	int rg = radio_region();
	if (c->rx >= 16000000 && !bandplan_ok(rg, c->rx, BP_FM, 1, 0, &w) && bandplan_ok(rg, c->rx, BP_FM, 0, 0, &w)) c->wide = 0;
}
static int rpt_get(int i, rpt_t *o)
{
	if (rdb_n > 0 && rdb_size == 48) {			// EA7JRS: a channel record and the position
		uint8_t r[48];
		if (!flash_read(FLASH_RPT + 4096u + 48u * (uint32_t)i, r, sizeof r)) return 0;
		memset(o, 0, sizeof *o);
		chans_decode(r, &o->c); o->c.skip = 0;
		memcpy(&o->lat_e5, r + 40, 4); memcpy(&o->lon_e5, r + 44, 4);
		return o->c.rx >= 16000000;
	}
	if (rdb_n > 0) {
		uint8_t r[32];
		if (!flash_read(FLASH_RPT + 4096u + 32u * (uint32_t)i, r, sizeof r)) return 0;
		memset(o, 0, sizeof *o);
		memcpy(&o->c.rx, r, 4); memcpy(&o->c.tx, r + 4, 4); memcpy(&o->c.rx_tone, r + 8, 2); o->c.tx_tone = o->c.rx_tone;
		memcpy(&o->lat_e5, r + 10, 4); memcpy(&o->lon_e5, r + 14, 4);
		memcpy(o->c.name, r + 18, 13); o->c.name[13] = 0; o->c.wide = r[31] & 1; o->c.cc = 1; o->c.ts = 1; o->c.group = 1; o->c.tg = 0;
		rpt_bw_fix(&o->c);		// EA7JRS: set the width from the band plan (the DB defaults to wide)
		return o->c.rx >= 16000000;
	}
	if (i >= nrpt) return 0;
	*o = rpt[i]; return 1;
}
void radio_sort_repeaters(int32_t lat_e5, int32_t lon_e5)
{
	int n = radio_repeaters_web() > 0 ? rdb_n : nrpt;
	// longitude shrinks by cos(latitude): (1 - lat^2 / 2) in radians is close enough for a distance list
	int64_t la = lat_e5 < 0 ? -lat_e5 : lat_e5; int64_t c1000 = 1000 - la * la / 1000 * 1745 / 1000 * 1745 / 1000 / 2 / 100000000;
	if (c1000 < 50) c1000 = 50;
	rnear_n = 0;
	memset(rnear_ci, 0, sizeof rnear_ci);	// (the list may have changed)
	rpt_t r;
	for (int i = 0; i < n; i++) {
		if (!rpt_get(i, &r)) continue;
		int64_t dy = (int64_t)(r.lat_e5 - lat_e5) * 1112 / 1000, dx = (int64_t)(r.lon_e5 - lon_e5) * 1112 / 1000 * c1000 / 1000;
		if (dx > 50000000) dx = 50000000; else if (dx < -50000000) dx = -50000000;	// (metres: a damaged list can say any position; no overflow)
		if (dy > 50000000) dy = 50000000; else if (dy < -50000000) dy = -50000000;
		int64_t km10 = isq(dx * dx + dy * dy) / 100; if (km10 > 65535) km10 = 65535;
		if (!lat_e5 && !lon_e5) { if (rnear_n >= NRPT) break; rnear_i[rnear_n] = (uint16_t)i; rnear_km10[rnear_n++] = 0; continue; }	// no position: in list order
		int k = rnear_n < NRPT ? rnear_n : NRPT - 1;
		if (rnear_n == NRPT && km10 >= rnear_km10[NRPT - 1]) continue;
		while (k > 0 && rnear_km10[k - 1] > km10) { rnear_i[k] = rnear_i[k - 1]; rnear_km10[k] = rnear_km10[k - 1]; k--; }
		rnear_i[k] = (uint16_t)i; rnear_km10[k] = (uint16_t)km10;
		if (rnear_n < NRPT) rnear_n++;
	}
}
int radio_repeater_km10(int i) { return i < rnear_n ? rnear_km10[i] : 0; }
#ifdef WAVEX_MINE
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"	// (its rows leave the 1.1.3 fields at 0)
#include "mine.h"			// a personal build: your own list as the last zone
#pragma GCC diagnostic pop
// 1.3: at the first start the list becomes a zone of your own (to edit, reorder and delete like any other, on the
// radio and on the PC); from then on (saved.x[139]) the built-in copy is not shown
#define MINE_DONE 0xA7
#define NZMINE (saved.x[139] == MINE_DONE ? 0 : 1)
#else
#define NZMINE 0
#endif
// zones: 0 WaveX, 1 Memories, 2 Repeaters, then your channel zones (chans.c), the codeplug's zones, a personal list
#define ZC (3 + chans_zones())			// the first codeplug zone
// 1.1.3: Settings > Old radio zones = Hide leaves the codeplug's zones out of the list (they stay read)
static int cp_hide;
#define CPZ (cp_hide ? 0 : cp_zones)
int zone_count(void) { return ZC + CPZ + NZMINE; }
int zone_is_mine(int z) { return z >= 3 && z < ZC; }	// one of your channel zones (editable on the radio)
int zone_mine_index(int z) { return z - 3; }
int zone_is_codeplug(int z) { return z >= ZC && z < ZC + CPZ; }	// 1.1.3: a zone the old firmware left
const char *zone_name(int z)
{
#ifdef WAVEX_MINE
	if (z == ZC + CPZ) return MINE_ZONE;
#endif
	if (z >= 3 && z < ZC) return chans_zone_name(z - 3);
	return z == 0 ? "WaveX" : z == 1 ? "Memories" : z == 2 ? "Repeaters" : z - ZC < CPZ ? cp_zone[z - ZC].name : "";
}
int zone_len(int z) {
#ifdef WAVEX_MINE
	if (z == ZC + CPZ) return NMINE;
#endif
	if (z >= 3 && z < ZC) return chans_zone_len(z - 3);
	return z == 0 ? NBUILTIN : z == 1 ? mem_n : z == 2 ? rnear_n : z - ZC < CPZ ? cp_zone[z - ZC].n : 0; }
const chan_t *zone_chan(int z, int i)
{
	if (z == 0) return &builtin[i];
	if (z == 1) return mem_n ? &mem_ch[i % mem_n] : &empty_mem;
	if (z == 2) { const chan_t *c = rnear_n ? rnear_chan(i % rnear_n) : NULL; return c ? c : &empty_mem; }
	if (z >= 3 && z < ZC) return chans_get(z - 3, i);
#ifdef WAVEX_MINE
	if (z == ZC + CPZ) return &mine[i % NMINE];
#endif
	if (z - ZC >= CPZ || i >= cp_zone[z - ZC].n) return &empty_mem;
	return &cp_ch[cp_zone[z - ZC].ch[i]];
}

// ---- what the radio is on ----
static int vfo, zone, idx, mon, hold, scanning, dual;
// ---- 1.3: channel mode. Zones ticked in the ZONES app (key 0) are "in channel mode": Up / Down and the knob go on
// from the last channel of one into the first of the next (and back), and Settings > Scan > My zones scans just
// these. A zone of yours keeps its tick in the channel store (the zone entry's flags, chans.c), so it stays with the
// zone; the others in saved.x[26..27]: bit 0 WaveX, 1 Memories, 2 Repeaters, 3.. the old radio's zones, 15 a personal
// list. With no zone ticked everything is as before: Up / Down go round one zone ----
static int zone0_hidden;		// (Settings can hide the WaveX zone: then it is in no ring) (EA7JRS: zero-init, .data is full)
#define zone0_shown (!zone0_hidden)
static int zbit(int z)
{
	if (z < 3) return z;
	if (z >= ZC && z - ZC < CPZ) return 3 + (z - ZC) < 15 ? 3 + (z - ZC) : -1;
	return z == ZC + CPZ ? 15 : -1;
}
int radio_zone_ch(int z)
{
	if (z < 0 || z >= zone_count()) return 0;
	if (z >= 3 && z < ZC) return chans_zone_flags(z - 3) & 1;
	int b = zbit(z);
	return b >= 0 && (((unsigned)saved.x[26] | (unsigned)saved.x[27] << 8) >> b & 1);
}
int radio_zone_ch_set(int z, int on)	// 1 done; 0 the memory chip didn't take it
{
	if (z < 0 || z >= zone_count()) return 0;
	if (z >= 3 && z < ZC) return chans_zone_set_flags(z - 3, (chans_zone_flags(z - 3) & ~1) | (on ? 1 : 0));
	int b = zbit(z);
	if (b < 0) return 0;
	unsigned m = (unsigned)saved.x[26] | (unsigned)saved.x[27] << 8;
	m = on ? m | 1u << b : m & ~(1u << b);
	saved.x[26] = (uint8_t)m; saved.x[27] = (uint8_t)(m >> 8); settings_dirty();
	return 1;
}
static int ch_ring(int z) { return zone_len(z) > 0 && (z != 0 || zone0_shown) && radio_zone_ch(z); }	// ticked, shown, with channels
int radio_zone_ch_count(void) { int n = 0; for (int z = 0; z < zone_count(); z++) n += ch_ring(z); return n; }
static int ring_next(int z, int dir)	// the next zone of the ring that way (z itself when it is the only one)
{
	int zc = zone_count(), k = z;
	for (int i = 0; i < zc; i++) { k = dir > 0 ? (k + 1) % zc : (k + zc - 1) % zc; if (ch_ring(k)) return k; }
	return z;
}
static uint32_t vfo_hz = 146520000, step_hz = 12500;
static uint8_t vfo_wide = 1;
static uint16_t vfo_tone, vfo_rtone;	// 1.2.1: what the VFO sends, and what it listens for (one value did both)
static int32_t vfo_offset;
static int vfo_dmr, vfo_cc = 1, vfo_ts = 1;
static uint32_t vfo_tg = 91;
uint32_t radio_dmr_id(void) { return saved.dmr_id; }
static int power, roger, busylock, txing, bursting;
static int sq_now(void), power_now(void);	// 1.1.3: the channel's own squelch / power, else the radio's
static uint32_t tot_s, tx_ms;
static const char *why = "";
// P25 transmit: the NAC and talk group the radio sends (Settings' spare bytes keep them), and the state
static uint16_t p25_tx_nac = 0x293, p25_tx_tg = 1;
static int p25_tx;			// 0 off, 1 talking, 2 PTT released: the last frames and the terminator still going
static int p25_rekeys;			// test4: times this over was keyed up again after the physical layer stalled
static int ptt_again;			// test4: PTT pressed again while an over was ending
static int nx_tx;			// NXDN, the same
static int on_b;			// dual watch: side B on the receiver right now (EA7JRS: its whole state, A kept in sa)
static uint8_t no_tune;			// EA7JRS: the other side being set up: tune() and remember() wait
static uint32_t dual_ms;
static uint32_t mar_rxo, mar_low_hz, tri_hz;	// EA7JRS (marine channels): the receive-only one tuned, the one held at 1 W, the second frequency watched
static int tonefind_on;			// the Tone app is listening for a CTCSS tone or DCS code on the flat audio (tap 11)
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): 5-tone SELCALL receive on the flat audio (tap 17), decoded in software
static int selcall_on; static uint8_t sc_std; static selcall_rx_t sc_rx; static char sc_last[SELCALL_MAXLEN + 1]; static uint32_t sc_seq;
static void selcall_samples(const int16_t *b, int n) { if (selcall_rx_samples(&sc_rx, b, n)) { strncpy(sc_last, sc_rx.out, SELCALL_MAXLEN); sc_last[SELCALL_MAXLEN] = 0; sc_seq++; } }
const char *radio_selcall_last(void) { return sc_last; }
uint32_t radio_selcall_seq(void) { return sc_seq; }
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS), TETRA phase 1: Radio check's Wide tap page -- the tap at 32 kHz
// (c7_wide, rf_wide_tap, tap 16), only counted: samples a second, halves lost, level, and how much of it is above
// about 3 kHz (where the 8 kHz tap has nothing). Nothing is decoded and nothing is played
static int wtap_on;
radio_wtap_t radio_wtap;
static tetra_rx_t *tr;			// (TETRA phase 2) the receiver, while the page runs
// EA7JRS (TETRA phase 4): the operator for an MCC/MNC where known (Spain, 214: the private, utility, railway and
// government networks that run TETRA/emcom, and the main brands; ITU Operational Bulletin). NULL: unknown, show country
#include "tetra/mcc_box.inc"	// EA7JRS: MCC -> country box, for "roaming by location"
// EA7JRS (TETRA phase 5): the MCC of the country where the radio is, from its GPS fix (or the typed / memory position).
// The smallest box that holds the point wins, so an enclave beats the country around it. 0: no position or no match.
int radio_tetra_here(uint16_t *mcc_out)
{
	int32_t la, lo; int best = -1; long barea = 0; unsigned i;
	if (!aprs_has_pos()) return 0;
	aprs_my_pos(&la, &lo);			// 1e-5 deg
	int lac = (int)(la / 1000), loc = (int)(lo / 1000);	// centidegrees
	for (i = 0; i < sizeof tet_box / sizeof tet_box[0]; i++) {
		if (loc < tet_box[i].w || loc > tet_box[i].e || lac < tet_box[i].s || lac > tet_box[i].n) continue;
		long a = (long)(tet_box[i].e - tet_box[i].w) * (tet_box[i].n - tet_box[i].s);
		if (best < 0 || a < barea) { best = (int)i; barea = a; }
	}
	if (best < 0) return 0;
	if (mcc_out) *mcc_out = tet_box[best].mcc;
	return 1;
}
const char *radio_tetra_operator(uint16_t mcc, uint16_t mnc)
{
	if (mcc != 214) return 0;
	switch (mnc) {
	case 1: case 6: case 24: case 37: return "Vodafone";
	case 3: case 9: case 704: return "Orange";
	case 5: case 7: case 38: return "Movistar";
	case 4: case 23: case 33: return "Yoigo";
	case 8: return "Euskaltel"; case 22: return "DIGI";
	case 16: case 17: return "R"; case 27: return "Truphone";
	case 51: case 705: return "ADIF (rail)";
	case 700: return "Iberdrola"; case 701: case 703: return "Endesa";
	case 702: return "Univ Malaga"; case 706: return "Gob. Vasco";
	case 707: return "Defensa"; case 708: return "Gen Valenc.";
	case 709: return "CTTI (Cat.)"; case 710: return "Port Valncia";
	default: return 0;
	}
}
static uint32_t tet_applied;	// (phase 4) network whose stored key is applied
extern const tetra_heard_t *radio_tetra_demo_groups; extern int radio_tetra_demo_n;	// sim demo (defined below)
static void tetra_open(uint32_t hz);
static int b406_on;			// EA7JRS: Distress beacons: 406 MHz beacons from the flat discriminator audio (tap 13)
static int dsc_on;			// EA7JRS: Marine DSC: channel 70 calls from the flat audio (tap 14)
static int pager_on;			// the Pager app is open: POCSAG from the flat discriminator audio (tap 10)
static int ssdv_baud;			// APRS+ (EA7JRS): the SSDV app is open: FSK images from the flat audio (tap 12), 4800 or 2400 Bd
static int aprs_fsk, aprs_off;	// (EA7JRS: aprs_off: APRS setup > Modem Off, no APRS heard or sent. HF 300 bd, receive only, was taken out)
static uint32_t fsk_hz;	// EA7JRS: Settings > APRS modem FSK 4800, its frequency (tap 15; radio_set_aprs_fsk)
static int text_on, text_tx, sms_tx;	// text_on 1: the Text app (raw audio), 2: in the background (Text alerts, normal FM audio)	// the Text app listening (WaveX texts), a text going out, a DMR text going out
static int ssdv_tx;			// EA7JRS: an SSDV image going out on the physical layer
int radio_sending_data(void) { return sms_tx || text_tx || ssdv_tx; }	// 1.5 (#76): a text, a reply or a position going out (no mic)
void radio_set_p25(uint16_t nac, uint16_t tg) { p25_tx_nac = nac & 0xFFF; p25_tx_tg = tg; }
uint16_t radio_p25_nac(void) { return p25_tx_nac; }
uint16_t radio_p25_tg(void) { return p25_tx_tg; }
int radio_p25_tx(void) { return p25_tx; }
static int changed = 1;
static void radio_roam_fm_reset(void);	// EA7JRS: analog roaming — forget the baseline after a hand pick

int radio_zone(void) { return zone; }
int radio_index(void) { return idx; }
int radio_is_vfo(void) { return vfo; }
uint32_t radio_step_hz(void) { return step_hz; }
int radio_wide(void) { return vfo ? vfo_wide : zone_chan(zone, idx)->wide; }
uint16_t radio_tone(void) { return vfo ? vfo_rtone : zone_chan(zone, idx)->rx_tone; }
uint16_t radio_tx_tone(void) { return vfo ? vfo_tone : zone_chan(zone, idx)->tx_tone; }
static uint8_t dg_over; static int32_t dg_over_at = -1;	// (EA7JRS, bug 46: a DG-ID typed on this channel; see radio_dgid_sent)
static void tune(void);
// Repeater helpers: reverse listens on the repeater's input and talks on its output; talkaround talks on the output
// frequency itself (direct, past the repeater). Both only on a channel or VFO with a split
static int rpt_mode;			// 0 normal, 1 reverse, 2 talkaround
static uint32_t ssb_step = 10;		// EA7JRS: the VFO's step in SSB (Settings > SSB step)
void radio_ssb_step(uint32_t hz) { ssb_step = hz ? hz : 10; }
static int vfo_ssb;			// the VFO receives SSB (Mode = SSB): receive only, the FD6818's baseband output
static int vfo_am;			// 1.3: the VFO receives AM wherever it is (Mode = AM): receive only
// EA7JRS: Mode CW: receives as SSB tuned 700 Hz below the dial (the carrier on the dial gives a 700 Hz note, read by
// the Morse decoder) and sends A1A, an unmodulated carrier keyed on and off (rf_cw_key); band plan kind BP_CW
static int vfo_cw;
static uint16_t cw_pitch = 700;	// (EA7JRS: Settings > CW pitch)
#define CW_PITCH cw_pitch
static int16_t cw_trim;		// EA7JRS: CW offset trim (Hz, signed): corrects the FD6818's fixed CW demod offset so the received tone really lands on the pitch
static uint32_t cw_lo(uint32_t rx) { return (uint32_t)((int32_t)rx - (int32_t)cw_pitch - cw_trim); }	// EA7JRS: the CW LO (so the tone = pitch)
int radio_cw(void) { return vfo && vfo_cw; }
// EA7JRS: the analog receive filters (Settings): SSB and AM 0 1.7, 1 2.5, 2 3.0 kHz; FM narrower 6.25 kHz. CW keeps 1.7
static uint8_t flt_ssb, flt_am, flt_fmn;
static uint8_t ssb_side_sel;		// 0 DSB/Auto, 1 USB (+bfo), 2 LSB (-bfo)
static int16_t ssb_bfo = 1500;		// EA7JRS: the USB/LSB carrier offset (Settings > SSB offset); 0 puts the carrier on the dial (field report ZP5DXS: LSB zero offset)
static int8_t dev_trim[4];		// % TX deviation trim: 0 D-STAR, 1 P25, 2 M17, 3 YSF
static int32_t ssb_pll_off(void) { return ssb_side_sel == 1 ? ssb_bfo : ssb_side_sel == 2 ? -ssb_bfo : 0; }
static int phy_dev(int base, int idx) { int p = idx >= 0 && idx < 4 ? dev_trim[idx] : 0; return base + base * p / 100; }
static void view(void);
void radio_set_ssb_side(int side) { ssb_side_sel = (uint8_t)(side >= 0 && side <= 2 ? side : 0); if (vfo && vfo_ssb && !vfo_cw) tune(); view(); }
int radio_ssb_side(void) { return ssb_side_sel; }
void radio_ssb_bfo(int hz) { ssb_bfo = (int16_t)(hz < 0 ? 0 : hz > 3000 ? 3000 : hz); if (vfo && vfo_ssb && !vfo_cw) tune(); }	// EA7JRS: adjustable SSB offset (0..3000 Hz)
void radio_set_ssb_agc(int fast) { rf_ssb_agc(fast); }
void radio_set_dev_trim(int mode, int pct) { if (mode < 0 || mode >= 4) return; dev_trim[mode] = (int8_t)(pct < -30 ? -30 : pct > 30 ? 30 : pct); }
int radio_dev_trim(int mode) { return mode >= 0 && mode < 4 ? dev_trim[mode] : 0; }
static uint8_t r_up;			// radio_init done (a Settings row applied at power-on comes before)
void radio_set_step(uint32_t hz) { int was = step_hz == 8333u; step_hz = hz; if (r_up && flt_am == 3 && was != (hz == 8333u)) tune(); }	// (EA7JRS: AM filter Auto follows the step)
// EA7JRS (Manuel, 2026-12-22): CW pitch 300..1000 Hz / 50; index 0 = 700 Hz default, the rest in order (matches adsp.c
// cw_k and ui.c v_cwpitch, and the xplus zero-init default rule).
static const uint16_t cw_pitch_tbl[15] = { 700, 300, 350, 400, 450, 500, 550, 600, 650, 750, 800, 850, 900, 950, 1000 };
uint16_t radio_cw_pitch_hz(int i) { return cw_pitch_tbl[i >= 0 && i < 15 ? i : 0]; }
void radio_cw_pitch(int i) { cw_pitch = radio_cw_pitch_hz(i); an_cw_pitch(cw_pitch); if (r_up && vfo && vfo_cw) tune(); }	// (EA7JRS: the decoder follows the pitch)
void radio_cw_trim(int hz) { cw_trim = (int16_t)(hz < -500 ? -500 : hz > 500 ? 500 : hz); if (r_up && vfo && vfo_cw) tune(); }	// EA7JRS: Settings > CW > CW offset
void radio_rx_filters(int ssb, int am, int fmn) { flt_ssb = (uint8_t)ssb; flt_am = (uint8_t)am; flt_fmn = (uint8_t)fmn; if (r_up) tune(); }
static uint32_t base_rx(void) { return vfo ? vfo_hz : zone_chan(zone, idx)->rx; }
static uint32_t base_tx(void) { return vfo ? (uint32_t)((int32_t)vfo_hz + vfo_offset) : zone_chan(zone, idx)->tx; }
static uint32_t rx_now(void) { uint32_t r = base_rx(), t = base_tx(); return rpt_mode == 1 && t && t != r ? t : r; }
uint32_t radio_tx_hz(void)
{
	uint32_t r = base_rx(), t = base_tx();
	if (t == r || !t || !rpt_mode) return t;
	return rpt_mode == 1 ? r : rx_now();
}
// EA7JRS: the active channel's RX/TX/tone for an APRS QSY beacon. *rx = 0 unless it's an FM voice channel (no QSY
// for DMR, AM, SSB or CW). Ignores reverse/talkaround: always the output as RX and the input as TX.
void radio_qsy_now(uint32_t *rx, uint32_t *tx, uint16_t *tone)
{
	int dig = vfo ? vfo_dmr : zone_chan(zone, idx)->digital;
	int am  = vfo ? vfo_am  : zone_chan(zone, idx)->am;
	if (dig || am || (vfo && (vfo_ssb || vfo_cw))) { *rx = 0; return; }
	*rx = base_rx(); *tx = base_tx(); *tone = radio_tx_tone();
}
void radio_repeater_mode(int m) { rpt_mode = m; tune(); changed = 1; }
int radio_repeater_mode_get(void) { return rpt_mode; }
int radio_has_split(void) { return base_tx() && base_rx() != base_tx(); }	// (tx 0: a receive-only channel)
static void view(void);
void radio_set_offset(int32_t hz) { vfo_offset = hz; view(); }
int radio_vfo_extras(void) { return (vfo_offset ? 1 : 0) | (vfo_tone || vfo_rtone ? 2 : 0); }	// 1.3: the VFO has an offset (1), a tone or code (2)
void radio_set_power(int p) { power = p; }
void radio_set_tot(uint32_t s) { tot_s = s; }
void radio_set_roger(int on) { roger = on; }
static uint8_t tburst_on;		// EA7JRS: send a 1750 Hz burst automatically at the start of each FM transmission (repeater access)
void radio_set_tburst(int on) { tburst_on = (uint8_t)(on != 0); }
static uint8_t roger_lvl;			// 1.5 (Discord): Settings > FM > Roger level: 0 High (full), 1 Mid, 2 Low
void radio_set_roger_level(int v) { roger_lvl = (uint8_t)(v % 3); }
static uint8_t dmr_replies = 1;			// 1.5 (#75): Settings > DMR & digital > DMR replies (On to start)
void radio_dmr_replies(int on) { dmr_replies = (uint8_t)(on != 0); }
void radio_set_busylock(int on) { busylock = on; }
const char *radio_tx_why(void) { return why; }
static volatile uint8_t rpt_fail;	// a repeater didn't answer the wake-up: ui.c plays the error sound once
int radio_rpt_fail_take(void) { int f = rpt_fail; rpt_fail = 0; return f; }
static volatile uint8_t rpt_ok;		// the repeater answered the wake-up: ui.c plays the short OK beep once
int radio_rpt_ok_take(void) { int f = rpt_ok; rpt_ok = 0; return f; }
uint32_t radio_tx_seconds(void) { return tx_ms / 1000; }
static void remember(void)	// what the radio is on, for the next power-on
{
	if (no_tune || on_b) return;	// (EA7JRS: the other side, not the one in use)
	saved.vfo = (uint8_t)vfo; saved.zone = (uint8_t)zone; saved.idx = (uint8_t)idx; saved.x[122] = (uint8_t)(idx >> 8); saved.vfo_hz = vfo_hz;
	settings_dirty();
}
int radio_monitoring(void) { return mon; }
int radio_scanning(void) { return scanning; }
int radio_dual_on(void) { return dual; }
int radio_changed(void) { int c = changed; changed = 0; return c; }

// EA7JRS (#66): with Roaming: Keep TG, the talk group, slot and call type in use on a repeater reached by roaming are
// the ones you brought (roam_keep); a channel picked by hand, or the VFO, ends it
static uint8_t roam_keep, roam_k_ts, roam_k_grp; static uint32_t roam_k_tg;
// EA7JRS (OE1PNN bug 29): a talk group picked in Contacts or typed in the Call app while on a DMR channel is called on
// the channel itself, until another channel or the VFO is chosen (it took the radio to the VFO before)
static uint32_t ch_over_tg;
static uint8_t ch_over_grp = 1, vfo_grp = 1;	// 1.6: the call type with it, and the DMR VFO's (GitHub bug 44: a private call)
void radio_chan_call(uint32_t id, int group)
{
	if (vfo) { vfo_tg = id; vfo_grp = (uint8_t)(group != 0); } else { ch_over_tg = id; ch_over_grp = (uint8_t)(group != 0); }
	view();
}
void radio_chan_tg(uint32_t tg) { radio_chan_call(tg, 1); }
int radio_chan_dmr(void) { return !vfo && zone_chan(zone, idx)->digital == 1; }
int radio_dmr_in_use(void) { return vfo ? vfo_dmr == 1 : zone_chan(zone, idx)->digital == 1; }
static uint32_t ch_tg(void) { if (vfo) return vfo_tg; return roam_keep ? roam_k_tg : ch_over_tg ? ch_over_tg : zone_chan(zone, idx)->tg; }
static int ch_ts(void) { if (vfo) return vfo_ts; return roam_keep ? roam_k_ts : zone_chan(zone, idx)->ts; }
static int ch_group(void) { if (vfo) return vfo_grp; return roam_keep ? roam_k_grp : ch_over_tg ? ch_over_grp : zone_chan(zone, idx)->group; }

// ---- EA7JRS (Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later): the two sides, A and B, each a whole radio
// state: the channel or VFO, and the VFO's frequency, mode, tones, offset, width, step, DMR colour code, slot and
// talk group, power and squelch. The side in use is the radio's own variables; the other one waits in sb. Before,
// only B's channel or frequency was kept (OE1PNN, bug 34: a setting changed on A showed on B too; CW came back as
// FM), and dual watch looked at B as FM without its tone (bug 25: a DMR B was never heard, and a DMR A was
// broken by every look at B). Dual watch now puts B's whole state on the receiver when B is heard (on_b, A kept in
// sa), so B's own decoder, tone and squelch work, and PTT can talk on B ----
typedef struct {
	uint32_t hz, tg, step, ssb_step, otg; int32_t offset;
	uint16_t idx, tone, rtone;
	int16_t dmr, cc, ts;
	uint8_t vfo, zone, wide, ssb, am, cw, rpt, power, sq, set;
} side_t;
static side_t sb, sa, sbuild;
static char sat_b_name[16];		// non-empty while VFO B holds a satellite's TX uplink
static void side_get(side_t *s)
{
	s->vfo = (uint8_t)vfo; s->zone = (uint8_t)zone; s->idx = (uint16_t)idx; s->hz = vfo_hz; s->step = step_hz; s->ssb_step = ssb_step;
	s->wide = vfo_wide; s->tone = vfo_tone; s->rtone = vfo_rtone; s->offset = vfo_offset; s->dmr = (int16_t)vfo_dmr; s->cc = (int16_t)vfo_cc;
	s->ts = (int16_t)vfo_ts; s->tg = vfo_tg; s->ssb = (uint8_t)vfo_ssb; s->am = (uint8_t)vfo_am; s->cw = (uint8_t)vfo_cw; s->rpt = (uint8_t)rpt_mode;
	s->power = (uint8_t)power; s->sq = rv.sq; s->otg = ch_over_tg; s->set = 1;
}
static void side_put(const side_t *s)
{
	vfo = s->vfo; zone = s->zone; idx = s->idx; vfo_hz = s->hz; step_hz = s->step; ssb_step = s->ssb_step;
	vfo_wide = s->wide; vfo_tone = s->tone; vfo_rtone = s->rtone; vfo_offset = s->offset; vfo_dmr = s->dmr; vfo_cc = s->cc;
	vfo_ts = s->ts; vfo_tg = s->tg; vfo_ssb = s->ssb; vfo_am = s->am; vfo_cw = s->cw; rpt_mode = s->rpt;
	power = s->power; rv.sq = s->sq; roam_keep = 0; ch_over_tg = s->otg;
	if (!vfo && (zone >= zone_count() || idx >= zone_len(zone))) { zone = 0; idx = 0; }	// (a zone or channel that has gone)
}
// what a side is (for the home card and dual watch's look): its receive frequency, mode as rv.mode, receive tone,
// width, AM, DMR colour code, slot and talk group, and its name
static const chan_t *side_ch(const side_t *s) { return s->vfo ? 0 : zone_chan(s->zone, s->idx); }
static uint32_t side_rx(const side_t *s) { const chan_t *c = side_ch(s); return c ? c->rx : s->hz; }
static int side_mode(const side_t *s)
{
	const chan_t *c = side_ch(s); int d = c ? c->digital : s->dmr, m;
	if (c) { m = d == 2 ? 3 : d == 3 ? 2 : d >= 4 ? d : d ? 1 : 0; if (!d && c->am == 2) m = 9; }
	else m = s->cw ? 11 : s->ssb ? 9 : d == 2 ? 3 : d == 3 ? 2 : d >= 4 ? d : d ? 1 : 0;
	if (m == 5) m = 0;
	if (rf_is_air(side_rx(s))) m = 10;
	else if (!m && (c ? c->am == 1 : s->am)) m = 10;
	return m;
}
static int side_sq(const side_t *s) { const chan_t *c = side_ch(s); return c && c->sq ? c->sq - 1 : s->sq; }
static int side_digital(const side_t *s) { int m = side_mode(s); return m >= 1 && m <= 8 && m != 5; }
static uint16_t side_rtone(const side_t *s) { const chan_t *c = side_ch(s); return c ? c->rx_tone : s->rtone; }
static void side_view(const side_t *s)
{
	const chan_t *c = side_ch(s);
	strcpy(rv.b_name, c ? (c->name[0] ? c->name : "CHANNEL") : sat_b_name[0] ? sat_b_name : "VFO");
	rv.b_hz = side_rx(s); rv.b_mode = (uint8_t)side_mode(s); rv.b_tone = sat_b_name[0] ? s->tone : side_rtone(s);
	rv.b_cc = (uint8_t)(c ? c->cc : s->cc); rv.b_ts = (uint8_t)(c ? c->ts : s->ts); rv.b_tg = c ? c->tg : s->tg;
	rv.b_ch = c ? (uint16_t)(s->idx + 1) : 0;
}
// The other side set up by the home screen (ui.c): begin puts it on the radio's variables (nothing tuned, nothing
// remembered), the Settings rows and channel choice are applied to it, end keeps it and brings the side in use back
void radio_side_build(int begin)
{
	if (begin) { side_get(&sbuild); if (sb.set) side_put(&sb); no_tune = 1; return; }
	side_get(&sb); side_put(&sbuild); no_tune = 0; view();
}
static uint8_t b_peek, b_heard, dual_tx_b;
static int nav_hz(uint32_t hz) { return hz >= 108000000u && hz < 118000000u; }	// EA7JRS: VOR / ILS
static uint32_t b_hold, b_dry;	// (b_hold: Settings > Dual hold, applied at power-on)
void radio_dual_hold(uint32_t ms) { b_hold = ms; }	// how long B stays after it goes quiet
void radio_dual_tx(int heard) { dual_tx_b = (uint8_t)(heard != 0); }	// PTT: 0 side A, 1 the side on the receiver
int radio_on_b(void) { return on_b; }
static void b_back(int retune)	// dual watch: side A on the receiver again
{
	b_peek = 0;
	if (!on_b) return;
	on_b = 0; side_put(&sa);
	if (retune) tune();
	view();
}
void radio_b_back(void) { if (on_b || b_peek) { int p = b_peek; b_back(1); if (p) tune(); } }	// a key pressed: A again
void radio_sat_clear(void) { sat_b_name[0] = 0; }
void radio_side_swap(void)	// * on the home screen: the other side is the one in use now
{
	sat_b_name[0] = 0; tri_hz = 0;
	if (on_b) { on_b = 0; b_peek = 0; sb = sa; }	// B on the receiver already: it stays, A is the other now
	else { b_peek = 0; side_t t; side_get(&t); if (sb.set) side_put(&sb); sb = t; }
	tune(); remember(); view();
}
int radio_side_other(int *v, int *z, int *i, uint32_t *hz)	// the other side's channel or VFO (0: none set up yet)
{
	const side_t *s = on_b ? &sa : &sb;
	if (!s->set) return 0;
	*v = s->vfo; *z = s->zone; *i = s->idx; *hz = s->hz;
	return 1;
}
static void view(void)		// the home card
{
	if (vfo) {
		strcpy(rv.name, "VFO");
		rv.hz = rx_now(); rv.ch = 0; rv.mode = vfo_cw ? 11 : vfo_ssb ? 9 : vfo_dmr == 2 ? 3 : vfo_dmr == 3 ? 2 : vfo_dmr >= 4 ? vfo_dmr : vfo_dmr ? 1 : 0;	// 7 M17, 8 D-STAR, 9 SSB
		rv.ts = (uint8_t)vfo_ts; rv.cc = (uint8_t)vfo_cc; rv.tg = vfo_tg;
	} else {
		const chan_t *c = zone_chan(zone, idx);
		strcpy(rv.name, c->name[0] ? c->name : "CHANNEL");
		// 1.1.3: the channel's own mode on the card, as the VFO's (record 1 DMR, 2 NXDN, 3 P25, 4+ as named): every
		// digital channel showed "DMR", so YSF and D-STAR channels looked as if they had been imported wrong (#21, #71)
		int d = c->digital;
		rv.hz = rx_now(); rv.ch = (uint16_t)(idx + 1); rv.mode = (uint8_t)(d == 2 ? 3 : d == 3 ? 2 : d >= 4 ? d : d ? 1 : 0);
		if (!d && c->am == 2) rv.mode = 9;	// 1.1.3: an SSB channel
		rv.ts = (uint8_t)ch_ts(); rv.cc = c->cc; rv.tg = ch_tg();
	}
	if (rv.mode == 5) rv.mode = 0;		// (EA7JRS: dPMR taken out: FM)
	if (rf_is_air(rv.hz)) rv.mode = 10;	// 1.4: the air band is AM in any mode: the card shows it so (not a digital mode's lines)
	rv.tone = radio_tone();
	rv.tx_hz = radio_tx_hz();
	rv.wide = (uint8_t)radio_wide();
	rv.am = (uint8_t)(rf_is_am(rv.hz) || (vfo ? vfo_am : zone_chan(zone, idx)->am == 1));	// 1.1.3: or a channel set to AM; 1.3: or the VFO
	rv.scan = (uint8_t)scanning; rv.dual = (uint8_t)(dual ? on_b ? 2 : 1 : 0);	// (EA7JRS: 2 while B is on the receiver)
	if (on_b) side_view(&sa); else if (sb.set) side_view(&sb);	// the side not on the receiver (EA7JRS)
	else { rv.b_hz = 0; rv.b_ch = 0; rv.b_name[0] = 0; rv.b_mode = 0; rv.b_tone = 0; rv.b_cc = 0; rv.b_ts = 0; rv.b_tg = 0; }	// EA7JRS: no VFO B set up -> clear its view so no stale app data lingers
	changed = 1;
}
static void tune_to(uint32_t hz, int wide, uint16_t tone)
{
	if (tone & 0x8000) rf_tune_tone(hz, wide, 0, (uint16_t)((tone & 0x1FF) | (tone & 0x4000 ? 0x8000 : 0)));
	else rf_tune_tone(hz, wide, tone, 0);
}
// 1.4 (GitHub uv32 #115): the air band (108-136 MHz) is AM only, the radio hears it as AM in any mode: no digital
// decoder runs there (a VFO left on NXDN and typed to 111.1111 showed NXDN calls and popped on the noise)
static int force_fm, fm_was_dual;	// EA7JRS: an app that decodes from the FM audio is open (SSTV, SSDV, Distress beacons)
static int tx_fm_only;			// EA7JRS: this one transmission is a self-keyed FM tone / CW A1A (CW beacon, fox, ARTS, EAI beep): FM even on a digital channel, so it can't key up a DMR talk group (WaveX 1.8). Cleared on return to RX
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): an NXDN channel's own talk group and RAN (its talk group and colour
// code fields, as a DMR channel's): a channel a talk group, as NXDN radios are programmed. The talk group, 1-65535,
// else the radio's (Contacts); the RAN, 1-63, sent and the only one played, else the radio's sent and any played.
// The VFO: the radio's
static int digital_now(void);
static const chan_t *nx_ch(void) { const chan_t *c = vfo ? 0 : zone_chan(zone, idx); return c && (c->digital == 2 || c->digital == 4) ? c : 0; }
static int nx_ran_of(const chan_t *c) { return c->cc >= 1 && c->cc <= 63 ? c->cc : 0; }
uint16_t radio_nxdn_tg(void) { const chan_t *c = nx_ch(); return (uint16_t)(c && c->tg >= 1 && c->tg <= 65535 ? c->tg : saved.nxdn_tg ? saved.nxdn_tg : 1); }
int radio_nxdn_ran(void) { const chan_t *c = nx_ch(); int r = c ? nx_ran_of(c) : 0; return r ? r : saved.nxdn_ran ? saved.nxdn_ran : 1; }
static int digital_now(void)	// 1 DMR, 2 NXDN, 3 P25, 4 NXDN 9600
{
	if (force_fm || tx_fm_only) return 0;	// (EA7JRS: the channel's digital mode waits; it took the receiver and the audio, or this transmission is a self-keyed FM tone / CW)
	if (rf_is_air(vfo ? vfo_hz : zone_chan(zone, idx)->rx)) return 0;
	int d = vfo ? vfo_dmr : zone_chan(zone, idx)->digital;
	return d == 5 ? 0 : d;		// (EA7JRS: dPMR taken out of this fork: such a channel is heard as FM)
}
int radio_digital(void) { return digital_now(); }	// 6 YSF, 7 M17, 8 D-STAR (5 was dPMR)

// ---- Gateways: hotspots and repeaters with Pi-Star / MMDVMHost and G4KLX's gateways (Copyright (C) 2026 Manuel -
// EA7JRS). Settings x[28] D-STAR route (0 direct, 1 through a gateway), x[29] its module letter (0: B), x[30..37] the
// gateway's callsign (0: yours), x[38] D-STAR "talk to" (0 CQCQCQ, 1 echo), x[39] M17 "talk to" (0 @ALL, 1 ECHO),
// x[40] YSF DG-ID sent (0 the one heard last, n + 1 DG-ID n). A command (link, unlink, info...) is a short
// transmission with the gateway's command in place of the destination: gw_once, then back to normal ----
static char gw_ur[9], gw_dst[10]; static uint32_t gw_tg; static int gw_once;
int radio_dstar_via(char rpt1[9], char rpt2[9])
{
	if (!saved.x[28]) return 0;
	int n = 0;
	const char *c = saved.x[30] ? (const char *)&saved.x[30] : saved.call;	// x[30..37]: up to 8, 0 after a shorter one
	for (; n < 7 && c[n] && c[n] != ' ' && c[n] != '-'; n++) rpt1[n] = rpt2[n] = c[n];
	for (; n < 7; n++) rpt1[n] = rpt2[n] = ' ';
	rpt1[7] = (char)(saved.x[29] >= 'A' && saved.x[29] <= 'Z' ? saved.x[29] : 'B'); rpt2[7] = 'G'; rpt1[8] = rpt2[8] = 0;
	return 1;
}
static const char *gw_dstar_ur(void) { return gw_once && gw_ur[0] ? gw_ur : saved.x[38] == 1 ? "       E" : "CQCQCQ"; }
static const char *gw_m17_dst(void) { return gw_once && gw_dst[0] ? gw_dst : saved.x[39] == 1 ? "ECHO" : "@ALL"; }
// The DG-ID sent (EA7JRS, Copyright (C) 2026 Manuel - EA7JRS; bug 46): one typed in Tools > Reflectors while on this
// channel; else the YSF channel's own (its talk group field, 1-99, as a DMR channel's talk group); else the one set in
// Reflectors; else as heard (the DG-ID listened for, when one is set, or the last heard). Another channel drops the typed one
static int32_t dg_here(void) { return vfo ? -2 : zone << 16 | idx; }
static int ch_dgid(void) { if (vfo) return -1; const chan_t *c = zone_chan(zone, idx); return c->digital == 6 && c->tg >= 1 && c->tg <= 99 ? (int)c->tg : -1; }
void radio_dgid_typed(int d) { dg_over = (uint8_t)(d < 0 ? 0 : d + 1); dg_over_at = d < 0 ? -1 : dg_here(); }
int radio_dgid_sent(int *from)	// the DG-ID a YSF transmission sends now; from: 0 as heard, 1 Reflectors, 2 the channel, 3 typed here
{
	int c = ch_dgid(), f;
	uint8_t d = dg_over && dg_over_at == dg_here() ? (f = 3, (uint8_t)(dg_over - 1)) : c >= 0 ? (f = 2, (uint8_t)c) :
		saved.x[40] ? (f = 1, (uint8_t)(saved.x[40] - 1)) : (f = 0, ysf_dgid_rx ? ysf_dgid_rx : ysf.dgid);
	if (from) *from = f;
	return d;
}
static uint8_t gw_dgid(void) { return (uint8_t)radio_dgid_sent(0); }
// WIRES-X and DTMF commands go to YSFGateway, which DGIdGateway keeps on DG-ID 0 (its DGIdGateway.ini: "this must be
// DGId=0 for Wires-X to work"): on a channel with its own DG-ID they go with 00, the voice with the channel's
int radio_dgid_cmd(void) { int f, d = radio_dgid_sent(&f); return f == 2 ? 0 : d; }
static int trunk_on, trunk_voice, trunk_heard;
static int trunk_p2;			// EA7JRS: the voice channel in hand is a Phase 2 (TDMA) slot (p25p2r.c)
static void trunk_p2_set(int slot)	// after the tune to a grant's channel: its slot (0 / 1), or 255 a Phase 1 channel
{
	if (trunk_p2) p25p2r_close();
	trunk_p2 = slot <= 1;
	if (trunk_p2) { p25p2r_open(slot, p25t.wacn && p25t.sysid && p25.nac, p25t.wacn, p25t.sysid, p25.nac); p25t.p2_calls++; }
}
static uint32_t trunk_cc, trunk_hz, trunk_ms;
static uint32_t trunk_sys[4]; static int trunk_nsys, trunk_cur;
static uint32_t trunk_idle_ms;
static uint16_t trunk_tg, trunk_filter;		// 0 every talk group
static uint32_t trunk_home, trunk_cc_ms, trunk_cc_seen; static int trunk_cc_try;
static uint16_t trunk_lock[8]; static int trunk_nlock;
uint8_t dsp_load;		// % of the time in the NXDN / P25 demodulator and vocoder (Radio check)
uint8_t p25_load[3];		// EA7JRS: P25's share, demodulator / codes / vocoder (%)
static int tap_mode;
static int t3_on, nxt_on, roam_on, hot_on;
static void tune(void);		// a software-demodulated mode is on (2 NXDN)
static void tap_stop(void) { trunk_on = 0; trunk_voice = 0; nxt_on = 0; if (trunk_p2) { p25p2r_close(); trunk_p2 = 0; } if (tap_mode) { if (tap_mode == 16) { c7_wide(0); rf_wide_tap(0); radio_wtap.running = 0; if (tr) { tr = 0; voice_stop(); } } c7_tap(0); rf_dmr(0, 0); voice_stop(); tap_mode = 0; dsp_load = 0; } }
// P25 trunking (receive): the control channel is the VFO frequency when trunking starts; a grant that passes the
// filter takes the receiver to its voice channel, and the end of the call (or 1.5 s of nothing) brings it back
static uint32_t t3_tscc;
static uint32_t le32x(int o) { return (uint32_t)saved.x[o] | (uint32_t)saved.x[o + 1] << 8 | (uint32_t)saved.x[o + 2] << 16 | (uint32_t)saved.x[o + 3] << 24; }
// Tier III / NXDN Type-C plans and roaming (saved.x, the PC page): [104] DMR base Hz, [108] first LPCN, [110] spacing
// code, [111] MS RX offset (kHz, signed); [113] roaming; [114] NXDN base Hz, [118] NXDN spacing Hz
static void plans(void)
{
	t3_plan(le32x(104), (uint16_t)(saved.x[108] | saved.x[109] << 8), saved.x[110], (int16_t)(saved.x[111] | saved.x[112] << 8) * 1000);
	roam_on = saved.x[113];
}
int radio_trunk(int on)
{
	if (dmr_active() && !txing) {			// DMR Tier III: this frequency is the TSCC
		plans();
		t3_on = on;
		if (on) { t3_tscc = rf.hz; t3_start(t3_tscc, saved.dmr_id, trunk_filter); }
		else { t3_stop(); tune(); }
		changed = 1;
		return 1;
	}
	if (tap_mode == 2 || tap_mode == 4) {		// NXDN Type-C: this frequency is the control channel
		nxt_on = on; trunk_voice = 0;
		if (on) { trunk_cc = rf.hz; nxdn.gq_t = nxdn.gq_h; }
		else rf_quick_tune(trunk_cc);
		changed = 1;
		return 1;
	}
	if (on && tap_mode != 3) return 0;
	trunk_on = on; trunk_voice = 0;
	if (on) {
		trunk_cc = vfo ? vfo_hz : zone_chan(zone, idx)->rx; memset(&p25t, 0, sizeof p25t); trunk_cur = 0; trunk_idle_ms = 0;
		trunk_home = trunk_cc; trunk_cc_try = 0; trunk_cc_ms = 0; trunk_cc_seen = 0; trunk_nlock = 0;
		for (int i = 0; i < trunk_nsys; i++) if (trunk_sys[i] == trunk_cc) trunk_cur = i;
	}
	else if (tap_mode == 3) { rf_quick_tune(trunk_cc); p25_rx_reset(); }
	changed = 1;
	return 1;
}
int radio_trunking(void) { return trunk_on || t3_on || nxt_on; }
int radio_trunk_voice(uint32_t *hz, uint16_t *tg) { *hz = trunk_hz; *tg = trunk_tg; return trunk_voice; }
uint32_t radio_trunk_cc(void) { return trunk_cc; }
void radio_trunk_filter(uint16_t tg) { trunk_filter = tg; }
uint16_t radio_trunk_filter_tg(void) { return trunk_filter; }
// Systems to scan (up to four control channels): idle on one for 5 s without a grant, then the next
void radio_trunk_systems(const uint32_t *hz, int n) { trunk_nsys = n > 4 ? 4 : n; for (int i = 0; i < trunk_nsys; i++) trunk_sys[i] = hz[i]; }
int radio_trunk_system(void) { return trunk_nsys > 1 ? trunk_cur + 1 : 0; }
// The control channel watched: no good block for 3 s and the site's secondary channels (and then the one you tuned)
// are tried in turn. Talk groups locked out (4 in the P25 app, while one plays) are skipped until trunking goes off
int radio_trunk_cc_lost(void) { return trunk_on && !trunk_voice && trunk_cc_ms > 3000; }
int radio_trunk_lockout(void)		// the talk group playing now: skipped from here on (0: nothing playing)
{
	if (!trunk_on || !trunk_voice || !trunk_tg) return 0;
	if (trunk_nlock < 8) trunk_lock[trunk_nlock++] = trunk_tg;
	trunk_voice = 0; p25t.g_tail = p25t.g_head; rf_quick_tune(trunk_cc); p25_rx_reset(); changed = 1;
	return trunk_nlock;
}
int radio_trunk_lockouts(void) { return trunk_nlock; }
static int trunk_locked(uint16_t tg) { for (int i = 0; i < trunk_nlock; i++) if (trunk_lock[i] == tg) return 1; return 0; }
uint16_t trunk_priority;			// a grant to this talk group takes the receiver from any other call
void radio_trunk_priority(uint16_t tg) { trunk_priority = tg; }
static void nxt_tick(uint32_t ms)	// NXDN Type-C: as P25's below, grants from the CAC's VCALL_ASSGN
{
	if (!trunk_voice) {
		while (nxdn.gq_t != nxdn.gq_h) {
			nxdn_grant_t g = nxdn.gq[nxdn.gq_t % 4]; nxdn.gq_t++;
			if (trunk_filter && g.dst != trunk_filter) continue;
			uint32_t base = le32x(114), sp = (uint32_t)(saved.x[118] | saved.x[119] << 8);
			if (!base || !sp) { why = "NXDN trunk plan not set (PC page)"; changed = 1; continue; }
			uint32_t hz = base + g.chan * sp;
			trunk_hz = hz; trunk_tg = g.dst; trunk_voice = 1; trunk_heard = 0; trunk_ms = 0;
			rf_quick_tune(hz); nxdn.active = 0;
			changed = 1;
			break;
		}
		return;
	}
	trunk_ms += ms;
	if (nxdn.active) { trunk_heard = 1; trunk_ms = 0; }
	if (trunk_ms > (trunk_heard ? 1000u : 2000u)) { trunk_voice = 0; nxdn.gq_t = nxdn.gq_h; rf_quick_tune(trunk_cc); changed = 1; }
}
static void trunk_tick(uint32_t ms)
{
	if (trunk_voice && trunk_priority && trunk_tg != trunk_priority) {	// a priority call pre-empts this one
		while (p25t.g_tail != p25t.g_head) {
			uint32_t hz = p25t.g[p25t.g_tail % 8].hz; uint16_t tg = p25t.g[p25t.g_tail % 8].tg; uint8_t slot = p25t.g[p25t.g_tail % 8].slot;
			p25t.g_tail++;
			if (slot <= 1 && !codec_ready()) continue;
			if (tg == trunk_priority && hz) { trunk_hz = hz; trunk_tg = tg; trunk_heard = 0; trunk_ms = 0; rf_quick_tune(hz); p25_rx_reset(); trunk_p2_set(slot); changed = 1; return; }
		}
	}
	if (!trunk_voice) {				// the control channel still there?
		if (p25t.tsbks != trunk_cc_seen) { trunk_cc_seen = p25t.tsbks; trunk_cc_ms = 0; }
		else if ((trunk_cc_ms += ms) > 3000 && trunk_nsys <= 1) {
			uint32_t next = 0;			// the next of: the site's secondary channels, then the one tuned
			for (int k = 0; k < 3 && !next; k++) {
				trunk_cc_try = (trunk_cc_try + 1) % 3;
				uint32_t h = trunk_cc_try == 0 ? trunk_home : p25t.alt[trunk_cc_try - 1];
				if (h && h != trunk_cc) next = h;
			}
			if (next) { trunk_cc = next; rf_quick_tune(trunk_cc); p25_rx_reset(); }
			trunk_cc_ms = 2000;			// another second there before moving on again
			changed = 1;
		}
	}
	if (!trunk_voice && trunk_nsys > 1) {		// scanning systems: move on after 5 s with nothing to follow
		trunk_idle_ms += ms;
		if (trunk_idle_ms > 5000 && p25t.g_tail == p25t.g_head) {
			trunk_idle_ms = 0;
			trunk_cur = (trunk_cur + 1) % trunk_nsys;
			trunk_cc = trunk_sys[trunk_cur];
			memset(&p25t, 0, sizeof p25t);
			rf_quick_tune(trunk_cc); p25_rx_reset();
			changed = 1;
			return;
		}
	}
	if (!trunk_voice) {
		while (p25t.g_tail != p25t.g_head) {
			uint32_t hz = p25t.g[p25t.g_tail % 8].hz; uint16_t tg = p25t.g[p25t.g_tail % 8].tg; uint8_t slot = p25t.g[p25t.g_tail % 8].slot;
			p25t.g_tail++;
			if (trunk_filter && tg != trunk_filter) continue;
			if (trunk_locked(tg)) continue;
			if (hz < 30000000u || hz > 1000000000u) continue;
			if (slot <= 1 && !codec_ready()) { p25t.phase2++; p25t.phase2_tg = tg; continue; }	// EA7JRS: Phase 2 voice is the half-rate vocoder's: none without the codec
			trunk_hz = hz; trunk_tg = tg; trunk_voice = 1; trunk_heard = 0; trunk_ms = 0; trunk_idle_ms = 0;
			rf_quick_tune(hz); p25_rx_reset(); trunk_p2_set(slot);
			changed = 1;
			break;
		}
		return;
	}
	trunk_ms += ms;
	if (p25.active) { trunk_heard = 1; trunk_ms = 0; }
	if (trunk_heard && p25.alg != 0x80) trunk_ms = 5000;	// encrypted (no P25 keys here): nothing to hear, back at once
	// EA7JRS: a Phase 2 slot: encrypted or over as its own signaling says; and it takes longer to find (a sync is up
	// to three bursts away, then the burst's place, then the scrambler's seed if the control channel didn't give it)
	if (trunk_p2 && (p25p2r.enc || p25p2r.ended)) trunk_ms = 5000;
	if (trunk_ms > (trunk_p2 ? (trunk_heard ? 1200u : 2500u) : trunk_heard ? 800u : 1500u)) {	// the call ended (or never came): back to the control channel
		trunk_voice = 0;
		p25t.g_tail = p25t.g_head;		// grants that came meanwhile are stale
		rf_quick_tune(trunk_cc); p25_rx_reset();
		changed = 1;
	}
}

static void tune(void);
void radio_text_listen(int on)		// the Text app: WaveX texts on this frequency (not in DMR: DMR has its own texts)
{
	if (on == text_on) return;
	text_on = on;
	rf_mute(hold);			// a hush left on by a text packet ends here
	if (on) wxtext_rx_inverted(rf.section == 'A');
	if (on) wxtext_init((uint8_t)((saved.dmr_id ? saved.dmr_id : board_ticks()) & 0xFF) | 1u);
	tune();
}
int radio_text_send(const char *t)
{
	if (txing) return 0;
	if (digital_now() == 1 && dmr_active()) {	// DMR: an ETSI IP text to the talk group (or the private ID)
		if (!saved.dmr_id) { why = "Set your DMR ID (Contacts)"; return 0; }
		uint32_t tg = ch_tg();
		int grp = ch_group();
		if (!plan_ok(radio_tx_hz(), BP_DV, 0)) return 0;
		if (!dmr_send_text(radio_tx_hz(), power_now(), tg ? tg : 9, grp, saved.dmr_id, t)) { why = "Can't send now"; return 0; }
		sms_tx = 1; txing = 1; rv.tx = 1; changed = 1;
		return 1;
	}
	if (!text_on) return 0;
	return wxtext_send(t);
}
int radio_dst_group(void) { return ch_group(); }	// EA7JRS: is this channel's destination a talk group (Chats)
int radio_text_send_to(const char *t, uint32_t dst, int group)	// EA7JRS: a DMR text to a chosen person or talk group (Chats)
{
	if (txing) { why = "Still sending the last one"; return 0; }
	if (!(digital_now() == 1 && dmr_active())) { why = "Not on DMR: can't send"; return 0; }
	if (!saved.dmr_id) { why = "Set your DMR ID (Contacts)"; return 0; }
	if (!plan_ok(radio_tx_hz(), BP_DV, 0)) return 0;
	if (!dmr_send_text(radio_tx_hz(), power_now(), dst ? dst : 9, group, saved.dmr_id, t)) { why = "Can't send now"; return 0; }
	sms_tx = 1; txing = 1; rv.tx = 1; changed = 1;
	return 1;
}
// The Call app: a private DMR call to one ID. call_dst set: PTT talks to that ID only (private call); the ring,
// answer, decline and end go as short private texts the other WaveX radio understands (dmr_send_sig)
static uint32_t call_dst;
void radio_call_target(uint32_t dst) { call_dst = dst; }
static int ham_hz(uint32_t hz) { return (hz >= 144000000u && hz <= 148000000u) || (hz >= 222000000u && hz <= 225000000u) || (hz >= 420000000u && hz <= 450000000u); }	// 1.2.1: and 1.25 m
int radio_call_ready(void) { return digital_now() == 1 && dmr_active() && saved.dmr_id; }
// What sends by itself (the CW beacon, the fox) only does so on a band that is amateur in the IARU region the radio is
// in (region.c; the interface says which: GPS, the last position, or the time zone chosen). 0: not told, any ham band
static uint8_t tx_region;
void radio_set_region(int r) { tx_region = (uint8_t)r; rf_tx_region(r); }	// (EA7JRS: and every transmission, rf.c)
int radio_region(void) { return tx_region; }
int radio_ham_tx(void) { uint32_t hz = radio_tx_hz(); return tx_region ? region_ham(tx_region, hz) : ham_hz(hz); }
// EA7JRS: the IARU band plan of the region (bandplan.c): what kind of transmission goes in which segment. The next
// radio_ptt's kind and whether the radio sends it by itself are set by the CW beacon, the fox and ARTS just before it
// (FM voice or digital voice otherwise); an emergency (EAI) is exempt. Outside the amateur bands nothing changes.
static uint8_t next_kind, next_auto, next_free;
void radio_tx_kind(int kind, int automatic) { next_kind = (uint8_t)kind; next_auto = (uint8_t)(automatic != 0); next_free = kind == 0; }
static int plan_ok(uint32_t hz, int kind, int automatic)
{
	const char *w = 0;
	if (!ham_hz(hz) || bandplan_ok(tx_region, hz, kind, kind & (BP_FM | BP_TONE) ? radio_wide() : 0, automatic, &w)) return 1;
	static char t[64]; char *p = t; const char *a = "Band plan: ";
	while (*a) *p++ = *a++;
	while (*w && p < t + sizeof t - 1) *p++ = *w++;
	*p = 0; why = t;
	return 0;
}
// 1.5 (Discord, Laurent): no encryption on the amateur bands; in IARU Region 1 (Europe, Africa), when the radio knows
// it is there for sure (Settings > Region, or a position), those are 144-146 and 430-440 MHz: the Americas' 146-148,
// 420-430 and 440-450 MHz are other services there. Elsewhere, or not known for sure: every region's bands, as before
// (the Americas' plan holds the others'; Australia's 70 cm is 420-450 too)
static uint8_t tx_region_sure;
void radio_region_sure(int sure) { tx_region_sure = (uint8_t)(sure != 0); }
static int crypt_ham(uint32_t hz) { return tx_region == 1 && tx_region_sure ? region_ham(1, hz) : ham_hz(hz); }
int radio_call_secure(void) { return crypt_tx_on() && !crypt_ham(radio_tx_hz()); }	// the voice is encrypted (never on ham bands)
int radio_call_signal(uint32_t dst, char kind)
{
	if (txing) { why = "Busy transmitting"; return 0; }
	if (!saved.dmr_id) { why = "Set your DMR ID (Contacts)"; return 0; }
	if (digital_now() != 1 || !dmr_active()) { why = "Calls need DMR"; return 0; }
	if (!plan_ok(radio_tx_hz(), BP_DV, 0)) return 0;
	dmr_set_my_id(saved.dmr_id);
	// 1.5 (GitHub #75): the radio check (P) and call alert (L) go as the standard CSBKs, which Baofeng's own firmware
	// and the other makes answer too (and WaveX 1.5); the answers come back as dmr_ev Q / K. (WaveX 1.4.1 answered
	// its own text form, P / Q, which is still answered here)
	if (kind == 'P' || kind == 'L') {
		if (!dmr_send_check(radio_tx_hz(), power_now(), dst, kind == 'L')) { why = "Can't send now"; return 0; }
		sms_tx = 4; txing = 1; rv.tx = 1; changed = 1;
		return 1;
	}
	if (!dmr_send_sig(radio_tx_hz(), power_now(), dst, saved.dmr_id, kind)) { why = "Can't send now"; return 0; }
	sms_tx = 3; txing = 1; rv.tx = 1; changed = 1;
	return 1;
}
static int hot_cc; static uint32_t hot_hz;
void radio_hotspot(int on, uint32_t hz, int cc)	// the MMDVM hotspot owns the receiver: DMR on hz, either slot
{
	hot_on = on; hot_hz = hz; hot_cc = cc;
	tune();
}
int radio_power(void) { return power; }
static int32_t dg_here(void);
static int is_pager_hz(uint32_t hz);
static int is_b406_hz(uint32_t hz) { return hz >= 406020000u && hz <= 406045000u; }
static int is_dsc_hz(uint32_t hz) { return hz == DSC_CH70_HZ; }
static void tune(void)
{
	if (dg_over && dg_over_at != dg_here()) dg_over = 0;	// (another channel: the typed DG-ID goes)
	if (txing || no_tune) return;
	tx_fm_only = 0;		// EA7JRS: back on the receiver, the channel's real mode counts again
	if (hot_on) {
		tap_stop();
		if (dmr_active()) dmr_stop();
		dmr_start(hot_hz, hot_cc, 0);
		dmr_set_repeater(0);
		rf.hz = hot_hz;
		view();
		return;
	}
	// 1.2: only the open Text app listens on the flat discriminator audio (texts only, no voice). Text alerts in the
	// background did too (since 0.9.11), so with Settings > Text alerts on, an FM channel or the VFO played no voice
	// on the home screen, while dual watch, scan, AM, the apps and broadcast FM still worked (GitHub #1 and #11).
	// In the background the texts come from the normal FM audio now (pump, DEC_TEXT), and voice plays as always
	if (wtap_on && !digital_now()) {	// EA7JRS: Radio check > Wide tap: the 32 kHz tap, counted
		uint32_t hz = rx_now();
		tap_stop();
		rf_dmr(1, hz);
		c7_tap(1);
		memset(&radio_wtap, 0, sizeof radio_wtap);
		radio_wtap.hz = hz;
		if (!rf_wide_tap(1)) radio_wtap.why = 1;		// section B (or no RF section)
		else if (!c7_wide(1)) { rf_wide_tap(0); radio_wtap.why = 2; }	// the audio clock not as expected
		else { radio_wtap.running = 1; tetra_open(hz); }
		radio_wtap.lost0 = c7_tap_lost;
		tap_mode = 16;
		rf.hz = hz;
		view();
		return;
	}
	if (tonefind_on && !digital_now()) {	// the tone finder: the flat audio, where the tones still are
		uint32_t hz = rx_now();
		tap_stop();
		rf_dmr(1, hz);
		c7_tap(1);
		tap_mode = 11;
		rf.hz = hz;
		view();
		return;
	}
	if (selcall_on && !digital_now()) {	// EA7JRS: 5-tone SELCALL receive on the flat audio
		uint32_t hz = rx_now();
		tap_stop();
		rf_dmr(1, hz);
		c7_tap(1);
		tap_mode = 17;
		rf.hz = hz;
		view();
		return;
	}
	if (text_on == 1 && !digital_now()) {	// WaveX texts: the flat discriminator audio, as the 4FSK modes have it
		uint32_t hz = rx_now();
		tap_stop();
		rf_dmr(1, hz);
		c7_tap(1);
		tap_mode = 7;
		rf.hz = hz;
		view();
		return;
	}
	if (ssdv_baud && !digital_now()) {	// the SSDV app: the flat audio, as the 4FSK modes have it (EA7JRS)
		uint32_t hz = rx_now();
		tap_stop();
		rf_dmr(1, hz);
		c7_tap(1);
		tap_mode = 12;
		ssdvrx_start(ssdv_baud);
		rf.hz = hz;
		view();
		return;
	}
	if ((b406_on || (dual && on_b && !b_peek && is_b406_hz(rx_now()))) && !digital_now()) {	// Distress beacons app or silent Dual Watch 406 MHz on VFO B
		uint32_t hz = rx_now();
		tap_stop();
		rf_dmr(1, hz);
		c7_tap(1);
		tap_mode = 13;
		rf.hz = hz;
		view();
		return;
	}
	if ((dsc_on || (dual && on_b && !b_peek && is_dsc_hz(rx_now()))) && !digital_now()) {	// Marine DSC app or silent Dual Watch Ch 70 on VFO B
		uint32_t hz = rx_now();
		tap_stop();
		rf_dmr(1, hz);
		c7_tap(1);
		tap_mode = 14;
		rf.hz = hz;
		view();
		return;
	}
	if (aprs_fsk && !aprs_off && !digital_now() && rx_now() == fsk_hz && !b_peek) {	// EA7JRS: APRS FSK 4800: the flat audio, 5 samples a bit
		uint32_t hz = rx_now();
		tap_stop();
		rf_dmr(1, hz);
		c7_tap(1);
		tap_mode = 15;
		aprs_fsk_rx_start();	// EA7JRS: g3ruh (RT-880G weak-signal decoder); fsk48.c keeps TX
		rf.hz = hz;
		view();
		return;
	}
	if ((pager_on || (dual && on_b && !b_peek && is_pager_hz(rx_now()))) && !digital_now()) {	// Pager app or silent Dual Watch POCSAG/FLEX on VFO B
		uint32_t hz = rx_now();
		tap_stop();
		rf_dmr(1, hz);
		c7_tap(1);
		tap_mode = 10;
		rf.hz = hz;
		view();
		return;
	}
	if (digital_now() >= 2) {		// NXDN: the discriminator's audio to the 4FSK demodulator
		uint32_t hz = rx_now();
		if (dmr_active()) dmr_stop();
		rf_decode(0);			// 1.4: the analog decoders' route off (Settings > Decoders): the tap has the HR_C7000
		rf_dmr(1, hz);			// the FD6818's DMR set-up: flat audio for 4FSK
		c7_tap(1);
		voice_init();
		tap_mode = digital_now() == 7 ? 8 : digital_now() == 8 ? 9 : digital_now();	// (tap 7 is WaveX TEXT)
		if (tap_mode == 3) p25_start(); else if (tap_mode == 6) ysf_start();
		else if (tap_mode == 8) m17_start(); else if (tap_mode == 9) dstar_start(); else { nxdn_start_rate(tap_mode == 4); nxdn_ran_only = (uint8_t)(nx_ch() ? nx_ran_of(nx_ch()) : 0); }
		rf.hz = hz;
		view();
		return;
	}
	tap_stop();
	if (digital_now()) {			// DMR: the modem takes the receiver
		uint32_t hz = rx_now();
		int cc = vfo ? vfo_cc : zone_chan(zone, idx)->cc, ts = ch_ts();
		if (dmr_active()) dmr_stop();
		dmr_start(hz, cc, ts);
		{ uint32_t g[12]; int n = vfo ? 0 : zone_chan(zone, idx)->rxg ? chans_rxg(zone_chan(zone, idx)->rxg, 0, g) : 0; dmr_rx_groups(g, n); }	// 1.1.3
		dmr_set_repeater(radio_tx_hz() != hz);	// a split channel is a repeater's
		rf.hz = hz;
		view();
		return;
	}
	if (dmr_active()) dmr_stop();
	// 1.1.3: a channel can receive AM or SSB on any frequency (am 1 / 2), as the VFO's Mode SSB does
	{ const chan_t *c = vfo ? 0 : zone_chan(zone, idx); rf_ssb(vfo ? vfo_ssb || vfo_cw : c->am == 2); rf_am(vfo ? vfo_am : c->am == 1); }
	// (EA7JRS: AM filter Auto, 3: by the step, the 8.33 kHz channels of the air band the narrow one, the others 3.0 kHz)
	rf_rx_filters(vfo && vfo_cw ? 0 : flt_ssb, flt_am < 3 ? flt_am : step_hz == 8333u ? 3 : 2, flt_fmn);
	if (vfo && vfo_cw) tune_to(cw_lo(rx_now()), 0, 0);	// (EA7JRS: CW)
	else if (vfo && vfo_ssb) tune_to((uint32_t)((int32_t)rx_now() + ssb_pll_off()), 0, 0);	// USB/LSB BFO offset
	else if (vfo) tune_to(rx_now(), vfo_wide, vfo_rtone);
	else { const chan_t *c = zone_chan(zone, idx); tune_to(rx_now(), c->wide, c->rx_tone); }
	view();
}
// 1.1.3: a channel's own squelch and power (0 there: the radio's settings)
static int sq_now(void) { if (!vfo) { const chan_t *c = zone_chan(zone, idx); if (c->sq) return c->sq - 1; } return rv.sq; }
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the most power each service's channels get, whatever the level asked
// for (-1 about 0.5 W, an estimate not yet measured: cal.c; 0 Low 1 W, 1 Mid 5 W, 2 High):
// marine VHF 5 W (a handheld's; Low with the Marine app's # key), its channels 15 and 17 always 1 W; PMR446 0.5 W; the
// FRS / GMRS channels 8-14 (467 MHz) 0.5 W, the rest Low as FRS, and as GMRS (the app or the band chosen) 5 W on the
// 462 MHz interstitials and High on the main channels and the repeater inputs
static uint8_t svc_gmrs, mar_low;
int radio_svc_gmrs(int on) { int was = svc_gmrs; svc_gmrs = (uint8_t)(on != 0); return was; }
int radio_marine_low(int set) { if (set >= 0) mar_low = (uint8_t)(set != 0); return mar_low; }
int radio_svc_cap(uint32_t hz)
{
	// (1 W: channels 15 and 17, the two beside channel 16 (75, 76), and what its channel group says: 13, 67, 77...)
	if (hz >= 156000000u && hz <= 162025000u) return hz == 156750000u || hz == 156850000u || hz == 156775000u || hz == 156825000u || hz == mar_low_hz || mar_low ? 0 : 1;
	if (hz >= 446000000u && hz <= 446200000u) return -1;		// (0.5 W, estimated: cal.c)
	int lo = hz >= 462537500u && hz <= 462737500u, hi = hz >= 467537500u && hz <= 467737500u;
	if (lo || hi) {
		int inter = (hz - (lo ? 462550000u : 467550000u)) % 25000u != 0;
		if (hi && inter) return -1;	// channels 8-14: 0.5 W in both services
		if (!svc_gmrs) return 0;
		return inter ? 1 : 2;
	}
	return 2;
}
static int power_now(void)
{
	int lv = power, cap = radio_svc_cap(radio_tx_hz());
	if (!vfo) { const chan_t *c = zone_chan(zone, idx); if (c->power) lv = c->power - 1; }
	return lv > cap ? cap : lv;
}
// EA7JRS: the power going out, estimated in mW (the radio can't measure it): the level in use (the channel's own, else
// the radio's) by the factory calibration's points as cal_drive uses them: Low about 1 W, Mid about 5 W, High 5 W as
// rated, or the PA's top if chosen (about 9 W on VHF, 8 W on UHF); without calibration about 1-2 W; 1.25 m at most Mid
int radio_tx_level(void) { int lv = power_now(); uint32_t hz = radio_tx_hz(); return hz >= 222000000u && hz <= 225000000u && lv > 1 ? 1 : lv; }
int radio_tx_mw(void)
{
	int lv = radio_tx_level(); uint32_t hz = radio_tx_hz();
	if (!cal_valid()) return lv > 0 ? 2000 : 1000;
	if (lv < 0) return 500;		// (the estimated 0.5 W of PMR446 and FRS / GMRS 8-14)
	return lv == 0 ? 1000 : lv == 1 || !cal_high_full() ? 5000 : hz > 280000000u ? 8000 : 9000;
}
int radio_sq_now(void) { return sq_now(); }
void radio_set_dmr(int on, int cc, int ts, uint32_t tg)
{
	vfo_ssb = on == 9; vfo_am = on == 10; vfo_cw = on == 11; if (on >= 9) on = 0;	// Mode SSB, AM (1.3): analog receive modes of the VFO; CW (EA7JRS)
	vfo_dmr = on; vfo_cc = cc; vfo_ts = ts; vfo_tg = tg; vfo_grp = 1;
	if (vfo) tune();
}

void radio_select(int z, int i)
{
	if (z < 0 || z >= zone_count() || !zone_len(z)) return;
	zone = z; idx = i % zone_len(z); vfo = 0; rpt_mode = 0; roam_keep = 0; ch_over_tg = 0; radio_roam_fm_reset();
	tune(); remember();
}
void radio_vfo(uint32_t hz)
{
	if (hz < 16000000 || hz > rf_rx_max() || rf_rx_barred(hz)) return;
	vfo = 1; vfo_hz = hz; rpt_mode = 0; roam_keep = 0; ch_over_tg = 0; radio_roam_fm_reset();
	tune(); remember();
}
void radio_toggle_vfo(void)
{
	if (!vfo) vfo_hz = zone_chan(zone, idx)->rx;
	vfo = !vfo; roam_keep = 0; ch_over_tg = 0;
	tune(); remember();
}
// EA7JRS: exact drift-free 8.33 kHz (25000/3 Hz) airband grid (.000, .008333, .016667, .025000...)
static uint32_t step_apply(uint32_t hz, uint32_t s, int dir)
{
	if (s != 8333u) return dir > 0 ? hz + s : (hz > s ? hz - s : 0);
	uint32_t b = hz / 25000u, r = hz % 25000u;
	uint32_t sub = (r + 4166u) / 8333u;
	if (sub > 2u) { b++; sub = 0u; }
	if (dir > 0) { if (++sub > 2u) { sub = 0u; b++; } }
	else         { if (sub == 0u) { if (b > 0u) { b--; sub = 2u; } } else sub--; }
	return b * 25000u + (sub == 0u ? 0u : sub == 1u ? 8333u : 16667u);
}
// EA7JRS: 11 m channel plan the knob steps through. The first 5 are the small-boat safety channels (CNAF UN-5,
// 26.905-26.945 MHz); then the 40 standard CB-27 channels (CNAF UN-3: international numbering, 10 kHz, including the
// historic 23/24/25 swap -- ch 23 = 27.255, 24 = 27.235, 25 = 27.245; the gaps 26.995, 27.045, 27.095, 27.145, 27.195
// are R/C channels, not CB voice). A plain 10 kHz VFO step did not match this, so FM/AM steps channel by channel.
// Receive only here (no TX below 136 MHz on this hardware).
#define CB_BOAT 5
#define CB11_N (CB_BOAT + 40)
static const uint32_t cb11[CB11_N] = {
	26905000u, 26915000u, 26925000u, 26935000u, 26945000u,							// UN-5 small-boat safety
	26965000u, 26975000u, 26985000u, 27005000u, 27015000u, 27025000u, 27035000u, 27055000u, 27065000u, 27075000u,	// CB 1..
	27085000u, 27105000u, 27115000u, 27125000u, 27135000u, 27155000u, 27165000u, 27175000u, 27185000u, 27205000u,
	27215000u, 27225000u, 27255000u, 27235000u, 27245000u, 27265000u, 27275000u, 27285000u, 27295000u, 27305000u,
	27315000u, 27325000u, 27335000u, 27345000u, 27355000u, 27365000u, 27375000u, 27385000u, 27395000u, 27405000u };	// ..40
int radio_cb_channel(uint32_t hz) { for (int i = CB_BOAT; i < CB11_N; i++) if (cb11[i] == hz) return i - CB_BOAT + 1; return 0; }	// CB 1..40, else 0
int radio_cb_boat(uint32_t hz) { for (int i = 0; i < CB_BOAT; i++) if (cb11[i] == hz) return i + 1; return 0; }			// small-boat 1..5, else 0
static int cb_nearest(uint32_t hz) { int best = 0; uint32_t bd = 0xFFFFFFFFu; for (int i = 0; i < CB11_N; i++) { uint32_t d = cb11[i] > hz ? cb11[i] - hz : hz - cb11[i]; if (d < bd) { bd = d; best = i; } } return best; }
static int cb_voice_band(void) { return !vfo_ssb && !vfo_cw && vfo_hz >= 26905000u && vfo_hz <= 27405000u; }	// 11 m in FM/AM: step the UN-5/CB-27 channels (SSB/CW tune freely)
// EA7JRS: the personal radio services, channel by channel on the VFO like the CB band. PMR446 (16 ch, 12.5 kHz) and
// FRS/GMRS (the 22 shared channels: 1-7 on 462.5625+, 8-14 the 467 MHz interstitials, 15-22 on 462.55+). GMRS/FRS is not
// a single linear grid, so the knob snaps to the plan; the home card shows "PMR n" / "CH n".
static uint32_t pmr_hz(int i) { return 446006250u + 12500u * (uint32_t)i; }			// PMR446 1..16 -> i 0..15
static uint32_t frs_hz(int i) { return i < 7 ? 462562500u + 25000u * (uint32_t)i : i < 14 ? 467562500u + 25000u * (uint32_t)(i - 7) : 462550000u + 25000u * (uint32_t)(i - 14); }	// FRS/GMRS 1..22 -> i 0..21
int radio_pmr_channel(uint32_t hz) { for (int i = 0; i < 16; i++) if (pmr_hz(i) == hz) return i + 1; return 0; }
int radio_frs_channel(uint32_t hz) { for (int i = 0; i < 22; i++) if (frs_hz(i) == hz) return i + 1; return 0; }
static int svc_nearest(uint32_t hz, uint32_t (*f)(int), int n) { int best = 0; uint32_t bd = 0xFFFFFFFFu; for (int i = 0; i < n; i++) { uint32_t fh = f(i), d = fh > hz ? fh - hz : hz - fh; if (d < bd) { bd = d; best = i; } } return best; }
static int pmr_band(void) { return !vfo_ssb && !vfo_cw && vfo_hz >= 446000000u && vfo_hz <= 446200000u; }
static int frs_band(void) { return !vfo_ssb && !vfo_cw && vfo_hz >= 462537500u && vfo_hz <= 467737500u; }
void radio_step(int dir)
{
	if (vfo) {
		if (cb_voice_band()) {			// EA7JRS: 11 m steps channel by channel (boat 1-5, CB 1-40), not by the generic step
			int i = cb_nearest(vfo_hz) + dir;
			vfo_hz = cb11[i < 0 ? 0 : i >= CB11_N ? CB11_N - 1 : i];
			tune(); remember(); return;
		}
		if (pmr_band()) { int i = svc_nearest(vfo_hz, pmr_hz, 16) + dir; vfo_hz = pmr_hz(i < 0 ? 0 : i > 15 ? 15 : i); tune(); remember(); return; }	// EA7JRS: PMR446 channel by channel
		if (frs_band()) { int i = svc_nearest(vfo_hz, frs_hz, 22) + dir; vfo_hz = frs_hz(i < 0 ? 0 : i > 21 ? 21 : i); tune(); remember(); return; }	// EA7JRS: FRS/GMRS channel by channel
		uint32_t s = vfo_ssb || vfo_cw ? ssb_step : step_hz;	// SSB by its own step (EA7JRS: Settings > SSB step, 10 Hz to start)
		vfo_hz = step_apply(vfo_hz, s, dir);
		if (vfo_hz < 16000000) vfo_hz = 16000000;
		if (vfo_hz > rf_rx_max()) vfo_hz = rf_rx_max();
		vfo_hz = rf_rx_skip(vfo_hz, dir, s);		// EA7JRS: over the cellular bands, never into them
	} else {
		int n = zone_len(zone);
		if (n < 1) return;
		roam_keep = 0;				// EA7JRS: a channel picked by hand
		// 1.3: past the end of a zone in channel mode: on into the next ticked zone (its first channel going up, its
		// last going down). Alone in the ring, or not in it (a zone opened by hand), the zone goes round as before
		if ((dir > 0 ? idx + 1 >= n : idx == 0) && ch_ring(zone)) {
			int z = ring_next(zone, dir);
			if (z != zone) { zone = z; idx = dir > 0 ? 0 : zone_len(z) - 1; rpt_mode = 0; tune(); remember(); return; }
		}
		idx = (idx + (dir > 0 ? 1 : n - 1)) % n;
	}
	tune(); remember();
}
// 1.3: on a channel, to the first channel of the next zone in channel mode (SK1 held): from zone to zone without
// stepping through every channel, and from a zone opened by hand back into the ticked ones. 0: there is no other one
int radio_zone_ch_other(void) { return !vfo && ring_next(zone, 1) != zone; }
int radio_zone_ch_jump(void)
{
	if (vfo) return 0;
	int z = ring_next(zone, 1);
	if (z == zone) return 0;
	if (scanning) radio_scan(0);
	zone = z; idx = 0; rpt_mode = 0;
	tune(); remember();
	return 1;
}
void radio_set_wide(int w) { vfo_wide = (uint8_t)w; if (vfo) tune(); }
void radio_set_tone(uint16_t t) { vfo_tone = t; if (vfo) tune(); }
void radio_set_rtone(uint16_t t) { vfo_rtone = t; if (vfo) tune(); }
// The Call app: what the radio was on, kept while it sits on the call channel, then put back
static struct { int vfo, zone, idx, dmr, cc, ts, ssb, am, cw, rpt; uint32_t hz, tg; int32_t offs; uint16_t tone, rtone; } before;
void radio_call_channel(uint32_t hz, int cc, int ts, uint32_t tg)
{
	before.vfo = vfo; before.zone = zone; before.idx = idx; before.dmr = vfo_dmr; before.cc = vfo_cc; before.ts = vfo_ts;
	before.ssb = vfo_ssb; before.am = vfo_am; before.cw = vfo_cw; before.rpt = rpt_mode; before.hz = vfo_hz; before.tg = vfo_tg; before.offs = vfo_offset; before.tone = vfo_tone; before.rtone = vfo_rtone;
	if (scanning) radio_scan(0);
	vfo = 1; vfo_hz = hz; vfo_offset = 0; vfo_tone = vfo_rtone = 0; rpt_mode = 0; vfo_ssb = 0; vfo_am = 0; vfo_cw = 0;
	vfo_dmr = 1; vfo_cc = cc; vfo_ts = ts; vfo_tg = tg;
	tune(); view();
}
void radio_call_restore(void)
{
	vfo = before.vfo; zone = before.zone; idx = before.idx; vfo_dmr = before.dmr; vfo_cc = before.cc; vfo_ts = before.ts;
	vfo_ssb = before.ssb; vfo_am = before.am; vfo_cw = before.cw; rpt_mode = before.rpt; vfo_hz = before.hz; vfo_tg = before.tg; vfo_offset = before.offs; vfo_tone = before.tone; vfo_rtone = before.rtone;
	tune(); view();
}
// EA7JRS: CAT (hamlib's rigctld, the APRS LoRa+ Rotor box's Doppler): the VFO on rx, transmitting on tx, without
// writing the settings at every step of a pass (a Doppler correction comes every second or two): what it ends on is kept
// 20 s after the last change. During a transmission the change waits for its end
static uint32_t cat_keep_ms, cat_prx, cat_ptx; static int cat_pend;
void radio_cat_tune(uint32_t rx, uint32_t tx)
{
	if (rx < 16000000 || rx > rf_rx_max() || rf_rx_barred(rx)) return;
	if (txing) { cat_prx = rx; cat_ptx = tx; cat_pend = 1; return; }
	cat_pend = 0;
	if (vfo && vfo_hz == rx && vfo_offset == (int32_t)tx - (int32_t)rx) return;	// (nothing new: no retune)
	int same_vfo = vfo && !digital_now() && !rpt_mode;
	vfo = 1; vfo_hz = rx; vfo_offset = (int32_t)tx - (int32_t)rx; rpt_mode = 0; roam_keep = 0;
	uint32_t pll = vfo_cw ? cw_lo(rx) : vfo_ssb ? (uint32_t)((int32_t)rx + ssb_pll_off()) : rx;
	if (!(same_vfo && rf_retune_hz(pll))) tune(); else { rv.hz = rx; changed = 1; }
	cat_keep_ms = 20000;
}
static void cat_tick(uint32_t ms)
{
	if (cat_pend && !txing) radio_cat_tune(cat_prx, cat_ptx);
	if (cat_keep_ms && (cat_keep_ms = cat_keep_ms > ms ? cat_keep_ms - ms : 0) == 0) remember();
}
void radio_split(uint32_t rx, uint32_t tx, uint16_t tone)	// VFO on rx, transmitting on tx (satellites)
{
	vfo = 1; vfo_hz = rx; vfo_offset = (int32_t)tx - (int32_t)rx; vfo_tone = tone; vfo_rtone = 0;	// (a satellite sends no tone down)
	tune();
}
void radio_split_live(uint32_t rx, uint32_t tx, uint16_t tone)	// glitch-free Doppler step when already on VFO
{
	if (vfo && !txing && !digital_now() && vfo_tone == tone && vfo_rtone == 0) {
		uint32_t pll = vfo_cw ? cw_lo(rx) : vfo_ssb ? (uint32_t)((int32_t)rx + ssb_pll_off()) : rx;
		if (rf_retune_hz(pll)) { vfo_hz = rx; vfo_offset = (int32_t)tx - (int32_t)rx; rv.hz = rx; changed = 1; return; }
	}
	radio_split(rx, tx, tone);
}
// EA7JRS: a marine channel on the VFO in use: what a ship hears and where it sends (4.6 MHz below on the duplex
// channels; 0: receive only), and whether its channel group holds it at 1 W
void radio_marine_ch(uint32_t rx, uint32_t tx, int low)
{
	vfo = 1; vfo_hz = rx; vfo_offset = tx ? (int32_t)tx - (int32_t)rx : 0; vfo_tone = 0; vfo_rtone = 0; vfo_wide = 1;
	vfo_dmr = 0; vfo_ssb = 0; vfo_am = 0; vfo_cw = 0; rpt_mode = 0;
	mar_rxo = tx ? 0 : rx; mar_low_hz = low ? tx : 0;
	tune(); view(); changed = 1;
}
// Marine CH on VFO A, watch target (CH 16 / DSC / EPIRB / AIS) on VFO B; tri: a second frequency watched in turn (0: none)
// EA7JRS: VFO B as it was before marine / air / sat took it over, so leaving the app puts it back (radio_dual_clear)
// instead of leaving the app's watch / guard / uplink on side B. Saved once, on the first overwrite.
static side_t sb_app; static uint8_t sb_app_set;
static void app_b_save(void) { if (!sb_app_set) { sb_app = sb; sb_app_set = 1; } }
void radio_marine_vfo(uint32_t rx_a, uint32_t tx_a, int low, uint32_t rx_b, uint32_t tri, int dual_on)
{
	app_b_save();
	if (on_b || b_peek) b_back(0);
	sat_b_name[0] = 0;
	memset(&sb, 0, sizeof sb);
	sb.vfo = 1; sb.hz = rx_b; sb.step = 25000; sb.ssb_step = ssb_step; sb.wide = 1;
	sb.power = (uint8_t)power; sb.sq = rv.sq; sb.set = 1;
	dual = dual_on ? 1 : 0; b_dry = 0; dual_ms = 0; tri_hz = tri;
	radio_marine_ch(rx_a, tx_a, low); side_view(&sb); view();
}
// EA7JRS (Manuel, 2026-12-22): aviation mode -- VFO A stays on the chosen air-band frequency (AM, receive only, set by
// air.inc the usual way), and the 121.5 MHz emergency guard is watched on VFO B in turn (AM too). on 0: drop the guard.
// Nothing is transmitted below 136 MHz on this hardware, so both sides are receive only.
void radio_air_guard(uint32_t rx_b, int on)
{
	if (on_b || b_peek) b_back(0);
	if (!on) { if (dual) radio_dual(0); return; }
	app_b_save();
	sat_b_name[0] = 0;
	memset(&sb, 0, sizeof sb);
	sb.vfo = 1; sb.hz = rx_b; sb.step = 8333; sb.ssb_step = ssb_step; sb.wide = 0; sb.am = 1;
	sb.power = (uint8_t)power; sb.sq = rv.sq; sb.set = 1;
	dual = 1; b_dry = 0; dual_ms = 0; tri_hz = 0;
	side_view(&sb); view(); changed = 1;
}
void radio_sat_vfo(uint32_t rx, uint32_t tx, uint16_t tone, const char *name)	// VFO A = RX downlink, VFO B = TX uplink
{
	if (dual) radio_dual(0);		// never jump RX to uplink VFO B while tracking a satellite
	app_b_save();
	// Populate VFO B (sb) with the Doppler-corrected uplink frequency & tone
	memset(&sb, 0, sizeof sb);
	sb.vfo = 1; sb.hz = tx; sb.step = step_hz; sb.ssb_step = ssb_step; sb.wide = vfo_wide;
	sb.tone = tone; sb.rtone = 0; sb.offset = (int32_t)rx - (int32_t)tx;
	sb.ssb = (uint8_t)vfo_ssb; sb.am = 0; sb.cw = (uint8_t)vfo_cw;
	sb.power = (uint8_t)power; sb.sq = rv.sq; sb.set = 1;
	if (name && name[0]) { strncpy(sat_b_name, name, sizeof sat_b_name - 1); sat_b_name[sizeof sat_b_name - 1] = 0; }
	else strcpy(sat_b_name, "SAT TX");
	radio_split_live(rx, tx, tone);
	side_view(&sb);
	changed = 1;
}

// ---- transmit ----
static int dec_mask;
// FM extras: the signalling decoders, MDC-1200 PTT ID, VOX, talk-permit tone, DTMF on the air
static int sig_dec, mdc_mode, vox_level, permit;	// mdc_mode: 0 off, 1 at the start, 2 at the end, 3 both
static uint16_t mdc_unit = 1;
static uint32_t dtmf_ms;
static int vox_on, vox_tx;
// 1.1.3: VOX can't hold the transmitter: after PTT was used during a VOX transmission, or one ran 60 s, VOX waits for
// the mic to go quiet (vox_hold) before it keys again; and five VOX transmissions in a row that each ended within 1.4 s
// (only the hang time: the mic level can't be read on this radio) turn VOX off with a message (vox_broken)
static int vox_hold, vox_short, vox_broken;
#ifdef WAVEX_VOX
static uint32_t vox_tx_ms;
#endif
int radio_vox_on(void) { return vox_on; }	// 1.5: VOX is listening (the status bar's VOX)
void radio_set_analog(int dec, int mdc, uint16_t unit, int vox, int talk_permit)
{
	if (vox != vox_level) { vox_broken = 0; vox_short = 0; vox_hold = 0; }
	sig_dec = dec; mdc_mode = mdc; mdc_unit = unit ? unit : 1; vox_level = vox; permit = talk_permit;
	dec_mask = (dec_mask & ~DEC_SIG) | (dec ? DEC_SIG : 0);
}
static void mdc_send(uint8_t arg)	// a burst on the carrier (blocking, 173 ms): 1200 / 1800 Hz at 1200 baud
{
	uint8_t t[26];
	mdc_tones(0x01, arg, mdc_unit, t);
	c7_tone(1200);
	uint32_t t0 = board_ticks();
	for (int b = 0; b < 208; b++) {
		c7_tone_freq(((t[b >> 3] >> (b & 7)) & 1) ? 1200 : 1800);
		uint32_t end = t0 + (uint32_t)(((uint64_t)(b + 1) * 84000000u) / 1200u);
		while ((int32_t)(board_ticks() - end) < 0) {}
	}
	c7_tone(0);
}
void radio_tick_dtmf_off(void) { if (dtmf_ms) { c7_dtmf(0, 0); dtmf_ms = 0; } }	// (the dialer's own timing)
int radio_dtmf(char key)		// while transmitting FM: the key's DTMF pair for 120 ms
{
	uint16_t lo, hi;
	if (!txing || digital_now() || !dtmf_pair(key, &lo, &hi)) return 0;
	c7_dtmf(lo, hi); dtmf_ms = 120;
	return 1;
}
static void permit_tone(void)		// two short beeps on the speaker before a digital transmission
{
	static int16_t f[160];
	for (int k = 0; k < 2; k++) {
		int hz = k ? 1500 : 1000;
		for (int i = 0; i < 160; i++) f[i] = (int16_t)(i < 120 ? (((i * hz * 2 / 8000) & 1) ? 6000 : -6000) : 0);
		voice_tone(f);
	}
	for (uint32_t t0 = board_ticks(); board_ticks() - t0 < 110u * 84000u;) {}
}

// EA7JRS (#76): the mic gain for FM and, when set apart, for the digital modes (Settings > FM > Mic gain TX / Mic digital TX)
static uint8_t mic_fm_db = 10, mic_dig_db = 0xFF;
void radio_mic(uint8_t fm_db, uint8_t dig_db) { mic_fm_db = fm_db; mic_dig_db = dig_db; if (!txing) c7_mic_gain(fm_db); }
int radio_ptt(int down)
{
	if (down && !txing) { tx_fm_only = 0; b_peek = 0; if (on_b && !dual_tx_b) b_back(1); }	// EA7JRS: dual watch: PTT on A, or on B while B is on the receiver (Dual TX); a fresh key-up, so the channel's real mode counts until the band plan decides
	if (down && !txing) { why = ""; c7_mic_gain(digital_now() && mic_dig_db != 0xFF ? mic_dig_db : mic_fm_db); }	// a new transmission: no leftover message (e.g. "Call update sent") when it ends
	if (!down) {
		ptt_again = 0;
		if (mic_dig_db != 0xFF) c7_mic_gain(mic_fm_db);	// (back to FM's: VOX listens with it)
		if (!txing) return 0;
		if (p25_tx == 1) { p25tx_stop(); p25_tx = 2; return 0; }	// the radio_tick finishes it
		if (p25_tx) return 0;
		if (nx_tx == 1) { nxdntx_stop(); nx_tx = 2; return 0; }
		if (nx_tx == 3) { ysftx_stop(); nx_tx = 4; return 0; }
		if (nx_tx == 5) { m17tx_stop(); nx_tx = 6; return 0; }
		if (nx_tx == 7) { dstartx_stop(); nx_tx = 8; return 0; }
		if (nx_tx) return 0;
		if (dmr_active()) { dmr_tx(0, 0, 0, 0, 0, 0); txing = 0; rv.tx = 0; changed = 1; return 0; }
		if (bursting) radio_burst(0);
		if (dtmf_ms) { c7_dtmf(0, 0); dtmf_ms = 0; }
		if (mdc_mode & 2) mdc_send(0x00);		// MDC-1200 PTT ID at the end
		vox_tx = 0; rv.vox = 0;
		if (rf_tx_tail()) delay_ms(180);		// DCS turn-off code: squelch tails close cleanly (1.2.1: from the FD6818)
		else if (roger) {			// ERROR 02: pre/post carrier margin so FM repeaters pass the full roger beep
			static const uint16_t pat[4][4][2] = {
				{ { 1600, 90 }, { 1100, 100 } },			// On (Short)
				{ { 1600, 160 }, { 1100, 210 } },			// Long
				{ { 900, 140 }, { 700, 180 } },			// Low
				{ { 1047, 110 }, { 1319, 110 }, { 1568, 110 }, { 2093, 180 } },	// Melody: C E G C
			};
			const uint16_t (*t)[2] = pat[(roger - 1) & 3];
			delay_ms(40);
			c7_tone_level(roger_lvl == 2 ? 0x50 : roger_lvl == 1 ? 0x90 : 0xFF);
			for (int i = 0; i < 4 && t[i][0]; i++) { c7_tone(t[i][0]); delay_ms(t[i][1]); }
			c7_tone(0);
			c7_tone_level(0xFF);
			delay_ms(90);
		}
		rf_tx_off();
		txing = 0; rv.tx = 0;
		tune();
		return 0;
	}
	// test4: PTT pressed again while the last digital over still sends its end: a new over follows it (until now the
	// press was lost and the radio went back to receive with PTT held)
	if (txing && (p25_tx == 2 || nx_tx == 2 || nx_tx == 4 || nx_tx == 6 || nx_tx == 8)) { ptt_again = 1; return 1; }
	if (txing) { if (vox_tx) { vox_tx = 0; rv.vox = 0; vox_hold = 1; changed = 1; } return 1; }	// 1.1.3: PTT takes over a VOX transmission
	if (scanning) radio_scan(0);
	// EA7JRS: Busy lock > Own code (2): busy only with the channel's own traffic. DMR: a call with this channel's colour
	// code (ETSI TS 102 361-1, 5.2.1.6, "polite to own colour code": another network's, or a plain carrier, is
	// talked over; the repeater's idle bursts are no call). FM: the squelch open (the channel's own tone, if it has
	// one). The other digital modes: as Carrier
	if (busylock == 2 && digital_now() == 1) { if (dmr_call.active && dmr_call.cc == rv.cc) { why = "Channel busy\n(own colour code)"; return 0; } }
	else if (busylock == 2 && !digital_now()) { if (rf.open) { why = "Channel busy"; return 0; } }
	else if (busylock && (rf.open || rf.carrier)) { why = "Channel busy"; return 0; }	// 1.2.1: a carrier with another tone is busy too
	if (vfo && vfo_ssb) { why = "SSB is receive only"; return 0; }
	if (vfo && vfo_am) { why = "AM is receive only"; return 0; }
	// EA7JRS (marine channels): channel 70 is for DSC alone, and a coast station's frequency is only heard
	if (!digital_now() && radio_tx_hz() == 156525000u) { why = "CH 70: DSC only\n(no voice)"; return 0; }
	if (vfo && mar_rxo && vfo_hz == mar_rxo) { why = "Receive only channel"; return 0; }
	if (!vfo && zone_chan(zone, idx)->am) { why = zone_chan(zone, idx)->am == 2 ? "SSB is receive only" : "AM is receive only"; return 0; }	// 1.1.3
	if (!vfo && !zone_chan(zone, idx)->tx) { why = "Receive-only channel\n(no TX frequency set)"; return 0; }
	{ int nk = next_kind, k = next_kind ? next_kind : digital_now() ? BP_DV : vfo && vfo_cw ? BP_CW : BP_FM, au = next_auto, fr = next_free;
	  next_kind = 0; next_auto = 0; next_free = 0;
	  if (!fr && !bandplan_voice_alert(radio_tx_hz(), radio_aprs_hz(), k, au, aprs_cfg.voice_alert) && !plan_ok(radio_tx_hz(), k, au)) return 0;	// (EA7JRS 2.1.53: Voice Alert on the APRS frequency)
	  // EA7JRS: a self-keyed FM tone or CW A1A -- the CW beacon, fox and ARTS (BP_TONE/BP_CW) and the EAI SOS ident and
	  // beep (exempt, fr) -- stays FM even on a DMR (or other digital) channel, so it can't key up a talk group (WaveX 1.8)
	  tx_fm_only = fr || nk == BP_TONE || nk == BP_CW || nk == BP_FM;
	}	// EA7JRS: the band plan (EAI exempt)
	// EA7JRS: outside the amateur bands of the region the radio is in, nothing goes out (rf.c); say so, not just "Out of
	// TX band" (the frequency may be one the radio sends on elsewhere: 440-450 MHz in the Americas, GMRS)
	if (tx_region && !tx_policy_ok(radio_tx_hz(), 0)) {	// (EA7JRS: by rf.c's rule, so that Settings > TX range counts)
		why = rf_tx_why(radio_tx_hz());	// (EA7JRS: which region and its bands, bug 38)
		tx_fm_only = 0;			// EA7JRS: this transmission never started
		return 0;
	}
	uint32_t hz = radio_tx_hz();
	uint16_t t = radio_tx_tone();
	int type = t & 0x8000 ? (t & 0x4000 ? 3 : 2) : t ? 1 : 0;
	if (dual) { b_peek = 0; dual_ms = 0; }	// 1.2: dual watch carries on after (it turned off: GitHub #25)
	if (digital_now() == 3 && trunk_on) { why = "Talking on a trunked system needs registration"; return 0; }
	if (digital_now() && permit) permit_tone();
	if (digital_now() == 3) {			// P25: the physical layer, voice from the IMBE encoder
		if (!saved.dmr_id) { why = "Set your radio ID (Contacts)"; return 0; }
		voice_stop();
		p25tx_cfg_t c = { p25_tx_nac, gw_once && gw_tg ? (uint16_t)gw_tg : p25_tx_tg, saved.dmr_id, 1, 2 };
		gw_once = 0;
		p25tx_start(&c);
		if (!phy_tx_begin(hz, power_now(), phy_dev(1800, 1), 0x5F, p25tx_chunk, p25tx_pcm)) {
			why = rf_tx_why(radio_tx_hz());
			tune();
			return 0;
		}
		p25_tx = 1; p25_rekeys = 0;
		txing = 1; tx_ms = 0; rv.tx = 1; rv.rx = 0; changed = 1;
		return 1;
	}
	if (digital_now() == 7 || digital_now() == 8) {	// M17 (Codec 2) / D-STAR (2400 MBE): our own codecs, the physical layer
		if (!saved.call[0]) { why = "Set your callsign (APRS app)"; return 0; }
		voice_stop();
		char cs[12]; int i = 0; for (; i < 9 && saved.call[i]; i++) cs[i] = saved.call[i]; cs[i] = 0;
		int m = digital_now() == 7;
		if (m) {
			if (share_gps && gps.fix) {	// EA7JRS: Share GPS: the position in the LSF's META (GNSS), as OpenRTX sends it
				m17_gnss_t g = { gps.lat_e5, gps.lon_e5, gps.alt_ok ? (int16_t)(gps.alt_dm / 10) : (int16_t)-32768, -1, -1, 2, 0 };
				if (gps.have_course) { g.course = (int16_t)((gps.course10 + 5) / 10 % 360); g.speed_kmh = (int16_t)((gps.speed_kmh10 + 5) / 10); }
				uint8_t meta[14]; m17_gnss_encode(meta, &g); m17tx_meta_gnss(meta);
			}
			m17tx_start(cs, gw_m17_dst(), saved.x[120] & 15);
		}
		else { char r1[9], r2[9]; int via = radio_dstar_via(r1, r2); dstar_tx_invert = saved.x[121] & 1; dstartx_start_via(cs, gw_dstar_ur(), via ? r1 : 0, via ? r2 : 0, "WaveX DM-32");
			if (share_gps) { char l[100]; if (aprs_dprs_line(l, sizeof l)) dstartx_gps(l); } }	// (EA7JRS: D-PRS)
		gw_once = 0;
		if (!phy_tx_begin(hz, power_now(), m ? phy_dev(2400, 2) : phy_dev(1200, 0), 0x5F, m ? m17tx_chunk : dstartx_chunk, m ? m17tx_pcm : dstartx_pcm)) {
			why = rf_tx_why(radio_tx_hz());
			tune();
			return 0;
		}
		nx_tx = m ? 5 : 7;
		txing = 1; tx_ms = 0; rv.tx = 1; rv.rx = 0; changed = 1;
		return 1;
	}
	if (digital_now() == 6) {			// YSF DN: AMBE+2 voice, the physical layer (C4FM wide, outer dev 2700 Hz)
		if (!codec_ready()) { why = "No voice codec installed"; return 0; }
		if (!saved.call[0]) { why = "Set your callsign (APRS app)"; return 0; }
		voice_stop();
		ysftx_cfg_t c; memset(&c, 0, sizeof c);
		for (int i = 0; i < 10 && saved.call[i]; i++) c.call[i] = saved.call[i];
		c.dgid = gw_dgid();
		c.vw = (uint8_t)radio_ysf_vw();	// 1.7: VW (full-rate) or DN
		if (share_gps && aprs_has_pos()) { c.gps = 1; aprs_my_pos(&c.lat, &c.lon); }	// EA7JRS: Share GPS: our position in C4FM, as a Yaesu
		ysftx_start(&c);
		if (!phy_tx_begin(hz, power_now(), phy_dev(2700, 3), 0x5F, ysftx_chunk, ysftx_pcm)) {
			why = rf_tx_why(radio_tx_hz());
			tune();
			return 0;
		}
		nx_tx = 3;
		txing = 1; tx_ms = 0; rv.tx = 1; rv.rx = 0; changed = 1;
		return 1;
	}
	if (digital_now() == 2 || digital_now() == 4) {	// NXDN: AMBE+2 voice, the physical layer
		// EA7JRS: no transmission with an ID that isn't yours (it went out as unit 1 with none set)
		if (!saved.nxdn_id) { why = "Set your NXDN ID\n(Contacts)"; return 0; }
		if (!codec_ready()) { why = "No voice codec installed"; return 0; }
		voice_stop();
		nxdntx_cfg_t c = { saved.nxdn_id, gw_once && gw_tg ? (uint16_t)gw_tg : radio_nxdn_tg(), 1,
				   (uint8_t)radio_nxdn_ran(), (uint8_t)(digital_now() == 4) };
		gw_once = 0;
		nxdntx_start(&c);
		if (!phy_tx_begin(hz, power_now(), digital_now() == 4 ? 2400 : 1050, 0x5F, nxdntx_chunk, nxdntx_pcm)) {
			why = rf_tx_why(radio_tx_hz());
			tune();
			return 0;
		}
		nx_tx = 1;
		txing = 1; tx_ms = 0; rv.tx = 1; rv.rx = 0; changed = 1;
		return 1;
	}
	if (digital_now()) {
		uint32_t tg = ch_tg();
		int grp = ch_group();
		if (call_dst) { tg = call_dst; grp = 0; }	// in a call: to that radio only
		if (gw_once && gw_tg) { tg = gw_tg; grp = 0; }	// a gateway command: a private call (4000 unlinks)
		gw_once = 0;
		if (!saved.dmr_id) { why = "Set your DMR ID (Contacts)"; return 0; }
		// Encryption to hide the meaning is not allowed on the amateur bands, nor on GMRS: clear only there. 1.2.1: GMRS
		// too (a factory-range build could send encrypted DMR on the GMRS channels)
		if (crypt_tx_on() && crypt_ham(hz)) {
			why = "No encryption on ham bands"; return 0;
		}
		dmr_set_gps(share_gps && gps.fix && !crypt_tx_on(), gps.lat_e5, gps.lon_e5);	// EA7JRS: GPS Info (not with privacy: it would go in the clear)
		if (!dmr_tx(1, hz, power_now(), tg ? tg : 9, grp, saved.dmr_id)) { why = rf_tx_why(radio_tx_hz()); return 0; }
		txing = 1; tx_ms = 0; rv.tx = 1; rv.rx = 0; changed = 1;
		return 1;
	}
	if (vfo && vfo_cw) { type = 0; rf_cw_next(1); }	// EA7JRS: CW (A1A): the carrier alone, keyed by radio_cw_key
	if (!rf_tx_on(hz, radio_wide(), power_now(), type, (uint16_t)(type >= 2 ? (t & 0x1FF) : t))) {
		why = rf_tx_why(radio_tx_hz());
		tx_fm_only = 0;			// EA7JRS: this transmission never started
		return 0;
	}
	txing = 1; tx_ms = 0; rv.tx = 1; rv.rx = 0;
	changed = 1;
	if ((mdc_mode & 1) && !(vfo && vfo_cw)) { delay_ms(60); mdc_send(0x80); }	// MDC-1200 PTT ID at the start
	if (tburst_on && !digital_now() && !(vfo && vfo_cw)) { radio_burst(1); delay_ms(500); radio_burst(0); }	// EA7JRS: a 1750 Hz tone burst to open the repeater
	return 1;
}
// EA7JRS: a Morse element: in Mode CW the carrier itself (A1A), else a 700 Hz tone on FM (MCW, as before)
void radio_cw_key(int down) { if (txing && vfo && vfo_cw) rf_cw_key(down); else c7_tone(down ? 700 : 0); }
void radio_burst(int on)
{
	if (!txing) return;
	bursting = on;
	c7_tone(on ? 1750 : 0);
}

// ---- memories ----
int radio_free_memory(void) { for (int i = 0; i < NMEM; i++) if (!saved.mem[i].used) return i; return -1; }
int radio_mem_add(const char *name, uint32_t rx, uint32_t tx, uint16_t rxt, uint16_t txt, int wide)	// a channel shared over the air
{
	int i = radio_free_memory();
	if (i < 0 || rx < 16000000 || rx > 1300000000) return 0;
	mem_t *m = &saved.mem[i];
	memset(m, 0, sizeof *m);
	strncpy(m->name, name, sizeof m->name - 1);
	m->rx = rx; m->tx = tx; m->rx_tone = rxt; m->tx_tone = txt; m->wide = (uint8_t)(wide != 0); m->used = 1;
	mem_build(); settings_dirty();
	return 1;
}
int radio_save_vfo(void)
{
	int i = radio_free_memory();
	if (i < 0) return 0;
	mem_t *m = &saved.mem[i];
	memset(m, 0, sizeof *m);
	char t[12], *p = t;
	uint32_t f = vfo_hz / 1000;		// the name: the frequency, "146.520"
	uint32_t mhz = f / 1000, k = f % 1000;
	if (mhz >= 100) *p++ = (char)('0' + mhz / 100);
	if (mhz >= 10) *p++ = (char)('0' + mhz / 10 % 10);
	*p++ = (char)('0' + mhz % 10); *p++ = '.';
	*p++ = (char)('0' + k / 100); *p++ = (char)('0' + k / 10 % 10); *p++ = (char)('0' + k % 10); *p = 0;
	strcpy(m->name, t);
	m->rx = vfo_hz; m->tx = radio_tx_hz(); m->rx_tone = vfo_rtone; m->tx_tone = vfo_tone; m->wide = vfo_wide; m->used = 1;
	mem_build();
	settings_dirty();
	int n = 0;
	for (int j = 0; j <= i; j++) n += saved.mem[j].used != 0;
	return n;
}
void radio_delete(int z, int i)
{
	if (z != ZONE_MEM || i >= mem_n) return;
	saved.mem[mem_slot[i]].used = 0;
	mem_build();
	settings_dirty();
	if (zone == ZONE_MEM && !vfo) { if (!mem_n) radio_select(0, 0); else { idx = idx % mem_n; tune(); } }
}
void radio_rename(int i, const char *name)	// a memory's name (the Channels app, #)
{
	if (i < 0 || i >= mem_n) return;
	mem_t *m = &saved.mem[mem_slot[i]];
	strncpy(m->name, name, sizeof m->name - 1); m->name[sizeof m->name - 1] = 0;
	mem_build(); settings_dirty(); view();
}
void radio_monitor(int on) { mon = on; changed = 1; }
// EA7JRS: broadcast FM (the separate chip) holds the main receiver. rf_mute silences the analog audio, but DMR and the
// other digital modes play through the HR_C7000, not that path, so they kept being heard under the FM radio. Stop the
// DMR receiver and the C7000 audio pump too; radio_hold(0) retunes the channel, which restarts them.
void radio_hold(int on) { hold = on; rf_mute(on); if (on) { if (dmr_active()) dmr_stop(); c7_audio_off(); } else tune(); }

// ---- recent: every signal heard (squelch opened), newest first ----
recent_t recent[NRECENT];
int recent_n;
static uint32_t heard_ms;
static int heard_on;
static void heard(int open, int dbm)
{
	if (open && !heard_on) {
		memmove(&recent[1], &recent[0], sizeof recent[0] * (NRECENT - 1));
		recent_t *r = &recent[0];
		memset(r, 0, sizeof *r);
		strncpy(r->name, rv.name, 12);	// (EA7JRS: side B's name while B is on the receiver: its own state)
		r->hz = rf.hz; r->hour = rv.hour; r->minute = rv.minute; r->day = rv.day; r->month = rv.month; r->dbm = (int16_t)dbm;
		if (recent_n < NRECENT) recent_n++;
		heard_on = 1; heard_ms = 0;
	} else if (open) {
		heard_ms += 20;
		if (dbm > recent[0].dbm) recent[0].dbm = (int16_t)dbm;
		recent[0].secs = (uint16_t)(heard_ms / 1000);
	} else if (heard_on) heard_on = 0;
}

// ---- the signal meter: S0..S9 in 6 dB steps, S9 = -93 dBm, then +10, +20, +30 dB ----
static uint8_t level_of(int dbm)
{
	if (dbm <= -93) { int s = (dbm + 147) / 6; return (uint8_t)(s < 0 ? 0 : s); }
	int l = 9 + (dbm + 93) / 10;
	return (uint8_t)(l > 15 ? 15 : l);	// APRS+: up to S9+60, as the APRS LoRa+ meter (was +30)
}


// ---- scan ----
static uint32_t scan_ms, scan_on_ms;
static int scan_heard, scan_dbm, scan_mode;
void radio_scan_mode(int m) { scan_mode = m; }
// The scan listens on plain FM (the noise squelch works there; the digital set-ups keep it open all the time) and
// starts the channel's own decoder only once something is heard
static void scan_peek(void)
{
	uint32_t hz = vfo ? vfo_hz : zone_chan(zone, idx)->rx;
	tap_stop();
	if (dmr_active()) dmr_stop();
	rf_tune(hz, 1, 0);
	rf.hz = hz;
	view();
}
// Locked out of the scan until power-off (* while scanning: a busy channel that isn't wanted)
#define NLOCK 32
static uint32_t lock_hz[NLOCK]; static int nlock, scan_dir = 1;
static int locked_out(uint32_t hz) { for (int i = 0; i < nlock; i++) if (lock_hz[i] == hz) return 1; return 0; }
int radio_scan_lockouts(void) { return nlock; }
static void scan_next(void);
void radio_scan_skip(int dir) { if (!scanning) return; scan_dir = dir; scan_ms = 0; scan_heard = 0; scan_next(); }
static int lock_z = -1, lock_i;		// the channel * locked out last (-1: none, or the VFO)
void radio_scan_lockout(void)		// this one out until power-off, and on to the next
{
	if (!scanning) return;
	uint32_t hz = rx_now();
	lock_z = vfo ? -1 : zone; lock_i = idx;
	if (!locked_out(hz)) { if (nlock < NLOCK) lock_hz[nlock++] = hz; else lock_hz[NLOCK - 1] = hz; }
	radio_scan_skip(scan_dir);
}
void radio_scan_unlock_all(void) { nlock = 0; }
// 1.3: left out of scans for good. The WaveX zone's NOAA channels (4..10) start out that way: what is saved is the
// difference from that start (saved.x[20..24], a bit a channel)
static const uint8_t wx_skip0[5] = { 0xF0, 0x07, 0, 0, 0 };
int radio_chan_skip(int z, int i)
{
	if (i < 0 || i >= zone_len(z)) return 0;
	if (z == 0) return i < 40 && ((saved.x[20 + (i >> 3)] ^ wx_skip0[i >> 3]) >> (i & 7) & 1);
	if (z == ZONE_MEM) return (saved.mem[mem_slot[i]].used & 2) != 0;
	if (zone_is_mine(z)) return zone_chan(z, i)->skip;
	return 0;
}
int radio_chan_skip_set(int z, int i, int on)
{
	if (i < 0 || i >= zone_len(z)) return 0;
	if (z == 0 && i < 40) {
		if (radio_chan_skip(z, i) != (on != 0)) { saved.x[20 + (i >> 3)] ^= (uint8_t)(1u << (i & 7)); settings_dirty(); }
		return 1;
	}
	if (z == ZONE_MEM) {
		mem_t *m = &saved.mem[mem_slot[i]];
		m->used = (uint8_t)(on ? 3 : 1); mem_ch[i].skip = on != 0; settings_dirty();
		return 1;
	}
	if (zone_is_mine(z)) { chan_t c = *zone_chan(z, i); if (c.skip == (on != 0)) return 1; c.skip = on != 0; return chans_set(zone_mine_index(z), i, &c); }
	return 0;
}
int radio_scan_skip_last(void) { int z = lock_z; lock_z = -1; return z >= 0 && radio_chan_skip_set(z, lock_i, 1); }
static void scan_step_channel(void);
static void scan_next(void)
{
	for (int tries = 0; tries < 2000; tries++) {	// past locked-out ones (a whole zone locked out: stops trying)
	if (vfo) {
		uint32_t lo, hi;
		if (vfo_hz < 137000000) { lo = 108000000; hi = 137000000; }
		else if (vfo_hz < 174000000) { lo = 137000000; hi = 174000000; }
		else if (vfo_hz < 400000000) { lo = 174000000; hi = 400000000; }
		else if (vfo_hz < 480000000) { lo = 400000000; hi = 480000000; }
		else { lo = 480000000; hi = rf_rx_max(); }
		vfo_hz = step_apply(vfo_hz, step_hz, scan_dir);
		if (vfo_hz >= hi) vfo_hz = lo; else if (vfo_hz < lo) vfo_hz = hi - step_hz;
	} else scan_step_channel();
	if (!locked_out(rx_now()) && (vfo || !radio_chan_skip(zone, idx))) break;
	}
	scan_peek();
}
void radio_scan(int on) { scanning = on; scan_ms = 0; scan_heard = 0; if (on) scan_peek(); else tune(); }

// ---- dual watch: a look at side B every 300 ms while A is quiet ----
void radio_dual(int on) { if (!on) { b_back(0); tri_hz = 0; } dual = on; b_peek = 0; dual_ms = 0; b_dry = 0; tune(); view(); }
// EA7JRS: leaving the marine / aviation / satellite app -- drop the dual watch AND clear VFO B's stored state, so the
// app's guard / watch / uplink does not linger on side B after the app is closed (it was only turned off, not cleared)
void radio_dual_clear(void)
{
	radio_dual(0);			// B off the receiver, dual watch off
	if (sb_app_set) { sb = sb_app; sb_app_set = 0; }	// put VFO B back as it was before the app took it over (if it did)
	sat_b_name[0] = 0; tri_hz = 0;
	view();
}
// EA7JRS (issue #88: SSTV heard on other radios, not here): while an app decodes the FM audio, the receiver stays in FM
// on its frequency: a VFO left in DMR or another digital mode took the audio (the modem has the receiver), and dual
// watch or a scan hopping away turned the decoders off. All back as they were when the app closes
void radio_force_fm(int on)
{
	on = on != 0;
	if (on == force_fm) return;
	force_fm = on;
	if (on) { if (scanning) radio_scan(0); fm_was_dual = dual; if (dual) { b_back(0); dual = 0; } }
	else if (fm_was_dual) { dual = 1; b_peek = 0; dual_ms = 0; }
	tune(); view();
}

// ---- band scope: one sample per tick ----
int16_t scope_dbm[SCOPE_N];
static int scope_on, scope_i, scope_passes;
static uint32_t sc_center, sc_step;
uint32_t scope_center(void) { return sc_center; }
uint32_t scope_step(void) { return sc_step; }
int scope_pass(void) { return scope_passes; }
static uint32_t scope_clamp(int64_t hz)
{
	int64_t hi = (int64_t)rf_rx_max();
	return (uint32_t)(hz < 16000000LL ? 16000000LL : hz > hi ? hi : hz);
}
static uint32_t scope_hz(int i) { return scope_clamp((int64_t)sc_center + (int64_t)(i - SCOPE_N / 2) * (int64_t)sc_step); }
void scope_start(uint32_t center, uint32_t step)
{
	sc_center = scope_clamp((int64_t)center); sc_step = step; scope_on = 1; scope_i = 0; scope_passes = 0;
	for (int i = 0; i < SCOPE_N; i++) scope_dbm[i] = -160;
	rf_mute(1);
	rf_scope_bw(step);
	rf_quick_tune(scope_hz(0));
}
void scope_listen(uint32_t hz)
{
	scope_on = 0;
	rf_tune(scope_clamp((int64_t)hz), sc_step >= 15000, 0);
	rf_mute(0);
}
void scope_resume(void)
{
	scope_on = 1; scope_i = 0;
	rf_mute(1);
	rf_scope_bw(sc_step);
	rf_quick_tune(scope_hz(0));
}
void scope_stop(void) { if (scope_on) { scope_on = 0; rf_mute(hold); tune(); } else { rf_mute(hold); tune(); } }
void radio_retune(void) { if (!txing && !scope_on) tune(); }	// 1.5: the receiver set up again (Hunt's attenuator off)

// ---- decoders: the receive audio to APRS and POCSAG while their apps are open (APRS also on 144.390) ----
void radio_tone_find(int on)		// listen for the tone (no voice meanwhile)
{
	on = on != 0;
	if (on == tonefind_on) return;
	tonefind_on = on;
	if (on) { rf_decode(0); tonefind_reset(); }
	tune();
}
// EA7JRS: SELCALL app open/close (RX), and send a 5-tone sequence on air (TX)
void radio_selcall(int on, int std)
{
	on = on != 0;
	if (on && std >= 0 && std != sc_std) { sc_std = (uint8_t)std; if (selcall_on) selcall_rx_init(&sc_rx, sc_std); }	// the receiver changes too, the app open
	if (on == selcall_on) return;
	selcall_on = on;
	if (on) { rf_decode(0); selcall_rx_init(&sc_rx, sc_std); }
	tune();
}
int radio_selcall_send(int std, const char *digits)
{
	uint16_t f[SELCALL_MAXLEN], d[SELCALL_MAXLEN];
	int n = selcall_encode(std, digits, f, d, SELCALL_MAXLEN);
	if (n <= 0) return 0;
	if (rv.mode) return 0;			// FM only
	if (!radio_ptt(1)) return 0;
	delay_ms(60);				// a short carrier before the tones
	c7_tone(f[0]);
	for (int i = 0; i < n; i++) { c7_tone_freq(f[i]); delay_ms(d[i]); }
	c7_tone(0);
	delay_ms(60);
	radio_ptt(0);
	return 1;
}
static int64_t wt_e2, wt_d2; static int32_t wt_peak; static uint32_t wt_n, wt_ms;
static void wtap_count(const int16_t *b, int n)
{
	static int16_t last;
	for (int i = 0; i < n; i++) {
		int32_t v = b[i], d = v - last; last = b[i];
		wt_e2 += (int64_t)v * v; wt_d2 += (int64_t)d * d;	// d: a first difference, the high end of the band raised
		if (v < 0) v = -v;
		if (v > wt_peak) wt_peak = v;
	}
	wt_n += (uint32_t)n; radio_wtap.samples += (uint32_t)n;
}
static uint32_t isqrt64(uint64_t x) { uint64_t r = 0, b = 1ull << 62; while (b > x) b >>= 2; while (b) { if (x >= r + b) { x -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (uint32_t)r; }
static void wtap_second(uint32_t ms)	// once a second: the rate, the halves lost, the level and the share above ~3 kHz
{
	if ((wt_ms += ms) < 1000) return;
	radio_wtap.rate = (uint32_t)((uint64_t)wt_n * 1000u / wt_ms);
	radio_wtap.lost = c7_tap_lost - radio_wtap.lost0;
	radio_wtap.rms = wt_n ? isqrt64((uint64_t)(wt_e2 / wt_n)) : 0;
	radio_wtap.peak = (uint32_t)wt_peak;
	// a white band to f gives d^2 / v^2 about 2 - 2 sinc(f): with the energy all under 3 kHz at 32 kHz, under 0.3;
	// spread to 9-10 kHz, about 1 to 1.5. Shown x100
	radio_wtap.hf = wt_e2 ? (uint32_t)((uint64_t)wt_d2 * 100u / (uint64_t)wt_e2) : 0;
	radio_wtap.secs++;
	wt_e2 = wt_d2 = 0; wt_peak = 0; wt_n = 0; wt_ms = 0;
}
// EA7JRS (TETRA phase 2): M17Forge's TETRA receiver (src/tetra) on the 32 kHz tap, from Radio check's Wide tap page.
// Its state (7.7 KB) lives in fsk4.c's ring, free while no 4FSK mode runs. The tap's scale and equalizer as M17Forge
// measured them on a classic-section DM-32UV (boards/dm32/radio_dm32.c, MIT, The RadioFoundry Authors): the inverse of
// the path to 9 kHz, upside down, 1200 counts/kHz after it. The voice needs ETSI's tables (the installer puts them in)
static const int16_t tetra_eq[16] = { 691, -2510, 4512, -4832, 2921, 3821, -13069, 17, 3362, -3634, 3119, -1440, 297, 285, -305, 128 };
static uint32_t tr_ms; static int16_t tr_pcm[160]; static int tr_pcm_n;
uint16_t radio_tetra_scale = 1200;	// counts/kHz, Radio check can move it
static void tetra_tune(void *ctx, uint32_t hz) { (void)ctx; if (rf_retune_hz(hz)) { radio_wtap.hz = hz; rf.hz = hz; } }	// a call on another carrier
static void tetra_pcm(void *ctx, const int16_t pcm[TETRA_PCM_SAMPLES])	// 240 samples a call; voice_out takes 160
{
	(void)ctx;
	for (int i = 0; i < TETRA_PCM_SAMPLES; i++) { tr_pcm[tr_pcm_n++] = pcm[i]; if (tr_pcm_n == 160) { if (voice_room()) voice_out(tr_pcm); tr_pcm_n = 0; } }
}
static void tetra_open(uint32_t hz)
{
	uint32_t n; void *w = fsk4_borrow(&n);
	if (n < sizeof(tetra_rx_t)) { tr = 0; return; }
	tr = (tetra_rx_t *)w; tr_ms = 0; tr_pcm_n = 0;
	if (!tetra_rx_open(tr, 32000, radio_tetra_scale, tetra_eq, 16, tetra_tune, 0)) { tr = 0; return; }
	tetra_rx_roam(tr, false);		// stays on the frequency it was given (calls on other carriers are still followed)
	radio_wtap.voice = tetra_rx_voice(tr, tetra_tables_room(), tetra_pcm, 0);
	if (radio_wtap.voice) voice_init();
	tetra_rx_start(tr, hz, 0);
}
static void tetra_view_now(void)
{
	if (radio_tetra_demo_groups) return;	// sim: the demo fills radio_wtap itself
	if (!tr) return;
	tetra_view_t v; tetra_rx_view(tr, &v);
	radio_wtap.lock = tetra_rx_locked(tr); radio_wtap.quality = v.quality; radio_wtap.cell = v.cell;
	radio_wtap.mcc = v.mcc; radio_wtap.mnc = v.mnc; radio_wtap.la = v.la; radio_wtap.cc = v.cc; radio_wtap.main_hz = v.main_hz;
	radio_wtap.air_enc = v.air_enc; radio_wtap.ssi = v.ssi; radio_wtap.party = v.party; radio_wtap.enc = v.enc; radio_wtap.playing = v.playing;
	radio_wtap.good = tr->dl.crc_good; radio_wtap.bad = tr->dl.crc_bad;
	radio_wtap.filter = v.filter; radio_wtap.key = v.key; radio_wtap.key_bad = v.key_bad; radio_wtap.marks = v.marks;
	if (v.cell && v.mcc) {	// (phase 4) apply the network's stored key the first time we see it
		uint32_t net = (uint32_t)v.mcc << 16 | v.mnc;
		if (net != tet_applied) { tet_applied = net; int alg = 0; uint8_t ck[10];
			if (radio_tetra_key_get(v.mcc, v.mnc, &alg, ck) && alg) radio_tetra_key(alg, ck); }
	}
}
// EA7JRS (TETRA phase 3): the app's window onto the receiver tr (running while the TETRA app or the test page is open)
const tetra_heard_t *radio_tetra_demo_groups; int radio_tetra_demo_n;	// sim only (tetrademo); firmware leaves them 0
// EA7JRS (TETRA phase 4): the SCKs kept per network in xplus (survive power-off), the frequency memories, and the
// country for an MCC. A key is applied to the receiver by itself when its network is received (tetra_view_now).
static uint8_t *tet_key(int i) { return xplus() + XP_TETKEY + i * XP_TETKEY_LEN; }	// MCC u16, MNC u16, alg u8, key[10]
static int tet_find(uint16_t mcc, uint16_t mnc)	// the slot for this network, or -1
{
	for (int i = 0; i < XP_TETKEY_N; i++) { uint8_t *k = tet_key(i);
		if (k[4] && (uint16_t)(k[0] | k[1] << 8) == mcc && (uint16_t)(k[2] | k[3] << 8) == mnc) return i; }
	return -1;
}
void radio_tetra_key_save(uint16_t mcc, uint16_t mnc, int alg, const uint8_t *ck)
{
	int i = tet_find(mcc, mnc);
	if (i < 0) { for (i = 0; i < XP_TETKEY_N; i++) if (!tet_key(i)[4]) break; if (i == XP_TETKEY_N) i = 0; }	// a free slot, else the first
	uint8_t *k = tet_key(i);
	if (alg && ck) { k[0] = mcc & 255; k[1] = mcc >> 8; k[2] = mnc & 255; k[3] = mnc >> 8; k[4] = (uint8_t)alg; for (int j = 0; j < 10; j++) k[5 + j] = ck[j]; }
	else k[4] = 0;	// delete
	xplus_later();
	radio_tetra_key(alg, alg && ck ? ck : 0);	// apply now
	tet_applied = 0xFFFFFFFFu;	// make the auto-apply re-evaluate
}
int radio_tetra_key_get(uint16_t mcc, uint16_t mnc, int *alg, uint8_t *ck)	// 1: there is one
{
	int i = tet_find(mcc, mnc); if (i < 0) return 0;
	uint8_t *k = tet_key(i); if (alg) *alg = k[4]; if (ck) for (int j = 0; j < 10; j++) ck[j] = k[5 + j]; return 1;
}
uint32_t radio_tetra_mem(int i) { if (i < 0 || i >= XP_TETMEM_N) return 0; uint8_t *m = xplus() + XP_TETMEM + i * 4; return (uint32_t)m[0] | m[1] << 8 | m[2] << 16 | (uint32_t)m[3] << 24; }
void radio_tetra_mem_set(int i, uint32_t hz) { if (i < 0 || i >= XP_TETMEM_N) return; uint8_t *m = xplus() + XP_TETMEM + i * 4; m[0] = hz & 255; m[1] = hz >> 8; m[2] = hz >> 16; m[3] = hz >> 24; xplus_later(); }
#include "tetra/mcc.inc"	// EA7JRS: the MCC -> country table, generated from ITU-T E.212
const char *radio_tetra_country(uint16_t mcc)
{
	int lo = 0, hi = (int)(sizeof tet_mcc / sizeof tet_mcc[0]) - 1;
	while (lo <= hi) { int m = (lo + hi) / 2; if (tet_mcc[m].mcc == mcc) return tet_mcc[m].c; if (tet_mcc[m].mcc < mcc) lo = m + 1; else hi = m - 1; }
	return 0;
}
int radio_tetra_running(void) { return tr != 0 || radio_tetra_demo_groups != 0; }
int radio_tetra_group(int i, tetra_heard_t *g) { if (radio_tetra_demo_groups) { if (i < radio_tetra_demo_n) { *g = radio_tetra_demo_groups[i]; return 1; } return 0; } return tr ? tetra_rx_group(tr, (uint8_t)i, g) : 0; }
void radio_tetra_mark(uint32_t ssi, int on) { if (tr) tetra_rx_mark(tr, ssi, on != 0); }
void radio_tetra_filter(int on) { if (tr) tetra_rx_filter(tr, on != 0); radio_wtap.filter = (uint8_t)(on != 0); }
void radio_tetra_private(int on) { if (tr) tetra_rx_private(tr, on != 0); }
void radio_tetra_key(int alg, const uint8_t *ck) { if (tr) tetra_rx_key(tr, (tetra_tea_t)alg, ck); }	// ck NULL: none
void radio_tetra_search(void) { if (tr && radio_wtap.hz) { tetra_rx_start(tr, radio_wtap.hz, tr_ms); } }	// look again from here
void radio_tetra_tune(uint32_t hz) { if (tr && hz >= 300000000u && hz <= 470000000u) { if (rf_retune_hz(hz)) { radio_wtap.hz = hz; rf.hz = hz; } tetra_rx_start(tr, hz, tr_ms); } }
void radio_wide_test(int on) { on = on != 0; if (on != wtap_on) { wtap_on = on; if (on) rf_decode(0); tune(); } }	// EA7JRS (TETRA phase 1)
void radio_b406(int on) { on = on != 0; if (on != b406_on) { b406_on = on; if (on) rf_decode(0); tune(); } }	// EA7JRS
void radio_dsc(int on) { on = on != 0; if (on != dsc_on) { dsc_on = on; if (on) rf_decode(0); tune(); } }	// EA7JRS
void radio_ssdv(int baud) { if (baud != ssdv_baud) { ssdv_baud = baud; if (baud) rf_decode(0); tune(); } }	// 0 off; 4800 / 2400 (EA7JRS)
void radio_decoders(int mask)
{
	dec_mask = mask | (sig_dec ? DEC_SIG : 0);
	int p = (mask & DEC_PAGER) != 0;	// the Pager app takes the flat audio while it is open
	if (p != pager_on) { pager_on = p; if (p) rf_decode(0); tune(); }
}
static void text_send_now(void)		// the queued text packet(s) on the physical layer
{
	uint32_t hz = radio_tx_hz();
	phy_data_burst();	// text bursts go where FM may
	if (phy_tx_begin(hz, power_now(), wxtext_dev(), 0x5F, wxtext_chunk, 0)) { text_tx = 1; txing = 1; rv.tx = 1; changed = 1; radio_auto_tx_note("WaveX text", hz); }
	else { wxtext_refused(); why = rf_tx_why(radio_tx_hz()); changed = 1; }
}
// EA7JRS: send the SSDV image kept in flash (the last received, or one loaded by the web installer) on the same FSK
// physical layer as D-STAR (2 levels, +/-1.2 kHz, 4800 Bd). The packets go out as the APRS LoRa+ tracker sends them, so
// the tracker and the app receive the image. 1: transmitting; 0: nothing to send or the channel refuses (why is set).
int radio_ssdv_tx(void)
{
	if (ssdvtx_count() <= 0) return 0;		// no image in flash
	uint32_t hz = radio_tx_hz();
	ssdvtx_start();
	ssdv_baud = 0; rf_decode(0);			// drop the receive tap while we transmit
	phy_data_burst();
	if (phy_tx_begin(hz, power_now(), phy_dev(1200, 0), 0x5F, ssdvtx_chunk, 0)) {
		ssdv_tx = 1; txing = 1; rv.tx = 1; changed = 1; radio_auto_tx_note("SSDV", hz);
		return 1;
	}
	why = rf_tx_why(hz); changed = 1;
	return 0;
}

// ---- 1.1: scan all your zones, a priority channel, the battery saver, the weather alert watch ----
static int scan_all, prio_on, saver_on, wxa_on, wxa_alert, wxa_hz;
static int prio_z = -1, prio_i, prio_look, wxa_look;
static uint32_t look_ms = 1000;	// 1.1.3: awake time since the last nap (the saver's look)
static uint32_t prio_ms, idle_ms, nap_ms, wxa_ms, wxa_pick_ms = 0xFFFFFFFF, wxa_prev_hz; static int wxa_prev_vfo;
void radio_set_scan_all(int on) { scan_all = on; }
void radio_set_prio_watch(int on) { prio_on = on; prio_ms = 0; }
void radio_set_prio(int z, int i)
{
	prio_z = z; prio_i = i;
	saved.x[123] = (uint8_t)(z + 1); saved.x[124] = (uint8_t)i; saved.x[125] = (uint8_t)(i >> 8); settings_dirty();
}
int radio_prio(int *z, int *i) { if (prio_z < 0 || prio_z >= zone_count() || prio_i >= zone_len(prio_z)) return 0; if (z) *z = prio_z; if (i) *i = prio_i; return 1; }
void radio_set_saver(int on) { saver_on = on; if (!on && rf_napping()) { rf_sleep(0); tune(); } }
void radio_set_wxalert(int on) { wxa_on = on; wxa_ms = 0; }
// SAME (same.c, Copyright (C) 2026 Manuel - EA7JRS): a header for you starts the alert as the 1050 Hz tone does; one
// for somewhere else keeps the tone after it quiet
static uint32_t wxa_quiet;
void radio_wx_quiet(uint32_t ms) { wxa_quiet = ms; }
static int noaa_ch(uint32_t hz) { return hz >= 162400000 && hz <= 162550000 && (hz - 162400000) % 25000 == 0; }
int radio_peek(uint32_t hz)
{
	if (rf.open || txing || scanning || dual || digital_now()) return -200;
	rf_quick_tune(hz); delay_ms(30); int d = rf_level(); tune();
	return d;
}
int radio_wx_alert(void) { return wxa_alert; }
#ifdef WASM
void radio_demo_wx_alert(int hz) { wxa_hz = hz; wxa_alert = 1; wxa_prev_vfo = vfo; wxa_prev_hz = vfo_hz; vfo = 1; vfo_hz = (uint32_t)hz; vfo_dmr = 0; tune(); view(); changed = 1; }
#endif
uint32_t radio_wx_alert_hz(void) { return (uint32_t)wxa_hz; }
void radio_wx_alert_dismiss(void) { if (!wxa_alert) return; wxa_alert = 0; mon = 0; an_1050_ms = 0; dec_mask = (dec_mask & ~DEC_SIG) | (sig_dec ? DEC_SIG : 0); vfo = wxa_prev_vfo; vfo_hz = wxa_prev_hz; wxa_ms = 0; tune(); view(); changed = 1; }
void radio_wx_alert_start(uint32_t hz)
{
	if (wxa_alert || !noaa_ch(hz)) return;
	wxa_look = 0; wxa_alert = 1; wxa_hz = (int)hz; mon = 1; wxa_prev_vfo = vfo; wxa_prev_hz = vfo_hz; vfo = 1; vfo_hz = hz; vfo_dmr = 0; tune(); view(); changed = 1;
}
void radio_wake(void)			// a key: awake now, and the idle timer starts again
{
	idle_ms = 0;
	if (rf_napping()) { rf_sleep(0); tune(); }
}
static const uint32_t noaa_hz[7] = { 162400000, 162425000, 162450000, 162475000, 162500000, 162525000, 162550000 };
// the next channel for a scan of every one of your zones (and the codeplug's): past the end of one, the next zone
// 1.3: Settings > Scan: 0 this zone; 1 "My zones": the Memories and every zone of yours (and the old radio's), from
// whichever zone the scan starts in (it worked only from one of your zones before, and left the Memories out);
// 2 "All zones": the WaveX zone (unless Settings hides it) and the Repeaters too
// 1.3: with zones in channel mode (the ZONES app's ticks), "My zones" is those: one list of the zones in use
void radio_scan_zone0(int shown) { zone0_hidden = !shown; }
static int scan_ring(int z)
{
	if (zone_len(z) <= 0) return 0;
	if (scan_all == 1 && radio_zone_ch_count()) return ch_ring(z);
	return z == ZONE_MEM || z >= 3 || (scan_all == 2 && (z != 0 || zone0_shown));
}
static void scan_step_channel(void)
{
	int n = zone_len(zone);
	if (n < 1) return;
	if (!scan_all) { idx = scan_dir > 0 ? (idx + 1) % n : (idx + n - 1) % n; return; }
	idx += scan_dir;
	if (idx >= 0 && idx < n) return;
	int zc = zone_count(), z = zone;
	for (int k = 0; k < zc; k++) {			// the next zone of the ring this way (this one again if it is the only one)
		z = scan_dir > 0 ? (z + 1) % zc : (z + zc - 1) % zc;
		if (scan_ring(z)) break;
	}
	if (!scan_ring(z)) z = zone;			// nothing in the ring: round this zone
	zone = z; idx = scan_dir > 0 ? 0 : zone_len(z) - 1;
}
// what an idle tick does first (1: this tick is spent): naps, weather looks, priority looks
static int idle_extra(uint32_t dt)
{
	wxa_quiet = wxa_quiet > dt ? wxa_quiet - dt : 0;
	if (rf_napping()) {			// battery saver: asleep 300 ms, then a look
		nap_ms += dt;
		if (nap_ms < 300) return 1;
		rf_sleep(0); tune(); nap_ms = 0; look_ms = 0;
		return 1;			// (the first reading after waking is left out)
	}
	if (wxa_look) {				// a weather look: 400 ms on the strongest NOAA channel, the tone detector listening
		wxa_ms += dt;
		if (an_1050_ms >= 200 && !wxa_quiet) { wxa_look = 0; wxa_alert = 1; mon = 1; wxa_prev_vfo = vfo; wxa_prev_hz = vfo_hz; vfo = 1; vfo_hz = (uint32_t)wxa_hz; vfo_dmr = 0; tune(); view(); changed = 1; return 1; }
		if (wxa_ms >= 400 && !(same_busy() && wxa_ms < 20000)) { wxa_look = 0; wxa_ms = 0;	// (a SAME header coming in: listen on, up to 20 s)
			 dec_mask = (dec_mask & ~DEC_SIG) | (sig_dec ? DEC_SIG : 0); tune(); }
		return 1;
	}
	if (prio_look) {			// a priority look: the channel tuned last tick, heard or not
		prio_look = 0;
		rf_poll(rv.sq);
		if (rf.open) { radio_select(prio_z, prio_i); why = "Priority channel"; changed = 1; }
		else tune();
		return 1;
	}
	// 1.2.1: a carrier whose tone or code isn't found (yet) keeps the receiver awake: a code needs 0.3-0.5 s, more than
	// the 160 ms look between two naps
	int quiet = !rf.open && !rf.carrier && !mon && !dual && !txing && !digital_now() && !wxa_alert;
	if (!quiet) { idle_ms = 0; return 0; }
	idle_ms += dt;
	if (look_ms < 1000) look_ms += dt;
	if (prio_on && !vfo && radio_prio(0, 0) && !(zone == prio_z && idx == prio_i) && (prio_ms += dt) >= 2000) {
		prio_ms = 0; prio_look = 1; rf_quick_tune(zone_chan(prio_z, prio_i)->rx); return 1;
	}
	if (wxa_on && (wxa_ms += dt) >= 5000) {
		wxa_ms = 0;
		if (wxa_pick_ms >= 1800000) {	// the strongest NOAA station, chosen now and every half hour
			int best = -200; wxa_pick_ms = 0;
			for (int i = 0; i < 7; i++) { rf_quick_tune(noaa_hz[i]); delay_ms(30); int d = rf_level(); if (d > best) { best = d; wxa_hz = (int)noaa_hz[i]; } }
			tune();
		}
		if (wxa_hz) { an_1050_ms = 0; rf_tune((uint32_t)wxa_hz, 1, 0); dec_mask |= DEC_SIG; wxa_look = 1; return 1; }
	}
	if (wxa_pick_ms < 0xFFFFFF00u) wxa_pick_ms += dt;
	// 1.1.3: 160 ms awake after each nap, so the squelch gets its readings. It went back to sleep on the very next tick
	// (idle_ms was still past 10 s): with the saver on, the radio never looked and heard nothing until a key was pressed
	if (saver_on && idle_ms >= 10000 && !scanning && look_ms >= 160) { rf_sleep(1); nap_ms = 0; return 1; }
	return 0;
}
// 1.1.3: the APRS frequency from Settings (144.800 MHz in Region 1: GitHub #15), was always 144.390
static uint32_t aprs_freq = 144390000, pager_bg_hz;
void radio_set_pager_hz(uint32_t hz) { pager_bg_hz = hz; }
static int is_pager_hz(uint32_t hz)	// DAPNET VHF/UHF, P2000 FLEX, or user's configured pager frequency
{
	if (!hz) return 0;
	return hz == pager_bg_hz || hz == 144862500u || hz == 144937500u || hz == 169650000u || hz == 438025000u || hz == 439987500u;
}
// EA7JRS: Settings > APRS modem: FSK 4800 on its own frequency (UHF), for the APRS LoRa+ trackers' FSK profile at
// 4.8 kbps and 1.2 kHz deviation: the APRS app then listens and sends there in FSK (the tap, the physical layer)
void radio_set_aprs_fsk(int on, uint32_t hz) { int was = aprs_fsk && fsk_hz; uint32_t old = fsk_hz; aprs_fsk = on && hz; fsk_hz = hz; if ((was != (aprs_fsk != 0) || (aprs_fsk && old != fsk_hz)) && r_up) tune(); }
void radio_set_aprs_off(int off) { if ((off != 0) != aprs_off) { aprs_off = off != 0; if (r_up) tune(); } }	// EA7JRS: the APRS modem off
int radio_aprs_off(void) { return aprs_off; }
int radio_aprs_fsk(void) { return aprs_fsk; }
static uint32_t aprs_rf(void) { return aprs_fsk ? fsk_hz : aprs_freq; }	// where the APRS app is
// EA7JRS: APRS through a satellite. While the SAT app follows one of the digipeaters on 145.825 (the ISS, SONATE-2,
// NO-44), its uplink, with the Doppler shift, is the APRS frequency: beacons, messages and acks go up to it, with the
// path ARISS (aprs.c). The frequency of Settings is kept aside and comes back when the tracking ends
static uint32_t aprs_user_hz;		// the APRS frequency of Settings while a satellite has its place; 0: none has
static int aprs_sat_band(uint32_t hz) { return hz >= 145820000u && hz <= 145830000u; }	// 145.825 and its Doppler (3.5 kHz at most)
void radio_aprs_sat(uint32_t up_hz)
{
	if (up_hz && aprs_sat_band(up_hz)) { if (!aprs_user_hz) aprs_user_hz = aprs_freq; aprs_freq = up_hz; }
	else if (aprs_user_hz) { aprs_freq = aprs_user_hz; aprs_user_hz = 0; }
}
int radio_aprs_on_sat(void) { return !aprs_fsk && aprs_sat_band(aprs_freq); }	// (also with 145.825 picked in APRS setup)
void radio_set_aprs_hz(uint32_t hz) { if (hz >= 144000000 && hz <= 148000000) { if (aprs_user_hz) aprs_user_hz = hz; else aprs_freq = hz; } }
uint32_t radio_aprs_hz(void) { return aprs_rf(); }
// 1.5: a packet coming in on the APRS frequency, while the decoder has the audio (afsk_busy) and a carrier is there:
// APRS setup's Packet sound Off keeps it off the speaker (Discord: "is there no APRS mute?"), as a text's warble is.
// Muted, the squelch reads shut (rf.open): our own sends take this as the channel busy instead
static uint8_t aprs_rx_busy;
// EA7JRS (2.1.17): is the APRS channel in use? A packet the modem hears, yes. The squelch open counts only for its
// first 3 s: with the squelch at 0 or opened by noise it never shuts, and no beacon, message or ack ever went out
// ("Channel busy" for ever). A packet lasts a second or two, and the modem says so itself
static uint16_t aprs_sq_ms;		// how long the squelch has been open on the APRS frequency
static int aprs_ch_busy(uint32_t hz) { return rf.hz == hz && (aprs_rx_busy || (rf.open && aprs_sq_ms < 3000)); }
int radio_aprs_ch_busy(void) { return aprs_ch_busy(aprs_fsk ? fsk_hz : aprs_freq); }
int radio_aprs_rx_busy(void) { return aprs_rx_busy; }
// 1.5 (PR #86, EA7JRS): the duty cycle. The FCC grant allows the radio at most 50 % on the air (RF exposure, averaged
// over 6 minutes for a controlled environment): the time on the air of every transmission is counted in 36 slots of
// 10 s, and what the radio sends by itself (APRS beacons, digipeating, frames from the PC, the CW beacon and the fox)
// waits while the last 6 minutes hold 3 minutes. PTT is never held back
static uint32_t duty_b[36], duty_at;
static void duty_roll(void)
{
	uint32_t now = millis() / 10000u;
	if (now - duty_at >= 36) { memset(duty_b, 0, sizeof duty_b); duty_at = now; return; }
	while (duty_at != now) { duty_at++; duty_b[duty_at % 36] = 0; }
}
void radio_duty_add(uint32_t ms) { duty_roll(); duty_b[duty_at % 36] += ms; }
uint32_t radio_duty_ms(void) { duty_roll(); uint32_t s = 0; for (int i = 0; i < 36; i++) s += duty_b[i]; return s; }
int radio_duty_ok(void) { if (radio_duty_ms() < 180000u) return 1; why = "Duty cycle: 50 % of 6 min used, waits"; return 0; }
static int aprs_extra_rx_hz(uint32_t hz)	// RX-only AFSK 1200 on 10m, 6m and 70cm FM APRS frequencies
{
	return hz == 29250000u || hz == 50620000u || hz == 50800000u || hz == 432500000u;
}
// EA7JRS: with Settings > Cable = Debug log, once a second while receiving analog: what the squelch sees (the same
// measurement as the RT-880G's trace, to set the levels with a weak, steady signal) -- level, the chip's noise and SNR
// readings, this frequency's quiet-channel level, the squelch setting and whether it is open
static void rx_trace(uint32_t ms)
{
	static uint32_t t;
	if (port_mode() != PORT_LOG || digital_now() || txing) { t = 0; return; }
	if ((t += ms) < 1000) return;
	t = 0;
	// the same line, word for word, as the RT-880G's (radio/src/main.c there): one PC tool reads both radios
	char b[128], *p = dl_s(b, vfo && vfo_cw ? "cw " : vfo && vfo_ssb ? "ssb " : rf.am ? "am " : "fm "); p = dl_mhz(p, rf.hz);
	p = dl_s(p, " dBm "); p = dl_i(p, rf.dbm); p = dl_s(p, " noise "); p = dl_u(p, rf.noise); p = dl_s(p, " glitch "); p = dl_u(p, rf.glitch);
	p = dl_s(p, " snr "); p = dl_i(p, rf.snr); p = dl_s(p, " quiet "); p = dl_i(p, rf.quiet); p = dl_s(p, " gain "); p = dl_i(p, rf.gain);
	p = dl_s(p, " sq "); p = dl_u(p, (uint32_t)sq_now()); p = dl_s(p, rf.open ? " open" : " shut");
	if (nav_hz(rf.hz) && an_heard.cw_ident[0]) { p = dl_s(p, " ident "); p = dl_s(p, an_heard.cw_ident); }
	dlog(b);
}
// EA7JRS: with Settings > Cable = Debug log, every 5 s: the GPS as the module gives it (tools/traza.py sums it up) --
// the fix, satellites used and seen, the mean signal of the ones used (dB-Hz; without a fix, of the 4 strongest), HDOP,
// seconds since the last fix and what the module says of its antenna
static void gps_trace(uint32_t ms)
{
	static uint32_t t;
	if (port_mode() != PORT_LOG) { t = 0; return; }
	if ((t += ms) < 5000) return;
	t = 0;
	uint32_t sum = 0; int n = 0; uint8_t top[4] = { 0, 0, 0, 0 };
	for (int i = 0; i < gps.nsat && i < GPS_MAX_SATS; i++) {
		uint8_t v = gps.sat[i].snr;
		if (gps.sat[i].sys & GPS_SAT_USED) { sum += v; n++; }
		for (int k = 0; k < 4; k++) if (v > top[k]) { uint8_t x = top[k]; top[k] = v; v = x; }
	}
	if (!n) for (int k = 0; k < 4; k++) if (top[k]) { sum += top[k]; n++; }
	char b[112], *p = dl_s(b, "gps fix "); p = dl_s(p, !gps.fix ? "no" : gps.mode == 2 ? "2D" : "3D");
	p = dl_s(p, " used "); p = dl_u(p, gps.used); p = dl_s(p, " view "); p = dl_u(p, gps.in_view);
	p = dl_s(p, " snr "); p = dl_u(p, n ? sum / (uint32_t)n : 0); p = dl_s(p, " hdop "); p = dl_tenths(p, gps.hdop10);
	p = dl_s(p, " age "); p = dl_u(p, gps.age_s); p = dl_s(p, " nmea "); p = dl_u(p, gps.sentences);
	p = dl_s(p, gps.ant == 1 ? " ant ok" : gps.ant == 2 ? " ant open" : gps.ant == 3 ? " ant short" : " ant -");
	dlog(b);
}
// the SINAD meter's line (sinad.h): with a generator's 1 kHz tone, plain and psophometric, each second
static void sinad_line(const sinad_res_t *r)
{
	char b[96], *p = dl_s(b, "sinad "); p = dl_mhz(p, rf.hz);
	if (r->tone_pct < 20) { p = dl_s(p, " no 1 kHz tone (rms "); p = dl_u(p, (uint32_t)r->rms); dl_s(p, ")"); dlog(b); return; }
	p = dl_s(p, " "); p = dl_i(p, r->sinad10 / 10); *p++ = '.'; p = dl_u(p, (uint32_t)(r->sinad10 < 0 ? -r->sinad10 : r->sinad10) % 10);
	p = dl_s(p, " dB  psof "); p = dl_i(p, r->psof10 / 10); *p++ = '.'; p = dl_u(p, (uint32_t)(r->psof10 < 0 ? -r->psof10 : r->psof10) % 10);
	p = dl_s(p, " dB  dBm "); p = dl_i(p, rf.dbm); p = dl_s(p, " rms "); p = dl_u(p, (uint32_t)r->rms);
	dlog(b);
}
static void pump(uint32_t ms)
{
	rx_trace(ms);
	gps_trace(ms);
	// the Pager's samples come from the tap (radio_tick). 1.4: and every other tap's (P25, NXDN, dPMR, YSF, M17, D-STAR,
	// Text): with Settings > Decoders on, the decoders here took the tap's audio halves (and turned on in P25, set the
	// HR_C7000 back to FM receive), so P25 heard nothing and found no control channel (Discord, Kr). DMR has no tap
	if (tap_mode) { aprs_rx_busy = 0; return; }
	// 1.5.1 (GitHub #104): DMR has no tap either, and the HR_C7000 is its modem: no decoder takes the FM audio there
	int dmr = digital_now() == 1;
	int aprs_fm_rx = !aprs_off && !aprs_fsk && !digital_now() && (rf.hz == aprs_freq || (!(vfo && (vfo_ssb || vfo_cw)) && (aprs_extra_rx_hz(rf.hz) || aprs_sat_band(rf.hz))));	// (EA7JRS: and a satellite's 145.825 with its Doppler)
	int want = dmr ? 0 : (dec_mask | (aprs_fm_rx || radio_kiss_here() ? DEC_APRS : 0) |	// (EA7JRS: 2m/10m/6m/UHF 1200 + KISS)
		 (text_on == 2 && !digital_now() ? DEC_TEXT : 0)	// 1.2: Text alerts from the normal FM audio
		 | (net_audio_on() && !digital_now() ? DEC_AUDIO : 0)	// someone listens on the computer
		 | (noaa_ch(rf.hz) && !digital_now() ? DEC_SAME : 0)	// SAME on the NOAA channels
		 | (vfo && vfo_cw ? DEC_SIG : 0)	// EA7JRS: the Morse decoder in Mode CW
		 | (rf_is_air(rf.hz) && !digital_now() ? DEC_SIG : 0)	// EA7JRS: Air AM signal decoder (VOR/ILS 1020 Hz ident 108-118, 121.5 distress swept tone)
		 | (adsp_mode() && !digital_now() ? DEC_DSP : 0)	// EA7JRS: Analog DSP
		 | (port_mode() == PORT_LOG && !digital_now() ? DEC_SINAD : 0));	// EA7JRS: the SINAD meter on the Debug log
	// EA7JRS: on 108-118 MHz the Morse decoder is the VOR / ILS ident's (analog.c), started again for each frequency
	uint32_t nav = (want & DEC_SIG) && !digital_now() && nav_hz(rf.hz) ? rf.hz : 0;
	{ static uint32_t nav_was; if (nav != nav_was) { an_cw_nav(nav != 0); nav_was = nav; } }
	int dual_aprs = dual && !b_peek && (want & DEC_APRS);		// Dual Watch: decode APRS on active side A or B (pause only during b_peek)
	int dec_on = want != 0 && !scanning && (!dual || dual_aprs || nav);	// (EA7JRS: nav: the air app always has its guard on, and the ident was never decoded there)
	static uint32_t no_carrier_ms;		// (a packet the decoder couldn't read is over when the carrier is)
	if (rf.carrier) no_carrier_ms = 0; else if (no_carrier_ms < 60000) no_carrier_ms += ms;
	aprs_rx_busy = (uint8_t)(dec_on && (want & DEC_APRS) && afsk12_ocupado() && no_carrier_ms < 300);
	{					// off the speaker: a text's warble (1.2), a packet with Packet sound Off (1.5)
		static int hushed;
		int ht = (want & DEC_TEXT) && wxtext_hush(), h = ht || ((aprs_rx_busy || (dual_aprs && on_b)) && aprs_cfg.quiet);
		if (h != hushed || h) { hushed = h; rf_mute(h); }
		// texts in the background: replies and our messages go out from here
		if ((want & DEC_TEXT) && wxtext_poll(ms, rf.open && !ht)) { text_send_now(); return; }
	}
	rf_decode(dec_on);
	rf_dsp(dec_on && (want & DEC_DSP));		// (EA7JRS: the HR_C7000 quiet, the processor plays)
	if (want & DEC_DSP) {
		static uint8_t was_open;
		if (!rf.open && was_open) { voice_stop(); voice_feed_reset(); }	// the squelch shut: what was queued goes
		if (rf.open && !was_open) adsp_reset();				// a new signal
		was_open = rf.open;
		voice_idle_check();
	}
	if (!dec_on) return;
	static int16_t buf[256];
	for (int k = 0; k < 4; k++) {		// 1.4: every half waiting (the interrupt takes them: c7000.c)
	int n = c7_audio_half(buf);
	if (!n) return;
	if (want & DEC_APRS) { aprs_samples(buf, n); if (aprs_cfg.voice_alert) tonefind_samples(buf, n); }	// EA7JRS: Voice Alert reads the CTCSS of what it hears
	if (want & DEC_PAGER) { if (pager_mode != 2) pocsag_samples(buf, n); if (pager_mode != 1) flex_samples(buf, n); }
	if (want & DEC_SSTV) sstv_samples(buf, n);
	if ((want & DEC_AUDIO) && rf.open) net_audio(buf, n);	// only while the squelch is open
	if (want & DEC_SIG) an_samples(buf, n);
	if ((want & DEC_DSP) && rf.open && dec_on) { static int16_t d[256]; memcpy(d, buf, (size_t)n * 2); int dm = (vfo && vfo_cw) ? 1 : ((vfo && vfo_ssb) || (!vfo && zone_chan(zone, idx)->am == 2)) ? 2 : ((vfo && vfo_am) || rf.am) ? (step_hz == 8333u ? 4 : 3) : 0; adsp_run(d, n, dm); voice_feed(d, n); }	// (EA7JRS)
	if (want & DEC_SAME) same_samples(buf, n);
	if (want & DEC_TEXT) wxtext_samples_hp(buf, n);
	if (want & DEC_SINAD) { sinad_res_t r; if (sinad_feed(buf, n, &r)) sinad_line(&r); }
	}
}

// ---- APRS beacon: on the APRS frequency, then back ----
// Share position (Settings): after a DMR transmission, at most every 2 minutes, an LRRP report to whoever was
// called (the talk group or the private ID), so their WaveX shows how far away and which way you are
// A gateway command (Copyright (C) 2026 Manuel - EA7JRS): the next transmission goes to s (D-STAR URCALL, M17
// destination) or to n (P25 / NXDN talk group, DMR private call) instead. The caller lets PTT go after about a second
int radio_gw_send(const char *s, uint32_t n)
{
	if (txing) { why = "Busy transmitting"; return 0; }
	memset(gw_ur, 0, sizeof gw_ur); memset(gw_dst, 0, sizeof gw_dst);
	for (int i = 0; s && s[i] && i < 9; i++) { if (i < 8) gw_ur[i] = s[i]; gw_dst[i] = s[i]; }
	gw_tg = n; gw_once = 1;
	int ok = radio_ptt(1);
	gw_once = 0;
	return ok;
}
// WIRES-X (YSF channel): a short Data FR transmission with the command; the node answers in kind (ysf.wx_*)
int radio_ysf_wx(int cmd, uint32_t room, const char *name)	// (EA7JRS: 4 the node's rooms, 5 a search by name; room: the first)
{
	static uint8_t serial;
	if (txing) { why = "Busy transmitting"; return 0; }
	if (digital_now() != 6) { why = "WIRES-X needs a YSF channel"; return 0; }
	if (!saved.call[0]) { why = "Set your callsign (APRS app)"; return 0; }
	uint8_t unit[60]; int len = ysftx_wx_req(cmd, room, name, ++serial, unit);
	if (!len) { why = "Room ID: 5 digits"; return 0; }
	ysftx_cfg_t c; memset(&c, 0, sizeof c);
	for (int i = 0; i < 10 && saved.call[i]; i++) c.call[i] = saved.call[i];
	c.dgid = (uint8_t)radio_dgid_cmd();	// (EA7JRS: 00 on a channel with its own DG-ID: YSFGateway)
	ysftx_wx(&c, unit, len);
	if (!phy_tx_begin(radio_tx_hz(), power_now(), phy_dev(2700, 3), 0x5F, ysftx_chunk, ysftx_pcm)) { why = rf_tx_why(radio_tx_hz()); tune(); return 0; }
	nx_tx = 4;				// the burst only: it ends by itself
	txing = 1; tx_ms = 0; rv.tx = 1; rv.rx = 0; changed = 1;
	return 1;
}
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): DTMF keys to YSFGateway on a YSF channel, as a Yaesu radio sends them
// in DN: "A" and three digits links an FCS room (A290: FCS00290), "#" and five a room by its ID, "#" alone unlinks.
// Sent as a short talk (no microphone) that ends by itself
int radio_ysf_dtmf(const char *keys)
{
	if (txing) { why = "Busy transmitting"; return 0; }
	if (digital_now() != 6) { why = "DTMF needs a YSF channel"; return 0; }
	if (!saved.call[0]) { why = "Set your callsign (APRS app)"; return 0; }
	voice_stop();
	ysftx_cfg_t c; memset(&c, 0, sizeof c);
	for (int i = 0; i < 10 && saved.call[i]; i++) c.call[i] = saved.call[i];
	c.dgid = (uint8_t)radio_dgid_cmd();	// (EA7JRS: 00 on a channel with its own DG-ID: YSFGateway)
	ysftx_dtmf(&c, keys);
	if (!phy_tx_begin(radio_tx_hz(), power_now(), phy_dev(2700, 3), 0x5F, ysftx_chunk, ysftx_pcm)) { why = rf_tx_why(radio_tx_hz()); tune(); return 0; }
	nx_tx = 3;				// as a talk; it turns to its end once the keys are out (radio_tick)
	txing = 1; tx_ms = 0; rv.tx = 1; rv.rx = 0; changed = 1;
	return 1;
}
// EA7JRS: the FT5DE's two-tone CTCSS pager (Yaesu EPCS): the code's two tones (0.1 Hz) switched every half second for
// 3 s on FM. Yaesu does not say how fast its radios switch them; WaveX hears a pair switched every quarter second or
// slower (tonefind.c)
const char *radio_pager_call(uint16_t a, uint16_t b)
{
	uint32_t hz = radio_tx_hz();
	if (txing) return "Transmitting";
	if (digital_now()) return "The pager needs an FM channel";
	if (!radio_duty_ok() || !plan_ok(hz, BP_TONE, 0)) return radio_tx_why();
	if (!rf_tx_on(hz, radio_wide(), power_now(), 1, a)) return rf_tx_why(hz);
	rv.tx = 1;
	for (int i = 0; i < 6; i++) { rf_tx_ctcss(i & 1 ? b : a); wd_feed(); delay_ms(500); }
	rf_tx_off(); rv.tx = 0;
	tune();
	return "Page sent";
}
// EA7JRS: Settings > Share GPS also puts the position in D-STAR's slow data (D-PRS) and in DMR voice (GPS Info)
void radio_set_share_gps(int on) { share_gps = on; }
int radio_ysf_vw(void) { return (saved.x[45] >> 1) & 1; }	// 1.7: YSF sends VW (full-rate) vs DN (saved.x[45] bit 1)
void radio_set_ysf_vw(int on) { saved.x[45] = (uint8_t)(on ? (saved.x[45] | 2u) : (saved.x[45] & ~2u)); settings_dirty(); }
// EA7JRS: a GPS line heard in D-STAR's slow data: D-PRS (an APRS packet) or an NMEA RMC sentence (the header's MY)
static void dstar_gps(const char *l, int n)
{
	char t[120]; int32_t la, lo;
	if (dprs_check(l, n, t, sizeof t)) aprs_heard_tnc2(t, RXK_DSTAR);
	else if (dprs_rmc(l, n, &la, &lo) && dstar.my[0]) aprs_heard_at(dstar.my, la, lo, RXK_DSTAR, "D-STAR GPS", '[');
}
int radio_share_position(void)
{
	if (txing || !gps.fix || !saved.dmr_id || digital_now() != 1 || !dmr_active()) return 0;
	uint32_t tg = call_dst ? call_dst : ch_tg();
	if (!tg) return 0;
	if (!dmr_send_position(radio_tx_hz(), power_now(), tg, saved.dmr_id, gps.lat_e5, gps.lon_e5)) return 0;
	radio_auto_tx_note("DMR position", radio_tx_hz());
	sms_tx = 4; txing = 1; rv.tx = 1; changed = 1;
	return 1;
}
// 1.5 (GitHub #75: APRS status): what the last try said, and how long ago it and the last one sent were
static const char *beacon_last; static uint32_t beacon_try_ms = 0xFFFFFFFFu, beacon_ok_ms = 0xFFFFFFFFu; static uint8_t beacon_dmr;
const char *radio_beacon_last(uint32_t *try_s, uint32_t *ok_s, int *by_dmr)
{
	*try_s = beacon_try_ms == 0xFFFFFFFFu ? 0xFFFFFFFFu : beacon_try_ms / 1000; *ok_s = beacon_ok_ms == 0xFFFFFFFFu ? 0xFFFFFFFFu : beacon_ok_ms / 1000;
	*by_dmr = beacon_dmr; return beacon_last;
}
// EA7JRS: a frame the radio sends by itself in one go (an APRS beacon, an ack, a digipeated frame, KISS from the PC):
// the main loop is held while it is on the air, so nothing showed it: no red LED, no TX on the screen (Manuel, on the
// radio). The LED and the screen are put on here, on the frequency it goes out on, and taken off after
void led_show_tx(int on);	// (main.c)
void ui_tx_mark(void);		// (ui.c: the status bar, and the home screen if it is the one showing)
static uint32_t show_was_hz;
static void auto_tx_show(int kind, uint32_t hz)
{
	if (kind) { show_was_hz = rv.tx_hz; rv.tx_hz = hz; rv.tx = 1; rv.auto_tx = (uint8_t)kind; }
	else { rv.tx = 0; rv.auto_tx = 0; rv.tx_hz = show_was_hz; changed = 1; }
	led_show_tx(kind != 0);
	ui_tx_mark();
}
// EA7JRS: the last transmission the radio made by itself, for Tools > Radio check: what it was, where and how long ago.
// Only APRS should send by itself; anything else that does leaves its name here
static const char *auto_what; static uint32_t auto_hz, auto_ms; static uint16_t auto_n;
void radio_auto_tx_note(const char *what, uint32_t hz) { auto_what = what; auto_hz = hz; auto_ms = 0; if (auto_n < 999) auto_n++; }
const char *radio_auto_tx_last(uint32_t *hz, uint32_t *ago_s, int *n) { *hz = auto_hz; *ago_s = auto_ms / 1000; *n = auto_n; return auto_what; }
static const char *beacon_go(void);
const char *radio_beacon(void)
{
	const char *w = beacon_go();
	beacon_last = w; beacon_try_ms = 0;
	if (w[0] == 'B' || w[0] == 'P') { beacon_ok_ms = 0; beacon_dmr = w[0] == 'P'; }	// "Beacon sent", "Position sent over DMR"
	return w;
}
static const char *beacon_go(void)
{
	if (txing) return "Transmitting";
	if (!saved.call[0]) return "Set your callsign first";
	if (!gps.fix && !aprs_has_pos()) return "No GPS fix yet";	// EA7JRS: a typed position, or a manual beacon's last known position, sends without a live fix
	if (digital_now() == 1 && dmr_active()) {	// on DMR: an LRRP report to BrandMeister's APRS gateway (310999)
		if (!saved.dmr_id) return "Set your DMR ID (Contacts)";
		int32_t bla, blo; aprs_my_pos(&bla, &blo);
		if (!dmr_send_position(radio_tx_hz(), power_now(), 310999, saved.dmr_id, bla, blo)) return "Can't send now";
		radio_auto_tx_note("APRS by DMR", radio_tx_hz());
		sms_tx = 2; txing = 1; rv.tx = 1; changed = 1;
		return "Position sent over DMR";
	}
	if (aprs_off) return "APRS modem off";		// EA7JRS: APRS setup > Modem
	if (aprs_ch_busy(aprs_rf())) return "Channel busy";	// (1.5: a packet coming in, heard or not)
	if (aprs_fsk) {			// EA7JRS: FSK 4800: the beacon as a frame, through the physical layer
		static uint8_t bf[160]; int n = aprs_beacon_send_frame(bf, sizeof bf);
		if (!n) return "Can't make the beacon";
		if (!radio_aprs_raw(bf, n)) return txing ? "Transmitting" : radio_tx_why();
		radio_auto_tx_note("APRS beacon", fsk_hz);
		return "Beacon sent (FSK 4800)";
	}
	if (!radio_duty_ok() || !plan_ok(aprs_freq, BP_DATA, 0)) return radio_tx_why();	// 1.5 (PR #86); EA7JRS: the band plan
	if (!rf_tx_on(aprs_freq, vfo_wide, power, 0, 0)) return rf_tx_why(aprs_freq);	// (EA7JRS: the reason, bug 38; the width of Settings > Width, aprs_wide below)
	auto_tx_show(1, aprs_freq); radio_auto_tx_note("APRS beacon", aprs_freq);
	delay_ms(150);
	aprs_beacon_now();		// APRS+: the format, symbol, comment and FEC from the APRS app's Setup
	delay_ms(30);
	rf_tx_off();
	auto_tx_show(0, 0);
	tune();
	return "Beacon sent";
}

// DMR roaming: on a repeater channel heard from nowhere for a while (Settings > DMR > Roam after, 20 s; anything over
// Roam below, -105 dBm, counts as heard), or a wake-up the repeater didn't answer, or the Roam now key: the zone's DMR
// repeater channels (the first ROAM_MAX of them; the Repeaters zone is nearest first) are each sampled for 150 ms, and
// the strongest over -115 dBm is taken if it is ROAM_MARGIN dB better than this one (or this one wasn't heard).
// EA7JRS (#66): with Roaming: Keep TG the talk group, slot and call type you were on go with you from repeater to
// repeater (a channel picked by hand ends it); a repeater that didn't answer a wake-up is left out for 5 minutes.
#define ROAM_MAX 32
#define ROAM_MARGIN 6
#define ROAM_BAD 4
static int roam_scan = -1, roam_best = -1, roam_best_dbm, roam_cur_dbm, roam_seen, roam_force;
static uint32_t roam_quiet, roam_t, roam_after = 20000;
static int roam_below = -105;
static uint32_t roam_bad_hz[ROAM_BAD], roam_bad_ms[ROAM_BAD];			// repeaters that didn't answer, and for how long more
static char roam_note[32];
void radio_roam_set(int mode, int below_dbm, uint32_t after_ms)
{
	roam_on = mode; saved.x[113] = (uint8_t)mode;
	roam_below = below_dbm; roam_after = after_ms;
	if (mode != 2) roam_keep = 0;
}
int radio_roam_mode(void) { return roam_on; }
int radio_roam_kept(void) { return roam_keep && !vfo; }	// on a repeater reached by roaming, with your talk group
static int roam_ok(const chan_t *c) { return c->digital == 1 && c->rx != c->tx; }	// a DMR repeater channel
int radio_roam_now(void)		// start a look now (the SK2 key, or a wake-up not answered); 0 if not on a DMR repeater
{
	if (vfo || !roam_ok(zone_chan(zone, idx)) || txing) return 0;
	roam_quiet = 0x7FFFFFFF; roam_force = 1;
	return 1;
}
static void roam_bad_add(uint32_t hz) { int k = 0; for (int i = 1; i < ROAM_BAD; i++) if (roam_bad_ms[i] < roam_bad_ms[k]) k = i; roam_bad_hz[k] = hz; roam_bad_ms[k] = 300000; }
static int roam_bad_is(uint32_t hz) { for (int i = 0; i < ROAM_BAD; i++) if (roam_bad_ms[i] && roam_bad_hz[i] == hz) return 1; return 0; }
static void roam_tick(uint32_t ms)
{

	for (int i = 0; i < ROAM_BAD; i++) roam_bad_ms[i] = roam_bad_ms[i] > ms ? roam_bad_ms[i] - ms : 0;
	const chan_t *c = zone_chan(zone, idx);
	if (roam_scan < 0) {
		if (dmr_call.active) { roam_quiet = 0; return; }
		// the repeater's level, read here: on DMR the receiver isn't polled (rf.dbm kept the last FM reading, so the
		// look started only after a wake-up wasn't answered)
		static uint32_t lvl_ms; static int lvl = -128;
		if ((lvl_ms += ms) >= 500) { lvl_ms = 0; lvl = rf_level(); }
		if (!roam_force && lvl > roam_below) { roam_quiet = 0; return; }
		if (roam_quiet < 0x7FFFFFFF) roam_quiet += ms;
		if (roam_quiet < roam_after || !roam_ok(c)) { if (!roam_ok(c)) roam_force = 0; return; }
		roam_scan = 0; roam_best = -1; roam_best_dbm = -115; roam_cur_dbm = -999; roam_seen = 0; roam_t = 0; roam_quiet = 0;
	}
	int n = zone_len(zone);
	roam_t += ms;
	if (roam_t < 150) return;
	roam_t = 0;
	if (roam_scan > 0) {				// read the one tuned last time
		int i = roam_scan - 1; const chan_t *s = zone_chan(zone, i);
		int d = rf_level();
		if (i == idx) roam_cur_dbm = roam_bad_is(s->rx) ? -999 : d;	// (one that didn't answer counts as not heard)
		else if (roam_ok(s) && !roam_bad_is(s->rx) && d > roam_best_dbm) { roam_best_dbm = d; roam_best = i; }
	}
	while (roam_scan < n && !(roam_ok(zone_chan(zone, roam_scan)) && roam_seen < ROAM_MAX)) roam_scan++;
	if (roam_scan < n) { rf_quick_tune(zone_chan(zone, roam_scan)->rx); roam_scan++; roam_seen++; return; }
	roam_scan = -1;
	int forced = roam_force; roam_force = 0;
	if (roam_best >= 0 && (roam_cur_dbm < -115 || roam_best_dbm >= roam_cur_dbm + ROAM_MARGIN)) {
		if (roam_on == 2 && !roam_keep) { roam_keep = 1; roam_k_tg = c->tg; roam_k_ts = c->ts; roam_k_grp = c->group; }	// what you were on goes with you
		idx = roam_best;
		strcpy(roam_note, "Roamed: "); strncpy(roam_note + 8, zone_chan(zone, idx)->name, 14); roam_note[22] = 0;
		why = roam_note;
	} else if (forced) why = roam_best >= 0 ? "This repeater is the best one" : "No other repeater heard";
	tune(); changed = 1;
}

// EA7JRS: analog repeater roaming. On the Repeaters zone (the list is sorted by distance), as you move the radio hops
// to a nearer FM repeater on its own. It is GPS-driven, not RSSI-driven: an idle FM repeater sends no carrier, so the
// signal level cannot tell whether you are in range -- the nearest is the best guess. The new repeater's CTCSS/DCS
// output tone becomes the receive tone (applied by tune()), so you only hear the right one. A hand-picked repeater is
// left alone until you move about 1.5 km.
static int32_t roam_fm_lat = 0x7FFFFFFF, roam_fm_lon;
static uint32_t roam_fm_ms;
static void radio_roam_fm_reset(void) { roam_fm_lat = 0x7FFFFFFF; roam_fm_ms = 0; }	// after a hand pick: a fresh baseline, no instant hop
static void roam_fm_tick(uint32_t ms)
{
	if (!roam_on || vfo || txing || scanning || zone != 2) return;	// only on the Repeaters zone (nearest first), with roaming on
	const chan_t *c = zone_chan(zone, idx);
	if (!c || c->digital || c->am || c->rx == c->tx || !gps.fix) return;	// only an FM repeater, with a fix
	if ((roam_fm_ms += ms) < 8000) return;				// look every 8 s
	roam_fm_ms = 0;
	if (roam_fm_lat == 0x7FFFFFFF) { roam_fm_lat = gps.lat_e5; roam_fm_lon = gps.lon_e5; return; }	// set the baseline, don't hop yet
	int64_t dy = (int64_t)gps.lat_e5 - roam_fm_lat, dx = (int64_t)gps.lon_e5 - roam_fm_lon;
	if (dy * dy + dx * dx < 1350LL * 1350LL) return;		// moved less than ~1.5 km: nothing to do
	uint32_t cur_rx = c->rx;
	radio_sort_repeaters(gps.lat_e5, gps.lon_e5);
	roam_fm_lat = gps.lat_e5; roam_fm_lon = gps.lon_e5;
	if (rnear_n < 1) return;
	int cur_km10 = -1, cur_k = -1;					// the current repeater's new distance and index
	for (int k = 0; k < rnear_n; k++) { const chan_t *s = zone_chan(zone, k); if (s && s->rx == cur_rx) { cur_km10 = (int)rnear_km10[k]; cur_k = k; break; } }
	const chan_t *best = zone_chan(zone, 0);
	if (!best) return;
	if (best->rx == cur_rx) { idx = cur_k >= 0 ? cur_k : idx; return; }	// the nearest is the one in use: stay (re-point idx after the sort)
	if (cur_km10 < 0 || (int)rnear_km10[0] * 10 < cur_km10 * 7) {	// the nearest is at least 30% closer (or we moved off its list)
		idx = 0; tune(); changed = 1;
		strcpy(roam_note, "Roamed: "); strncpy(roam_note + 8, zone_chan(zone, 0)->name, 14); roam_note[22] = 0;
		why = roam_note;
	} else idx = cur_k >= 0 ? cur_k : idx;				// keep the current repeater, re-point idx
}

// EA7JRS: Settings > Cable > KISS on: This channel. KISS then works where the radio is tuned (an FM channel or the
// VFO): what is heard there goes to the computer, and its frames go out there, on the channel's TX frequency, once the
// channel is clear. That is what Winlink over packet needs (Pat, Winlink Express, to an RMS gateway), or any other
// AX.25 connected-mode program. APRS freq (the default) keeps KISS on the APRS app's frequency, wherever the radio is.
static int kiss_here;
void radio_set_kiss_here(int on) { kiss_here = on != 0; }
int radio_kiss_here(void) { return kiss_here && port_mode() == PORT_KISS && !digital_now(); }
int radio_kiss_raw(const uint8_t *f, int n)
{
	uint32_t hz = radio_tx_hz();
	if (txing || digital_now() || rf.open || scanning) return 0;
	// (from WaveX 1.7: as PTT refuses them: a receive-only channel, AM, SSB; and CW here)
	if (vfo ? vfo_ssb || vfo_am || vfo_cw : !zone_chan(zone, idx)->tx || zone_chan(zone, idx)->am) return 0;
	if (!radio_duty_ok() || !plan_ok(hz, BP_DATA, 1)) return 0;
	if (!rf_tx_on(hz, radio_wide(), power_now(), 0, 0)) return 0;
	auto_tx_show(2, hz); radio_auto_tx_note("KISS (PC)", hz);
	delay_ms(150);
	int ok = aprs_send_raw(f, n);
	delay_ms(30);
	rf_tx_off();
	auto_tx_show(0, 0);
	tune();
	return ok;
}
int radio_aprs_raw(const uint8_t *f, int n)	// a frame on the APRS frequency: KISS from the PC, and (APRS+) the APRS app's
{
	if (aprs_off) return 0;		// EA7JRS: APRS setup > Modem Off
	if (aprs_fsk) {			// EA7JRS: FSK 4800 on its frequency: the symbols to the physical layer, sent from radio_tick
		if (txing || digital_now() || aprs_ch_busy(fsk_hz)) return 0;
		if (!radio_duty_ok() || !plan_ok(fsk_hz, BP_DATA, 1)) return 0;
		uint8_t *c = (uint8_t *)f; ax25_normalize(c, n);	// (the C bits as IL2P rebuilds them, as aprs_send_raw)
		if (!fsk48_tx_build(c, n, aprs_tx_fec(), aprs_tx_lead_ms())) return 0;
		tap_stop();
		phy_data_burst();
		if (!phy_tx_begin(fsk_hz, power, FSK48_DEV, 0x5F, fsk48_chunk, 0)) { why = rf_tx_why(fsk_hz); tune(); return 0; }
		text_tx = 1; txing = 1; rv.tx = 1; rv.auto_tx = 1; changed = 1;	// (ends in radio_tick, as a WaveX text burst)
		radio_auto_tx_note("APRS frame", fsk_hz);
		return 1;
	}
	if (txing || digital_now() || aprs_ch_busy(aprs_freq)) return 0;
	if (!radio_duty_ok() || !plan_ok(aprs_freq, BP_DATA, 1)) return 0;	// 1.5 (PR #86); EA7JRS: the band plan
	if (!rf_tx_on(aprs_freq, vfo_wide, power, 0, 0)) return 0;	// (EA7JRS: Settings > Width, as the beacon)
	auto_tx_show(1, aprs_freq); radio_auto_tx_note("APRS frame", aprs_freq);
	delay_ms(150);
	int ok = aprs_send_raw(f, n);
	delay_ms(30);
	rf_tx_off();
	auto_tx_show(0, 0);
	tune();
	return ok;
}

// The scan on a digital channel. Once a signal stops the scan, tune() starts the channel's decoder (the DMR modem, or
// the tap for NXDN, P25, dPMR, YSF, M17, D-STAR), and from then on radio_tick() returns from that decoder's branch:
// the scan's own code further down was never reached again, so the scan stayed on that channel until a key was
// pressed (GitHub #37). Here the decoder's branch says whether a call is on: the scan moves on 3 s after the call
// ends, or 3 s after stopping if no call ever starts (noise opened the squelch), or after 5 s in the "5 s" mode.
static int scan_digital(uint32_t ms, int call_on)
{
	if (!scanning || !scan_heard) return 0;
	// 1.5 (Discord, Lucas): an encrypted P25 call (no keys here: muted, nothing to hear) doesn't hold the scan. The
	// channel is looked at again on the next pass (the decoder starts over there): the next call may be in the clear
	int enc = tap_mode == 3 && p25.alg != 0x80;
	if (call_on) scan_ms = 0; else scan_ms += ms;
	scan_on_ms += ms;
	if (!enc && scan_ms < 3000 && !(scan_mode == 1 && scan_on_ms >= 5000)) return 0;
	scan_ms = 0; scan_heard = 0;
	scan_next();
	return 1;
}

// EA7JRS: a DMR radio's position (GPS Info in its voice, or an LRRP report) to the APRS list and the group watch, as
// its callsign (the DMR ID list, else its talker alias, else the ID), once per radio or every 20 s
static void dmr_pos_to_aprs(uint32_t ms)
{
	static uint32_t seen, last_id, age = 99999;
	if (age < 99999) age += ms;
	if (dmr_pos_seq == seen) return;
	seen = dmr_pos_seq;
	uint32_t id = dmr_pos_last;
	const dmr_pos_t *p = dmr_pos_of(id);
	if (!p || (id == last_id && age < 20000)) return;
	last_id = id; age = 0;
	char call[12] = { 0 }, name[16], t[28];
	if (!iddb_find(id, call, name)) {
		int n = 0;
		if (dmr_call.src == id) while (n < 9 && dmr_call.alias[n] && dmr_call.alias[n] != ' ') { call[n] = dmr_call.alias[n]; n++; }
		if (!n) { char d[12]; int k = 0; uint32_t v = id; do { d[k++] = (char)('0' + v % 10); v /= 10; } while (v && k < 9); while (k) call[n++] = d[--k]; }
		call[n] = 0;
	}
	char *q = t; const char *w = "DMR ID ";
	while (*w) *q++ = *w++;
	{ char d[12]; int k = 0; uint32_t v = id; do { d[k++] = (char)('0' + v % 10); v /= 10; } while (v && k < 9); while (k) *q++ = d[--k]; }
	*q = 0;
	aprs_heard_at(call, p->lat_e5, p->lon_e5, RXK_DMR, t, '[');
}
// EA7JRS: D-RATS (Settings > Cable = D-RATS), as an ICOM radio's DV data port: data from the computer keys up a D-STAR
// transmission by itself on a D-STAR channel that is clear (silence in the voice, the data in the slow data's data
// blocks, ahead of the GPS and the header), and ends it 0.6 s after the last byte; the data blocks heard go back
static int dv_auto; static uint32_t dv_idle, dv_hold;
static void dv_tick(uint32_t ms)
{
	if (dv_hold) { dv_hold = dv_hold > ms ? dv_hold - ms : 0; }
	if (dv_auto) {
		if (!txing) { dv_auto = 0; dstartx_mute = 0; dstartx_data = 0; return; }	// (ended: the timeout, or the end below)
		if (port_dv_waiting()) dv_idle = 0;
		else if ((dv_idle += ms) >= 600 && nx_tx == 7) radio_ptt(0);
		return;
	}
	if (txing || !port_dv_waiting() || digital_now() != 8 || rf.open || scanning || dv_hold) return;
	dstartx_mute = 1; dstartx_data = port_dv_get;
	if (radio_ptt(1)) { dv_auto = 1; dv_idle = 0; radio_auto_tx_note("D-STAR (PC)", radio_tx_hz()); }
	else { dstartx_mute = 0; dstartx_data = 0; dv_hold = 5000; }	// can't (no callsign, out of band...): again in 5 s
}
// ---- dual watch (EA7JRS: rewritten for bug 25 and point 31): while the side in use is quiet, a 60 ms look at B
// every 300 ms (1 s when the side in use is digital, so its decoder keeps its sync). The look listens on B's
// frequency with B's own tone or code if B is analog, plain if B is digital (the noise squelch opens on any carrier,
// as the scan does). Heard: B's whole state goes on the receiver (its decoder, tone, squelch, name on the card).
// A digital B has 1.5 s to show a call; if none comes (a repeater's idle carrier) B is left alone for 5 s. B stays
// while heard and for the hold time after (Settings > Scan & more > Dual hold), then A again. PTT talks on A, or on
// the side on the receiver (Settings > Scan & more > Dual TX). Not while scanning, trunking, roaming on a hotspot ----
static void b_look(void)
{
	if (tri_hz && sb.vfo) { uint32_t t = sb.hz; sb.hz = tri_hz; tri_hz = t; side_view(&sb); }	// (EA7JRS: tri-watch: the two in turn)
	uint32_t hz = side_rx(&sb);
	tap_stop(); if (dmr_active()) dmr_stop();
	rf_ssb(0); rf_am(side_mode(&sb) == 10);
	if (side_digital(&sb)) rf_tune(hz, 1, 0);
	else tune_to(hz, side_ch(&sb) ? side_ch(&sb)->wide : sb.wide, side_rtone(&sb));
	rf.hz = hz; b_peek = 1; dual_ms = 0;
}
static int side_pager(const side_t *s) { return !side_digital(s) && is_pager_hz(side_rx(s)); }
static int side_b406(const side_t *s) { return !side_digital(s) && is_b406_hz(side_rx(s)); }
static int side_dsc(const side_t *s) { return !side_digital(s) && is_dsc_hz(side_rx(s)); }
static int side_aprs(const side_t *s) { return !aprs_off && !aprs_fsk && !side_digital(s) && side_rx(s) == aprs_freq; }
static int side_fsk48(const side_t *s) { return !aprs_off && aprs_fsk && !side_digital(s) && side_rx(s) == fsk_hz; }
static void b_enter(void)
{
	b_peek = 0; side_get(&sa); side_put(&sb); on_b = 1; b_heard = !side_digital(&sb) && !side_aprs(&sb) && !side_fsk48(&sb) && !side_pager(&sb) && !side_b406(&sb) && !side_dsc(&sb); dual_ms = 0;
	tune(); view();
}
static void dual_tick(uint32_t dt, int busy)	// busy: the side on the receiver hears something (its squelch, its call)
{
	if (!dual || !sb.set || scanning || hot_on || t3_on || trunk_on || force_fm || wxa_alert) return;
	b_dry = b_dry > dt ? b_dry - dt : 0;
	if (on_b) {
		int b_aprs = !aprs_off && !aprs_fsk && !digital_now() && rf.hz == aprs_freq;
		int b_fsk = !aprs_off && aprs_fsk && !digital_now() && rf.hz == fsk_hz && tap_mode == 15;
		int b_pgr = tap_mode == 10, b_406 = tap_mode == 13, b_dsc = tap_mode == 14;
		if (busy || ((b_aprs || b_fsk) && (rf.carrier || aprs_rx_busy))) { dual_ms = 0; b_heard = 1; return; }
		dual_ms += dt;
		uint32_t hold_ms = (b_aprs || b_fsk) ? 150u : b_406 ? (b_heard ? 100u : 650u) : b_dsc ? (b_heard ? 200u : 1200u) : (b_pgr && b_heard) ? 200u : (b_heard ? b_hold : 1500u);
		if (dual_ms >= hold_ms) { if (!b_heard) b_dry = (b_406 || b_dsc) ? 2000u : 5000u; dual_ms = 0; b_back(1); changed = 1; }
		return;
	}
	if (b_peek) {
		dual_ms += dt;
		if (rf.open && !((side_digital(&sb) || side_pager(&sb) || side_b406(&sb) || side_dsc(&sb)) && b_dry)) { b_enter(); changed = 1; return; }
		uint32_t wait = rf.carrier ? (side_rtone(&sb) ? 240u : side_digital(&sb) ? 120u : 80u) : 60u;	// ERROR 03: allow CTCSS/DCS/digital lock when carrier is present
		if (dual_ms >= wait) { b_peek = 0; dual_ms = 0; tune(); }	// back to the side in use
		return;
	}
	// EA7JRS (test): an APRS side on B still gets a periodic peek even while A is busy, so A's open audio does not mask
	// packets on B. Every other B side keeps the old rule (A in use wins, no peek while it hears something).
	// EA7JRS: on a VOR / ILS the 121.5 guard waits: a look every 300 ms cuts the ident's letters
	if (nav_hz(rf.hz) && sb.vfo && sb.am && sb.hz == 121500000u) { dual_ms = 0; return; }
	int b_aprs_side = side_aprs(&sb) || side_fsk48(&sb);
	if (busy && !b_aprs_side) { dual_ms = 0; return; }
	dual_ms += dt;
	uint32_t poll_ms = busy ? 1000u : (digital_now() || rf.carrier) ? 1000u : side_b406(&sb) ? 120u : side_dsc(&sb) ? 150u : (side_aprs(&sb) || side_fsk48(&sb) || side_pager(&sb)) ? 200u : 300u;
	if (dual_ms >= poll_ms) b_look();	// 1.2.1: a second for a carrier whose code is still being read
}

void radio_tick(uint32_t ms)
{
	dmr_pos_to_aprs(ms);
	dv_tick(ms);
	cat_tick(ms);
	// 1.5 (PR #86): digital transmissions counted here (FM's by rf_tx_off). Not phy_busy(): with the physical layer
	// off it turns the modem's interrupts off too (DMR's, VOX's): called every tick, DMR stopped working (test8, test9)
	if (txing && !rf_transmitting()) radio_duty_add(ms);
	if (beacon_try_ms < 0xF0000000u) beacon_try_ms += ms;
	if (rf.open && rf.hz == aprs_rf()) { if (aprs_sq_ms < 60000) aprs_sq_ms = (uint16_t)(aprs_sq_ms + ms); } else aprs_sq_ms = 0;	// EA7JRS (aprs_ch_busy)
	if (beacon_ok_ms < 0xF0000000u) beacon_ok_ms += ms;
	if (auto_ms < 0xF0000000u) auto_ms += ms;
	if (dtmf_ms) { if (dtmf_ms <= ms) { dtmf_ms = 0; c7_dtmf(0, 0); } else dtmf_ms -= ms; }
#ifdef WAVEX_VOX	// 1.5: VOX is out of the build for now (radio_set_analog gets level 0); the rework below is kept for a later one
	// VOX (FM): the microphone's level read every 10 ms while it is on (1.5: channel 1 of the ADC, as the factory
	// program's VOX: the codec's PCM that 1.1.3-1.4.1 listened to doesn't carry the mic in FM); keys when speech starts
	// and the channel is quiet. The mic stays where an idle receiver has it (on the FD6818's path), as the factory's
	{
		int want = vox_level && !vox_broken && !digital_now() && !scope_on && !p25_tx && !nx_tx;
		if (want && !vox_on) { vox_on = 1; vox_keyed(0, 0, 0); }
		if (!want && vox_on) { vox_on = 0; vox_keyed(0, 0, 0); }
		if (vox_on) {
			int lv = adc_poll(1);			// (the conversion started 10 ms ago; the next one starts now)
			if (lv >= 0) vox_level_in(lv);
			// 1.5: while the channel is busy (a carrier, whatever its tone or code) and for 0.3 s after,
			// VOX doesn't key and forgets what it heard meanwhile (the speaker's sound), so it keys on fresh speech only,
			// and never over a signal the squelch kept shut
			static uint32_t quiet_ms;
			if (rf.open || rf.carrier) quiet_ms = 0; else if (quiet_ms < 60000) quiet_ms += ms;
			int busy = !txing && quiet_ms < 300;
			if (busy) vox_keyed(0, 0, 0);
			int k = busy ? 0 : vox_keyed(vox_level, ms, txing && vox_tx);
			if (!k && !txing) vox_hold = 0;			// quiet again: VOX may key
			if (k && !txing && !rf.open && !rf.carrier && !vox_hold) { if (radio_ptt(1)) { vox_tx = 1; rv.vox = 1; vox_tx_ms = 0; changed = 1; } }
			else if (txing && vox_tx) {
				vox_tx_ms += ms;
				if (!k || vox_tx_ms >= 60000) {
					int len = (int)vox_tx_ms;
					radio_ptt(0); changed = 1;
					if (k) { vox_hold = 1; why = "VOX: 60 s limit"; }
					if (len < 1400) { if (++vox_short >= 5) { vox_broken = 1; why = "VOX off: no mic level here"; } }
					else vox_short = 0;
				}
			}
		}
	}
#endif
	if (!txing && !scope_on && !hold) pump(ms);
	// APRS+: the fixed and SmartBeaconing timers, messages, acks, queries and the digipeater: aprs_tick (aprs.c)
	if (!scope_on && !hold) aprs_tick(ms);
	{	// "After TX": a beacon when a transmission of yours ends (at most every minute)
		static int was_tx; static uint32_t since = 0xFFFFFF;
		if (since < 0xFFFFFF) since += ms;
		if (saved.beacon == 4) {
			if (txing && !sms_tx) was_tx = 1;
			else if (was_tx && !txing) { was_tx = 0; if (since >= 60000 && gps.fix) { since = 0; radio_beacon(); } }
		}
	}
	static uint32_t acc;
	if (scope_on) {			// read the point tuned last tick, tune the next
		scope_dbm[scope_i] = (int16_t)rf_level();
		if (++scope_i >= SCOPE_N) { scope_i = 0; scope_passes++; }
		rf_quick_tune(scope_hz(scope_i));
		return;
	}
	if (nx_tx) {				// NXDN (1 talking, 2 ending) or YSF (3, 4) transmit: as P25's below
		if (nx_tx == 3 && ysftx_dtmf_done()) nx_tx = 4;	// EA7JRS: DTMF keys to the gateway: they are out
		int y = nx_tx >= 3, talking = nx_tx == 1 || nx_tx == 3 || nx_tx == 5 || nx_tx == 7;
		if (nx_tx >= 7) dstartx_poll(); else if (nx_tx >= 5) m17tx_poll(); else if (y) ysftx_poll(); else nxdntx_poll();
		phy_poll();
		tx_ms += ms;
		if (talking && tot_s && tx_ms >= tot_s * 1000) { if (nx_tx >= 7) dstartx_stop(); else if (nx_tx >= 5) m17tx_stop(); else if (y) ysftx_stop(); else nxdntx_stop(); nx_tx++; talking = 0; why = "Transmit timeout"; changed = 1; }
		static uint32_t nx_end;
		if (!talking) nx_end += ms;
		if ((!talking && (!phy_busy() || nx_end > 3000)) || (talking && !phy_busy())) {
			if (phy_busy()) phy_abort();
			if (talking) why = "Transmit stopped (no slots)";
			nx_end = 0; nx_tx = 0; txing = 0; rv.tx = 0; changed = 1;
			tune();
			if (ptt_again && !talking) { ptt_again = 0; radio_ptt(1); }	// test4: PTT held again meanwhile
		}
		return;
	}
	if (text_tx) {				// a WaveX text packet on the physical layer
		phy_poll();
		static uint32_t tt; tt += ms;
		if (!phy_busy() || tt > 6000) { if (phy_busy()) phy_abort(); tt = 0; text_tx = 0; txing = 0; rv.tx = 0; rv.auto_tx = 0; changed = 1; tune(); }
		return;
	}
	if (ssdv_tx) {				// EA7JRS: an SSDV image on the physical layer (long: many 30 ms slots, up to ~50 s)
		phy_poll();
		static uint32_t st; st += ms;
		if (!phy_busy() || st > 120000) { if (phy_busy()) phy_abort(); st = 0; ssdv_tx = 0; txing = 0; rv.tx = 0; changed = 1; tune(); }
		return;
	}
	if (p25_tx) {				// P25 transmit: encode, build units, the physical layer sends them
		p25tx_poll();
		phy_poll();
		tx_ms += ms;
		if (p25_tx == 1 && tot_s && tx_ms >= tot_s * 1000) { p25tx_stop(); p25_tx = 2; why = "Transmit timeout"; changed = 1; }
		if (p25_tx == 2 && tx_ms > 0) {
			static uint32_t end_ms;
			end_ms += ms;
			if (!phy_busy() || end_ms > 3000) {	// the terminator is out (or something hung): receive again
				if (phy_busy()) phy_abort();
				end_ms = 0;
				p25_tx = 0; txing = 0; rv.tx = 0; changed = 1;
				tune();
				if (ptt_again) { ptt_again = 0; radio_ptt(1); }	// test4: PTT held again meanwhile
			}
		} else if (p25_tx == 1 && !phy_busy()) {	// the watchdog stopped it
			// test4: PTT is still held: key up again (a new header, the voice goes on after a short gap), up to three
			// times in an over; only then give up with the message
			p25tx_cfg_t c = { p25_tx_nac, p25_tx_tg, saved.dmr_id, 1, 2 };
			if (p25_rekeys < 3) {
				p25_rekeys++;
				p25tx_start(&c);
				if (phy_tx_begin(radio_tx_hz(), power_now(), 1800, 0x5F, p25tx_chunk, p25tx_pcm)) return;
			}
			p25_tx = 0; txing = 0; rv.tx = 0; changed = 1; why = "Transmit stopped (no slots)";
			tune();
		}
		return;
	}
	if (tap_mode) {				// NXDN / P25: samples from the tap, frames to voice
		static int16_t buf[256];
		static uint32_t busy, span_ms;
		uint32_t t0 = board_ticks();
		if (trunk_p2 && !(tap_mode == 3 && trunk_on && trunk_voice)) { p25p2r_close(); trunk_p2 = 0; p25_rx_reset(); }	// EA7JRS: off the Phase 2 slot, however it was left
		// 1.4: every half the interrupt took (after a long pass several wait), up to four a pass
		if (tap_mode == 16) {		// EA7JRS: the 32 kHz tap, every half waiting (4 every 32 ms), counted
			int k;
			uint32_t t1 = board_ticks();
			while ((k = c7_audio_half(buf)) > 0) { wtap_count(buf, k); if (tr) tetra_rx_samples(tr, buf, (uint16_t)k); }
			if (tr) { tr_ms += ms; tetra_rx_tick(tr, tr_ms, (int16_t)rf_level()); }
			busy += board_ticks() - t1; span_ms += ms;
			if (span_ms >= 1000) { radio_wtap.load = (uint8_t)(busy / (84000u * span_ms / 100u)); busy = 0; span_ms = 0; }
			if (radio_wtap.voice) voice_idle_check();
			wtap_second(ms);
			tetra_view_now();
			return;
		}
		int n = c7_audio_half(buf);
		for (int more = 0; n && more < 3; more++) {
			if (tap_mode == 3) { if (trunk_p2) p25p2r_samples(buf, n); else p25_samples(buf, n); } else if (tap_mode == 6) ysf_samples(buf, n);
			else if (tap_mode == 8) m17_samples(buf, n); else if (tap_mode == 9) dstar_samples(buf, n); else if (tap_mode == 10) pocsag_samples(buf, n);
			else if (tap_mode == 11) tonefind_samples(buf, n); else if (tap_mode == 17) selcall_samples(buf, n); else if (tap_mode == 15) aprs_fsk_samples(buf, n); else if (tap_mode == 12) ssdvrx_samples(buf, n); else if (tap_mode == 13) b406_samples(buf, n); else if (tap_mode == 14) dsc_samples(buf, n);
			else if (tap_mode == 7) wxtext_samples(buf, n); else nxdn_samples(buf, n);
			n = c7_audio_half(buf);
		}
		uint8_t on;
		if (tap_mode == 3) {
			if (trunk_p2) { if (n) p25p2r_samples(buf, n); p25p2r_poll(ms); } else { if (n) p25_samples(buf, n); p25_poll(); }
			on = p25.active; rv.nac = p25.nac; if (trunk_on) trunk_tick(ms);
		}
		else if (tap_mode == 6) {
			if (n) ysf_samples(buf, n);
			ysf_poll(); on = ysf.active;
			// EA7JRS: a Yaesu radio's GPS: to the APRS list and the group watch, once per transmission or every 20 s
			static uint32_t gps_seen, gps_age = 99999; static char gps_who[11];
			if (gps_age < 99999) gps_age += ms;
			if (ysf.gps_seq != gps_seen && ysf.src[0]) {
				gps_seen = ysf.gps_seq;
				if (strcmp(gps_who, ysf.src) || gps_age >= 20000) {
					strcpy(gps_who, ysf.src); gps_age = 0;
					aprs_heard_c4fm(ysf.src, ysf.gps_lat, ysf.gps_lon, ysf.gps_radio);
				}
			}
		}
		else if (tap_mode == 8) {
			if (n) m17_samples(buf, n);
			m17_poll(); on = m17.active;
			// EA7JRS: an M17 radio's GNSS position (the LSF's META): to the APRS list and the group watch, as C4FM's
			static uint32_t m17_seen, m17_age = 99999; static char m17_who[10];
			if (m17_age < 99999) m17_age += ms;
			if (m17.gps_seq != m17_seen && m17.src[0] && m17.src[0] != '#') {
				m17_seen = m17.gps_seq;
				if (strcmp(m17_who, m17.src) || m17_age >= 20000) {
					strcpy(m17_who, m17.src); m17_age = 0;
					const m17_gnss_t *g = &m17.gps;
					aprs_heard_m17(m17.src, g->lat_e5, g->lon_e5, g->type, g->course, g->speed_kmh, g->alt_m, m17_meta_text());
				}
			}
		}
		else if (tap_mode == 9) { if (n) dstar_samples(buf, n); dstar_poll(); on = dstar.active; }
		else if (tap_mode == 10) {	// the Pager: POCSAG and FLEX on the same flat audio (Settings > Pager mode picks)
			if (n) { if (pager_mode != 2) pocsag_samples(buf, n); if (pager_mode != 1) flex_samples(buf, n); }
			on = (uint8_t)((pager_mode != 2 && pocsag_busy()) || (pager_mode != 1 && flex_busy()));
		}
		else if (tap_mode == 11) { if (n) tonefind_samples(buf, n); on = 0; }	// the tone finder
		else if (tap_mode == 17) { if (n) selcall_samples(buf, n); on = 0; }	// EA7JRS: 5-tone SELCALL
		else if (tap_mode == 15) { if (n) aprs_fsk_samples(buf, n); on = (uint8_t)aprs_fsk_busy(); aprs_rx_busy = on; }	// APRS FSK 4800 (EA7JRS)
		else if (tap_mode == 12) { if (n) ssdvrx_samples(buf, n); on = 0; }	// SSDV (EA7JRS)
		else if (tap_mode == 13) { if (n) b406_samples(buf, n); on = (uint8_t)b406_busy(); }	// 406 MHz beacons (EA7JRS)
		else if (tap_mode == 14) { if (n) dsc_samples(buf, n); on = (uint8_t)dsc_busy(); }	// Marine DSC (EA7JRS)
		else if (tap_mode == 7) {
			if (n) wxtext_samples(buf, n);
			{ static int hushed; int h = wxtext_hush(); if (h != hushed) { hushed = h; rf_mute(h); } }	// no warble on the speaker
			on = 0;
			if (wxtext_poll(ms, 0)) text_send_now();	// a message (or our reply) to send now
		}
		else {
			if (n) nxdn_samples(buf, n);
			nxdn_poll(); on = nxdn.active;
			if (nxt_on) nxt_tick(ms);
		}
		busy += board_ticks() - t0;		// 84 MHz ticks spent demodulating and decoding
		span_ms += ms;
		if (span_ms >= 1000) {
			uint32_t pc = 84000u * span_ms / 100u;
			dsp_load = (uint8_t)(busy / pc); busy = 0; span_ms = 0;
			p25_load[0] = (uint8_t)(p25_t_dem / pc); p25_load[1] = (uint8_t)(p25_t_fec / pc); p25_load[2] = (uint8_t)(p25_t_voc / pc);
			p25_t_dem = p25_t_fec = p25_t_voc = 0;
		}
		if (on != rv.rx) { rv.rx = on; rv.level = rv.rx ? 9 : 0; changed = 1; }
		if (tap_mode != 7 && tap_mode != 10 && tap_mode != 12 && tap_mode != 13 && tap_mode != 14 && scan_digital(ms, on)) changed = 1;
		if ((tap_mode >= 2 && tap_mode <= 9 && tap_mode != 7) || ((tap_mode == 10 || tap_mode == 13 || tap_mode == 14) && on_b) || (tap_mode == 15 && (dual || on_b))) dual_tick(ms, on);	// EA7JRS: dual watch (digital + POCSAG + 406 EPIRB + DSC 70 + FSK 4800)
		return;
	}
	if (dmr_active()) {			// DMR: the modem does the work; show the call
		dmr_poll();
		if (dmr_bset != saved.x[3] && dmr_bset <= 4) { saved.x[3] = dmr_bset; settings_dirty(); }	// 1.3: the set-up it found is kept
		if (txing && !dmr_transmitting()) {	// it ended by itself: the repeater didn't wake
			dmr_tx_cleanup();
			txing = 0; rv.tx = 0; changed = 1;
			if (dmr_tx_failed()) rpt_fail = 1;
			if (dmr_tx_failed() && roam_on && !vfo) { roam_bad_add(zone_chan(zone, idx)->rx); radio_roam_now(); }	// EA7JRS: left out for 5 min
			why = dmr_tx_failed() == 2 ? "Repeater lost" : dmr_tx_failed() ? "Repeater didn't answer" : sms_tx == 2 ? "Position sent" : sms_tx == 4 ? "" : sms_tx == 3 ? "Call update sent" : sms_tx ? "Message sent" : "Transmission ended";
			if (sms_tx == 1) for (int i = dmr_nmsg - 1; i >= 0; i--) if (dmr_msgs[i].mine && dmr_msgs[i].st == DMR_ST_SENDING) { dmr_msgs[i].st = (uint8_t)(dmr_tx_failed() ? DMR_ST_FAILED : DMR_ST_SENT); dmr_msg_seq++; break; }	// EA7JRS: mark the Chats bubble
			sms_tx = 0;
			return;
		}
		if (txing && dmr_tx_woke_take()) { why = "Repeater OK"; rpt_ok = 1; changed = 1; }
		if (txing) { tx_ms += ms; if (tot_s && tx_ms >= dmr_tot_limit(tot_s) * 1000) { radio_ptt(0); why = "Transmit timeout"; changed = 1; } return; }	// EA7JRS 2.1.45: DMR: 180 s at most (ETSI TS 102 361-2, 6.1)
		// 1.5 (GitHub #75): an answer owed to a stock radio (private call request, radio check, call alert, a confirmed
		// text): only with Settings > DMR replies on, on a channel that transmits, not as the cable's hotspot or scanning
		dmr_set_my_id(saved.dmr_id);
		{
			int may = dmr_replies && saved.dmr_id && !hot_on && !t3_on && !scanning && (vfo || zone_chan(zone, idx)->tx);
			if (dmr_reply_poll(radio_tx_hz(), power_now(), may)) { sms_tx = 4; txing = 1; tx_ms = 0; rv.tx = 1; rv.rx = 0; changed = 1; return; }
		}
		if (t3_on) {
			static uint32_t terms; uint32_t hz; int ts;
			int ended = dmr_stats.terms != terms; terms = dmr_stats.terms;
			if (t3_poll(ms, dmr_call.active, ended, &hz, &ts)) {
				int cc = vfo ? vfo_cc : zone_chan(zone, idx)->cc;
				dmr_stop(); dmr_start(hz, cc, ts); dmr_set_repeater(0); rf.hz = hz; changed = 1;
			}
		} else if ((roam_on || roam_force) && !vfo && !hot_on) roam_tick(ms);
		static uint32_t seq;
		uint8_t on = dmr_call.active && !dmr_call.filtered;	// 1.1.3: a group the receive list leaves out isn't shown
		if (on != rv.rx || dmr_call.seq != seq) {
			seq = dmr_call.seq;
			rv.rx = on; rv.level = on ? 9 : 0;
			// EA7JRS (#66, "TG 0 instead of the programmed talk group"): when the call ends the card goes back to the
			// channel's own talk group; it kept the last call's destination, 0 when the frame had none, until a retune
			rv.src = dmr_call.src; rv.tg = on || dmr_call.dst ? dmr_call.dst : ch_tg(); rv.group = on ? dmr_call.group : (uint8_t)ch_group();
			if (on) {			// the Recent list gets the caller
				memmove(&recent[1], &recent[0], sizeof recent[0] * (NRECENT - 1));
				recent_t *rc = &recent[0];
				memset(rc, 0, sizeof *rc);
				char *p = rc->name; uint32_t v = dmr_call.src, d = 10000000; int st = 0;
				while (d) { int dig = (int)(v / d % 10); if (dig || st || d == 1) { *p++ = (char)('0' + dig); st = 1; } d /= 10; }
				*p = 0;
				{ char c8[8], n16[16]; if (iddb_find(dmr_call.src, c8, n16)) memcpy(rc->name, c8, 8); }	// the callsign, when the ID database has it
				rc->hz = rf.hz; rc->src = dmr_call.src; rc->hour = rv.hour; rc->minute = rv.minute; rc->day = rv.day; rc->month = rv.month;
				if (recent_n < NRECENT) recent_n++;
			}
			changed = 1;
		}
		static uint32_t alias_src;		// the talker's alias, once it's in, names the call in Recent
		if (on && dmr_call.alias[0] && alias_src != dmr_call.src && recent_n) {
			alias_src = dmr_call.src;
			strncpy(recent[0].name, dmr_call.alias, sizeof recent[0].name - 1);
			recent[0].name[sizeof recent[0].name - 1] = 0;
		}
		if (scan_digital(ms, on)) changed = 1;
		if (!t3_on) dual_tick(ms, on);	// EA7JRS: dual watch with DMR in use (bug 25: B was never looked at)
		return;
	}
	if (txing) {
		tx_ms += ms;
		if (tot_s && tx_ms >= tot_s * 1000) { radio_ptt(0); why = "Transmit timeout"; changed = 1; }
		return;
	}
	if (hold) return;
	acc += ms;
	if (acc < 20) return;
	uint32_t dt = acc; acc = 0;
	roam_fm_tick(dt);	// EA7JRS: analog repeater roaming (on the Repeaters zone, by GPS; no-op otherwise), before any idle early-out
	if (!scanning && idle_extra(dt)) return;
	rf_poll(mon ? -1 : b_peek ? side_sq(&sb) : sq_now());	// (EA7JRS: a look at B: B's squelch) (1.3: Monitor is told apart from squelch 0: it opens past a tone or code too)
	// 1.1.3: the meter shows S0 while the squelch is shut (as the UV-32 does), and takes off whatever this radio's
	// quiet reading here sits over the usual -112 dBm: an empty channel showed S5-S6, and S8-S9 where a radio reads high
	int md = rf.dbm;
	if (rf.quiet > -112 && rf.quiet < 0) md -= rf.quiet + 112;
	// 1.3: a signal without the tone or code this channel listens for: muted as it should be, but the screen showed
	// nothing at all (S0), as if the radio were deaf. It is "blocked": the meter shows it and the home screen says why
	uint8_t rx = rf.open, blocked = !rx && rf.carrier && !scanning && !digital_now() && radio_tone() != 0;
	uint8_t lv = rx || blocked ? level_of(md) : 0;
	if (!b_peek) {	// (EA7JRS: a 60 ms look at B is not the side in use)
		heard(rx, rf.dbm);
		if (rx != rv.rx || lv != rv.level || blocked != rv.blocked) { rv.rx = rx; rv.level = lv; rv.blocked = blocked; changed = 1; }
	}
	if (scanning) {
		// a signal stops the scan; it moves on 3 s after the signal ends, or after 80 ms on a quiet channel
		// (a digital channel: its decoder takes over when found, and the signal level says when it has ended)
		int sig = scan_heard && digital_now() ? rf.dbm >= scan_dbm : rf.open;
		if (sig) {
			if (!scan_heard) {
				scan_heard = 1; scan_on_ms = 0; scan_dbm = rf.dbm - 12 < -125 ? -125 : rf.dbm - 12; tune();	// the channel as it is set (tone, decoder)
				if (scan_mode == 2) { scanning = 0; view(); return; }	// Stop: the scan ends here
			}
			scan_ms = 0;
			if (scan_mode == 1 && (scan_on_ms += dt) >= 5000) { scan_heard = 0; scan_next(); }	// 5 s: on, signal or not
			return;
		}
		scan_ms += dt;
		if (prio_on && !vfo && !scan_heard && radio_prio(0, 0) && (prio_ms += dt) >= 2000) {	// a look at the priority channel
			prio_ms = 0; rf_quick_tune(zone_chan(prio_z, prio_i)->rx); delay_ms(25); rf_poll(rv.sq);
			if (rf.open) { zone = prio_z; idx = prio_i; scan_peek(); scan_heard = 1; scan_on_ms = 0; scan_dbm = rf.dbm - 12; tune(); why = "Priority channel"; changed = 1; return; }
			scan_peek();
		}
		if (scan_ms >= (scan_heard ? 3000u : 80u)) { scan_ms = 0; scan_heard = 0; scan_next(); }
		return;
	}
	dual_tick(dt, rx);
}

int radio_measure(uint32_t hz)		// tune, let the receiver settle, read the signal (the weather search)
{
	rf_tune(hz, 1, 0);
	delay_ms(90);
	return rf_level();
}

static const char *boot_note;		// something to say once the screen is up (radio_boot_note)
const char *radio_boot_note(void) { const char *n = boot_note; boot_note = 0; return n; }
#ifdef WAVEX_MINE
// WAVEX_NORPT: a personal build kept clean of repeaters, offsets and tones (the owner's choice, for now). The list
// goes in without its repeater channels (the ones that send on another frequency) and without tones or codes, and
// once (saved.x[25]) what is already on the radio is cleaned the same way: your zones and the Memories lose their
// repeater channels and their tones, and a repeater list loaded from the website is emptied. main.c then has the
// interface clear the VFO's offset, tone and code (ui_clean_start).
#ifdef WAVEX_NORPT
static int is_split(const chan_t *c) { return c->tx && c->tx != c->rx; }
#define MINE_KEPT(i) (!is_split(&mine[i]))
#define MINE_TONE(t) 0
static const chan_t *mine_get(int i) { static chan_t c; if (!MINE_KEPT(i)) return 0; c = mine[i]; c.rx_tone = c.tx_tone = 0; return &c; }
#else
#define MINE_KEPT(i) 1
#define MINE_TONE(t) (t)
static const chan_t *mine_get(int i) { return &mine[i]; }
#endif
static int mine_rank(int i) { int k = 0; if (i >= NMINE || !MINE_KEPT(i)) return 0; for (int j = 0; j < i; j++) k += MINE_KEPT(j); return k; }	// its place in the zone (0 when it is left out)
static void mine_import(void)
{
	if (saved.x[139] == MINE_DONE) return;
	int was_zc = ZC, was_mine = ZC + CPZ, nz = -1, fresh = 0, kept = 0;
	for (int i = 0; i < NMINE; i++) kept += MINE_KEPT(i);
	for (int k = 0; k < chans_zones(); k++)		// there already (the settings were reset): nothing to do
		if (!strcmp(chans_zone_name(k), "My channels") && (chans_zone_len(k) == NMINE || chans_zone_len(k) == kept)) nz = k;
	if (nz < 0) {
		// (an empty last zone of that name, made with # or left when this was cut short, is filled instead of a second one)
		int last = chans_zones() - 1;
		if (last >= 0 && !strcmp(chans_zone_name(last), "My channels") && !chans_zone_len(last)) nz = last;
		else { nz = chans_new_zone("My channels"); fresh = 1; }
		if (nz < 0) return;				// no room: the list stays as it was
		int ok = chans_append(nz, mine_get, NMINE) == kept;
		chans_load();
		for (int i = 0, at = 0; ok && i < NMINE; i++) {	// read back: every channel as it was built in
			if (!MINE_KEPT(i)) continue;
			const chan_t *c = chans_get(nz, at++);
			ok = c->rx == mine[i].rx && c->tx == mine[i].tx && c->rx_tone == MINE_TONE(mine[i].rx_tone) && c->tx_tone == MINE_TONE(mine[i].tx_tone);
			for (int k = 0; ok && k < 14 && (c->name[k] || mine[i].name[k]); k++) ok = c->name[k] == mine[i].name[k];	// (a record keeps 14 letters)
		}
		if (!ok) { chans_delete_zone(nz); chans_load(); return; }	// not as it should be: the list stays as it was
		boot_note = "Your list is now the zone My channels";
		// what was on the list is on the new zone, same channel; with a zone more of yours, the numbers of the zones
		// after them moved up one (not when an empty zone already there was filled)
		// (channels left out: the ones after them have moved up)
		if (saved.zone == was_mine) { int i = mine_rank(saved.idx | saved.x[122] << 8); saved.idx = (uint8_t)i; saved.x[122] = (uint8_t)(i >> 8); }
		if (saved.x[140] == 0xB1 && !saved.x[141] && saved.x[142] == was_mine) { int i = mine_rank(saved.x[143] | saved.x[144] << 8); saved.x[143] = (uint8_t)i; saved.x[144] = (uint8_t)(i >> 8); }
		if (saved.x[123] && saved.x[123] - 1 == was_mine) {
			int i = saved.x[124] | saved.x[125] << 8;
			if (i < NMINE && MINE_KEPT(i)) { i = mine_rank(i); saved.x[124] = (uint8_t)i; saved.x[125] = (uint8_t)(i >> 8); } else saved.x[123] = 0;
		}
		#define MINE_MOVE(zv) ((zv) == was_mine ? 3 + nz : fresh && (zv) >= was_zc ? (zv) + 1 : (zv))
		saved.zone = (uint8_t)MINE_MOVE(saved.zone);
		if (saved.x[140] == 0xB1 && !saved.x[141]) saved.x[142] = (uint8_t)MINE_MOVE(saved.x[142]);	// the other side
		if (saved.x[123]) saved.x[123] = (uint8_t)(MINE_MOVE(saved.x[123] - 1) + 1);			// the priority channel
		#undef MINE_MOVE
	}
	saved.x[139] = MINE_DONE;
	settings_dirty();
}
#ifdef WAVEX_NORPT
#define CLEAN_DONE 0xC1
extern uint8_t port_sect[4096];
static int clean_n = -1;		// how many channels the clean-up took out this time (-1: it did not run)
int radio_boot_clean(void) { int n = clean_n; clean_n = -1; return n; }
static int rec_at(int z, int i) { return z >= 3 && z < ZC ? chans_rec_of(z - 3, i) : -1; }
static int rec_find(int z, int rec) { for (int i = 0, n = chans_zone_len(z - 3); i < n; i++) if (chans_rec_of(z - 3, i) == rec) return i; return -1; }
static void mine_clean(void)
{
	if (saved.x[25] == CLEAN_DONE) return;
	// where the radio is (this side, the other side, the priority channel), by record: each follows its channel to its
	// new place in the zone, or goes to the zone's first when its channel went
	int a_z = saved.zone, a_rec = saved.vfo ? -1 : rec_at(a_z, saved.idx | saved.x[122] << 8);
	int b_z = saved.x[142], b_rec = saved.x[140] == 0xB1 && !saved.x[141] ? rec_at(b_z, saved.x[143] | saved.x[144] << 8) : -1;
	int p_z = saved.x[123] - 1, p_rec = saved.x[123] ? rec_at(p_z, saved.x[124] | saved.x[125] << 8) : -1;
	int gone = 0;
	for (int k = 0; k < chans_zones(); k++) { int n = chans_remove_where(k, is_split); if (n > 0) gone += n; }
	chans_load();
	for (int k = 0; k < chans_zones(); k++)		// the channels that stay: without a tone or code
		for (int i = 0, n = chans_zone_len(k); i < n; i++) {
			const chan_t *c = chans_get(k, i);
			if (c->rx && (c->rx_tone || c->tx_tone)) { chan_t e = *c; e.rx_tone = e.tx_tone = 0; chans_set(k, i, &e); }
		}
	if (a_rec >= 0) { int i = rec_find(a_z, a_rec); if (i < 0) i = 0; saved.idx = (uint8_t)i; saved.x[122] = (uint8_t)(i >> 8); }
	if (b_rec >= 0) { int i = rec_find(b_z, b_rec); if (i < 0) i = 0; saved.x[143] = (uint8_t)i; saved.x[144] = (uint8_t)(i >> 8); }
	if (p_rec >= 0) { int i = rec_find(p_z, p_rec); if (i < 0) saved.x[123] = 0; else { saved.x[124] = (uint8_t)i; saved.x[125] = (uint8_t)(i >> 8); } }
	for (int i = 0; i < NMEM; i++) {
		mem_t *m = &saved.mem[i];
		if (m->used && m->tx && m->tx != m->rx) { m->used = 0; gone++; }
		m->rx_tone = m->tx_tone = 0;
	}
	mem_build();
	if (radio_repeaters_web() > 0) {	// a list from the website: its header sector blank again (the PC page loads another)
		memset(port_sect, 0xFF, 4096);
		if (flash_save(FLASH_RPT, port_sect, 4096)) radio_repeaters_reload();
	}
	saved.x[25] = CLEAN_DONE; settings_dirty();
	clean_n = gone;
}
#endif
#endif
// 1.3 test5: which DMR color codes are received (Tools > DMR check, key 5; saved.x[2]): 0 by the RF section (the newer
// one only the channel's code, dmr.c), 1 only the channel's code, 2 every code. set < 0 only reads it
int radio_dmr_cc_mode(int set)
{
	if (set >= 0 && set <= 2 && set != dmr_cc_mode) {
		saved.x[2] = dmr_cc_mode = (uint8_t)set; settings_dirty();
		if (dmr_active() && !txing) tune();
	}
	return dmr_cc_mode;
}
// 1.3 test6: the newer RF section's DMR receive set-up (dmr.c, at dmr_bset; Tools > DMR check, key 9; saved.x[3]):
// 0 finds one itself, 1..4 that one. set < 0 only reads it
int radio_dmr_bset(int set)
{
	if (set >= 0 && set <= 4 && set != dmr_bset) { dmr_bset_set(set); saved.x[3] = dmr_bset; settings_dirty(); }
	return dmr_bset;
}
void radio_init(void)
{
	r_up = 1;
	dstar_gps_line = dstar_gps;		// (EA7JRS: D-PRS)
	dstar_data_rx = port_dv_rx;		// (EA7JRS: D-RATS)
	dmr_cc_mode = saved.x[2] <= 2 ? saved.x[2] : 0;
	dmr_bset = saved.x[3] <= 4 ? saved.x[3] : 0;
	aprs_init();		// APRS+: the APRS settings, the decoders
	codeplug_read();
	mem_build();
	if (saved.last_lat != 0x7FFFFFFF) radio_sort_repeaters(saved.last_lat, saved.last_lon);	// the last GPS position
	else radio_sort_repeaters(0, 0);	// no position yet: the list's own order (by area)
	chans_load();
#ifdef WAVEX_MINE
	mine_import();
#ifdef WAVEX_NORPT
	mine_clean();
#endif
#endif
	if (saved.x[123]) { prio_z = saved.x[123] - 1; prio_i = saved.x[124] | saved.x[125] << 8; }
	vfo = saved.vfo; zone = saved.zone; idx = saved.idx | saved.x[122] << 8;
	if (saved.vfo_hz >= 16000000 && saved.vfo_hz <= 1300000000) vfo_hz = saved.vfo_hz;
	if (zone >= zone_count() || !zone_len(zone)) { zone = 0; idx = 0; }
	if (idx >= zone_len(zone)) idx = 0;
	tune();
}

// 1.1.3: an old radio zone (or any zone) copied into a new zone of yours, channels and all (Radio Foundry / stock
// codeplug import: GitHub #18, Discord). Returns the new zone's number, -1 if there was no room
// 1.2: your zones come before the old radio zones (and a personal list) in the zone numbers, so adding or deleting one of
// yours moves those by one. The zone in use follows it; before, copying an old zone (5) copied the new empty zone
// instead (0 channels), and a new or deleted zone could leave the radio on another zone's channel
int radio_new_zone(const char *name)
{
	int was = ZC, nz = chans_new_zone(name);
	if (nz >= 0 && zone >= was) zone++;
	if (nz >= 0) changed = 1;
	return nz;
}
int radio_delete_zone(int z)		// z: a zone number, one of yours
{
	if (!zone_is_mine(z)) return 0;
	int ok = chans_delete_zone(z - 3);
	if (ok) {
		if (zone == z) { zone = 0; idx = 0; if (!vfo) tune(); }
		else if (zone > z) zone--;
		changed = 1;
	}
	return ok;
}
static int copy_src;
static const chan_t *copy_get(int i) { const chan_t *c = zone_chan(copy_src, i); return c->rx ? c : 0; }
int radio_copy_zone(int z)
{
	if (z < ZC || z >= zone_count()) return -1;
	char nm[80]; strncpy(nm, zone_name(z), 16); nm[16] = 0;
	int k = z - ZC, n = zone_len(z), nz = radio_new_zone(nm[0] ? nm : "Zone");
	if (nz < 0) return -1;
	z = ZC + k;				// where the old zone is now
	copy_src = z;
	int done = chans_append(nz, copy_get, n);	// 1.3: in a few sector writes (three for each channel before: a long wait)
	chans_load();
	changed = 1;
	return done || !n ? 3 + nz : -1;
}
void radio_codeplug_hide(int on)		// 1.1.3
{
	on = !!on;
	if (on == cp_hide) return;
	int was_cp = zone >= ZC && zone < ZC + CPZ;
	cp_hide = on;
	if (!vfo && (was_cp || zone >= zone_count() || idx >= zone_len(zone))) { zone = 0; idx = 0; }
	tune(); changed = 1;
}
void radio_channels_reload(void)		// the website wrote new channels: the zone list again, back to a safe channel
{
	int was_mine = zone_is_mine(zone), after = zone >= ZC ? zone - ZC : -1;
	chans_load();
	if (after >= 0) zone = ZC + after;	// 1.2: an old radio zone in use stays the same zone when the number of yours changed
	if (was_mine || zone >= zone_count() || idx >= zone_len(zone)) { if (!vfo) { zone = 0; idx = 0; } }
	tune(); changed = 1;
}
