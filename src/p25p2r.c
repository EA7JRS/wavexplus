// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: P25 Phase 2 (TDMA) receive on the radio (p25p2r.h).
#include <string.h>
#include "p25p2r.h"
#include "p25p2/p25p2_frm.h"
#include "p25p2/p25p2_dem.h"
#include "p25.h"
#include "ambe.h"
#include "codec.h"
#include "conceal.h"
#include "voice.h"

p25p2r_state_t p25p2r;
static p25p2_rx_t rx;
static p25p2_frm_t frm;
static p25p2_dem_t dem;
static conceal_t cc;
#define NVF 16				// voice frames waiting for the vocoder: a burst brings four at once
static uint8_t vf[NVF][P25P2_VOICE_BYTES];
static uint32_t vf_head, vf_tail, quiet_ms;

static void call_info(const p25p2_call_t *c)
{
	p25p2r.enc = (uint8_t)p25p2_call_encrypted(c);
	// the screen's P25 card shows what p25 holds: the talk group or the unit called, the caller, the algorithm
	if (c->have_dst) { p25.group = c->group; if (c->group) p25.tg = (uint16_t)c->dst; else p25.dst = c->dst; p25.lc_ok = 1; }
	if (c->have_src) p25.src = c->src;
	if (c->have_alg) { p25.alg = c->algid; p25.key = c->kid; p25.es_ok = 1; }
	else if (p25p2r.enc) { p25.alg = 0; p25.es_ok = 1; }		// (the service options say encrypted, the algorithm not known yet)
}
static void on_start(const p25p2_call_t *c, void *ctx) { (void)ctx; p25p2r.calls++; p25p2r.ended = 0; call_info(c); }
static void on_update(const p25p2_call_t *c, void *ctx) { (void)ctx; call_info(c); }
static void on_voice(const uint8_t frame[P25P2_VOICE_BYTES], uint8_t errs, void *ctx)
{
	(void)ctx; (void)errs;
	p25p2r.frames++; quiet_ms = 0; p25p2r.active = 1;
	if (vf_head - vf_tail >= NVF) vf_tail++;			// the vocoder fell behind: the oldest goes
	memcpy(vf[vf_head % NVF], frame, P25P2_VOICE_BYTES); vf_head++;
}
static void on_end(p25p2_why_t why, void *ctx) { (void)ctx; if (why != P25P2_WHY_NONE) p25p2r.ended = 1; }	// (NONE: another talker took the channel)
static void on_why(p25p2_why_t why, void *ctx) { (void)ctx; p25p2r.why = (uint8_t)why; }
static const p25p2_sink_t sink = { on_start, on_update, on_voice, on_end, on_why, 0 };

static void on_sym(uint8_t dibit, void *ctx)
{
	(void)ctx;
	p25p2_frm_sym(&frm, dibit);
	p25p2_dem_train(&dem, p25p2_frm_locked(&frm));
}
void p25p2r_open(int slot, int sys, uint32_t wacn, uint16_t sysid, uint16_t nac)
{
	p25p2_sys_t s = { wacn, sysid, nac };
	memset(&p25p2r, 0, sizeof p25p2r);
	p25p2r.open = 1; p25p2r.slot = (uint8_t)(slot & 1); p25p2r.why = P25P2_WHY_NO_SIGNAL;
	vf_head = vf_tail = 0; quiet_ms = 0; conceal_reset(&cc);
	p25p2_rx_init(&rx, &sink, 0);
	p25p2_frm_init(&frm, &rx);
	p25p2_dem_init(&dem, 0, on_sym, 0);		// the copy's sense is the one P25 Phase 1 takes (fsk4.c), not upside down
	p25p2_rx_open(&rx, p25p2r.slot, sys ? &s : 0);
	p25.active = 0; p25.lc_ok = 0; p25.es_ok = 0; p25.alg = 0x80; p25.src = 0;
}
void p25p2r_close(void)
{
	if (!p25p2r.open) return;
	p25p2_rx_close(&rx);
	p25p2r.open = 0; p25p2r.active = 0; vf_tail = vf_head;
	p25.active = 0;
}
void p25p2r_samples(const int16_t *x, int n) { if (p25p2r.open) p25p2_dem_samples(&dem, x, n); }
void p25p2r_poll(uint32_t ms)
{
	if (!p25p2r.open) return;
	while (vf_head != vf_tail && voice_room()) {
		static uint8_t b[49];
		static int16_t pcm[CODEC_FRAME];
		int e0 = 0, r = ambe_decode_e0(vf[vf_tail % NVF], b, &e0);
		if (r < 0) p25p2r.bad++;
		if (!codec_ready() || conceal_ambe(&cc, b, r, e0) == CONCEAL_MUTE) memset(pcm, 0, sizeof pcm); else codec_decode(b, pcm);
		voice_out(pcm);
		vf_tail++;
	}
	voice_idle_check();
	if (quiet_ms < 60000) quiet_ms += ms;
	if (quiet_ms > 400) p25p2r.active = 0;
	p25p2r.locked = (uint8_t)p25p2_frm_locked(&frm);
	p25.active = p25p2r.active;
}
