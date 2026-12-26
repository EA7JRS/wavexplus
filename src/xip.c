// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: how the program flash is read (xip.h).
// Everything that touches the flash controller runs from RAM (.ramfunc: copied with .data at start-up), with interrupts
// off, and calls nothing: between the first write and the last the flash may not be readable at all.
#include "hw.h"
#include "board.h"
#include "xip.h"

#define RAMFUNC		__attribute__((section(".ramfunc"), noinline))
#define QUAD_ON		0x01000001u	// four-bit reads, input sample delay 1
#define DIV_FAST	2u
#define DIV_SLOW	4u		// the reset value: all the loader and the boot ROM can read with
#define FLASH_BASE	0x03000000u
#define FLASH_APP	0x0300C000u
#define SUM_WORDS	16384u		// the first 64 KB of the program
#define SUM_STEP	4096u		// and a word every 4 KB of the whole megabyte (the high address bits)

static xip_t st;

static inline void barrier(void) { __asm__ volatile ("sync" ::: "memory"); }

// What the flash gives, as one number: read before the change and after it
static RAMFUNC uint32_t flash_sum(void)
{
	uint32_t h = 2166136261u;
	const volatile uint32_t *p = (const volatile uint32_t *)FLASH_APP;
	for (uint32_t i = 0; i < SUM_WORDS; i++) h = (h ^ p[i]) * 16777619u;
	for (uint32_t a = 0; a < 0x100000u; a += SUM_STEP) h = (h ^ *(const volatile uint32_t *)(FLASH_BASE + a)) * 16777619u;
	return h;
}

static RAMFUNC void cache_as_found(void)
{
	CACHE_INV = 1;
	CACHE_CR = st.cache0 & ~1u;
	CACHE_REGION0 = st.region0;
	CACHE_CR = st.cache0;
	barrier();
}

// The fast mode: the flash is summed as it is read now, the mode changed, the cache turned off and emptied (so that the
// next reads are the flash's own and not the cache's), and it is summed twice more. The same three times: the mode
// stays. Anything else: back to the slow mode. Either way the cache goes back to what the loader left, on or off: only
// the way the flash is read changes (the display's and the serial ports' waits are counted loops, timed with that cache).
static RAMFUNC int go_fast(void)
{
	uint32_t psr;
	__asm__ volatile ("mfcr %0, psr\n\tpsrclr ie" : "=r"(psr) :: "memory");
	uint32_t before = flash_sum();
	QUAD_ENABLE = QUAD_ON;
	LCSFC_BAUDR = DIV_FAST;
	barrier();
	CACHE_INV = 1;			// (emptied as it is and again once off: RadioFoundry empties it before turning it off)
	CACHE_CR = st.cache0 & ~1u;
	CACHE_INV = 1;
	barrier();
	int ok = flash_sum() == before;
	if (ok) ok = flash_sum() == before;
	if (!ok) {
		QUAD_ENABLE = 0;
		LCSFC_BAUDR = DIV_SLOW;
		barrier();
	}
	cache_as_found();
	__asm__ volatile ("mtcr %0, psr" :: "r"(psr) : "memory");
	return ok;
}

static RAMFUNC void go_slow(void)
{
	uint32_t psr;
	__asm__ volatile ("mfcr %0, psr\n\tpsrclr ie" : "=r"(psr) :: "memory");
	QUAD_ENABLE = 0;
	LCSFC_BAUDR = DIV_SLOW;
	barrier();
	__asm__ volatile ("mtcr %0, psr" :: "r"(psr) : "memory");
}

static RAMFUNC void go_safe(void)
{
	__asm__ volatile ("psrclr ie" ::: "memory");
	QUAD_ENABLE = 0;
	LCSFC_BAUDR = DIV_SLOW;
	barrier();
}

const xip_t *xip_state(void) { return &st; }

int xip_set(int fast)
{
	if (fast && !st.fast) {
		if (st.tried < 255) st.tried++;
		if (go_fast()) { st.fast = 1; st.why = XIP_FAST; }
		else st.why = XIP_FAILED;
	} else if (!fast && st.fast) {
		go_slow();
		st.fast = 0; st.why = XIP_ASKED;
	}
	return st.fast == (fast != 0);
}

void xip_boot(int held)
{
	st.quad0 = QUAD_ENABLE; st.div0 = LCSFC_BAUDR; st.cache0 = CACHE_CR; st.region0 = CACHE_REGION0;
	st.cache_was_on = (uint8_t)(st.cache0 & 1u);
	st.fast = 0;
	// A start that follows a crash, or one that did not last 10 s (the watchdog, or a crash loop): the slow mode this
	// time, so that a fast mode that goes wrong cannot keep the radio from starting
	int log = crash_log.magic == CRASH_MAGIC;
	if (held) st.why = XIP_HELD;
	else if (log && crash_log.fresh) st.why = XIP_CRASH;
	else if (log && (crash_log.quick || crash_log.wd_quick)) st.why = XIP_QUICK;
	else xip_set(1);
}

void xip_safe(void) { go_safe(); st.fast = 0; }
