// Copyright (C) 2026 Manuel - EA7JRS. SPDX-License-Identifier: GPL-3.0-or-later
// P25 trunking control-channel parsing (TSBK): grants, RFSS/network status, roaming (home vs another system) and the
// deny / queued responses. Feeds TSBK blocks straight into tsbk() (exposed with -DP25_TRUNKTEST) and checks p25t.
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "p25.h"

// what p25.c needs around it (none of it runs here: we only call tsbk())
uint32_t board_ticks(void) { return 0; }
void voice_out(const int16_t *p) { (void)p; } int voice_room(void) { return 0; } void voice_idle_check(void) {}
void imbe_decode(const int16_t *f, int16_t *p) { (void)f; (void)p; } void imbe_init(void) {}
uint32_t rf_rx_max(void) { return 0xFFFFFFFFu; }

extern void tsbk(const uint8_t *b);		// non-static under P25_TRUNKTEST

static int fails;
#define CHECK(c, ...) do { if (c) printf("ok   "); else { printf("FAIL "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

// Build a TSBK block: opcode, MFID 0 (standard), then the 64 argument bits laid out big-endian, as p25.c's ARG() reads
// them. set(at, n, val) places a field at argument-bit `at`, width n.
typedef struct { uint8_t op; uint64_t v; } tb;
static void set(tb *t, int at, int n, uint32_t val) { t->v |= ((uint64_t)val & ((1ULL << n) - 1)) << (64 - at - n); }
static void feed(tb *t)
{
	uint8_t b[12] = { 0 };
	b[0] = t->op; b[1] = 0;
	for (int i = 0; i < 8; i++) b[2 + i] = (uint8_t)(t->v >> (56 - 8 * i));
	tsbk(b);
}
static tb T(uint8_t op) { tb t = { op, 0 }; return t; }

int main(void)
{
	memset(&p25t, 0, sizeof p25t);

	// a channel identifier (id 0, FDMA 12.5 kHz): base 851.0125 MHz / 5 Hz, spacing 12500 / 125 Hz
	tb id = T(0x34); set(&id, 0, 4, 0); set(&id, 22, 10, 100); set(&id, 32, 32, 851012500u / 5u); feed(&id);
	CHECK((p25t.idens & 1) && p25t.base[0] == 851012500u && p25t.spacing[0] == 12500u, "channel identifier 0: base and spacing");

	// network status: WACN 0xABCDE, system 0x123 -> home captured, not roaming
	tb ns = T(0x3B); set(&ns, 8, 20, 0xABCDE); set(&ns, 28, 12, 0x123); feed(&ns);
	CHECK(p25t.wacn == 0xABCDE && p25t.sysid == 0x123, "network status: WACN and system id");
	CHECK(p25t.home_set && p25t.home_sysid == 0x123 && !p25t.roam, "first system locked is home, not roaming");

	// RFSS status of the same system: site 7, not roaming
	tb rf = T(0x3A); set(&rf, 12, 12, 0x123); set(&rf, 24, 8, 1); set(&rf, 32, 8, 7); feed(&rf);
	CHECK(p25t.site == 7 && p25t.rfss == 1 && !p25t.roam, "RFSS status: site 7, still home");

	// a control channel of another system -> roaming (amber on screen)
	tb rf2 = T(0x3A); set(&rf2, 12, 12, 0x456); set(&rf2, 24, 8, 2); set(&rf2, 32, 8, 3); feed(&rf2);
	CHECK(p25t.sysid == 0x456 && p25t.roam, "another system id: roaming");

	// back on the home system -> roaming clears
	tb rf3 = T(0x3A); set(&rf3, 12, 12, 0x123); set(&rf3, 24, 8, 1); set(&rf3, 32, 8, 7); feed(&rf3);
	CHECK(!p25t.roam, "home system again: roaming clears");

	// a denied response: service 0x02, reason 0x10 (system busy)
	tb dn = T(0x27); set(&dn, 2, 6, 0x02); set(&dn, 8, 8, 0x10); feed(&dn);
	CHECK(p25t.deny == 1 && p25t.deny_reason == 0x10 && p25t.deny_svc == 0x02 && p25t.denies == 1, "deny response: reason and service");

	// a queued response marks it differently
	tb qu = T(0x21); set(&qu, 8, 8, 0x20); feed(&qu);
	CHECK(p25t.deny == 2 && p25t.deny_reason == 0x20 && p25t.denies == 2, "queued response: marked as queued");

	// a group voice grant on a known channel clears the busy mark
	tb gr = T(0x00); set(&gr, 0, 8, 0); set(&gr, 8, 16, 0x0005); set(&gr, 24, 16, 0x1234); set(&gr, 40, 24, 0x9999); feed(&gr);
	CHECK(p25t.grants == 1 && p25t.g_head == 1 && !p25t.deny, "group voice grant: queued, busy mark cleared");

	// a manufacturer-specific block (MFID > 1) is ignored
	uint8_t mf[12] = { 0x3B, 0x90, 0,0,0,0,0,0,0,0,0,0 }; uint32_t before = p25t.tsbks; tsbk(mf);
	CHECK(p25t.tsbks == before + 1 && p25t.sysid == 0x123, "manufacturer block ignored, system id unchanged");

	printf("%s\n", fails ? "p25_trunk: FAIL" : "p25_trunk: all ok");
	return fails ? 1 : 0;
}
