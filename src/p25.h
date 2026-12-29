// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: P25 Phase 1 receive (conventional): frames from the 4FSK demodulator, voice through the IMBE vocoder
#pragma once
#include <stdint.h>
typedef struct {
	uint32_t frames, ldus, voice, bad;	// frames seen, voice frames, IMBE code words, code words with Golay errors
	uint32_t lc_ok, lc_bad, es_ok, nid_fixed;		// link-control blocks decoded / failed, encryption-sync blocks decoded
	uint16_t nac, tg, key;			// network access code, talkgroup (group calls), key ID
	uint32_t src, dst;			// the caller's ID, the called unit (unit-to-unit calls)
	uint8_t active, duid, group, alg;	// in a call, the last frame type, a group call, algorithm (0x80 clear)
} p25_state_t;
extern p25_state_t p25;
void p25_start(void);
void p25_samples(const int16_t *x, int n);
void p25_poll(void);
void p25_rx_reset(void);
extern uint32_t p25_t_dem, p25_t_fec, p25_t_voc;	// EA7JRS: ticks in the demodulator, the codes, the vocoder
extern uint8_t p25_load[3];		// the same as % of the last second (radio.c), for Radio check			// after a retune: hunt afresh, drop queued voice

// Trunking (receive): what the control channel says. Grants whose channel is known wait in a small queue
typedef struct {
	uint32_t base[16], spacing[16];		// channel identifiers: base and spacing in Hz
	uint16_t idens, tdma;			// identifiers known; the Phase 2 (TDMA) ones (bit per id)
	uint8_t slots[16];			// EA7JRS: channels a carrier of each identifier (1: FDMA; 2: the Phase 2 kind this radio follows)
	uint32_t phase2; uint16_t phase2_tg;	// grants on Phase 2 channels not followed (a kind this radio can't receive, or no codec), the last one's talk group
	uint32_t p2_calls;			// EA7JRS: Phase 2 grants followed
	uint32_t wacn; uint16_t sysid; uint8_t rfss, site, seen;
	// EA7JRS: roaming, like TETRA's — the first system locked is home; a later control channel of another system is roaming
	uint16_t home_sysid; uint32_t home_wacn; uint8_t home_set, roam;
	uint8_t deny, deny_svc, deny_reason;	// EA7JRS: the control channel's last refusal: 1 denied, 2 queued; the service and reason codes (TIA-102.AABC)
	uint32_t denies;
	uint32_t tsbks, bad, grants;
	uint32_t enc, oob, oob_hz;		// grants skipped: encrypted, on a band the radio can't receive (and the last such)
	uint32_t alt[2];			// secondary control channels the site announced (Hz)
	struct { uint32_t hz, src; uint16_t tg; uint8_t slot; } g[8];	// slot (EA7JRS): 0 / 1 of a Phase 2 carrier, 255 a Phase 1 channel
	uint32_t g_head, g_tail;
} p25_trunk_t;
extern p25_trunk_t p25t;
// EA7JRS: a channel number of a TDMA identifier counts the carrier's logical channels: the carrier is the number over
// the slots, the slot what is left (TIA-102.AABC). Its type (the identifier update's 4 bits) to slots: 0-2 FDMA, 3 two
// slots at 12.5 kHz (the Phase 2 voice channel this radio follows), 4 four slots, the rest two (RadioFoundry's table)
static inline uint8_t p25t_type_slots(unsigned type) { return (uint8_t)(type < 3 ? 1 : type == 4 ? 4 : 2); }
static inline uint32_t p25t_chan_hz(uint32_t ch, uint32_t base, uint32_t spacing, unsigned slots, uint8_t *slot)
{
	uint32_t n = ch & 0xFFF;
	if (slot) *slot = (uint8_t)(slots > 1 ? n % slots : 255);
	return base ? base + (slots > 1 ? n / slots : n) * spacing : 0;
}
uint32_t p25t_hz(uint32_t ch);
