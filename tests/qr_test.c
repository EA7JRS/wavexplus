// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/qr.h"

int main(void)
{
	qr_t q;

	// 1. Reject invalid lengths
	assert(qr_encode(&q, (const uint8_t *)"", 0) == 0);
	assert(qr_encode(&q, (const uint8_t *)"x", QR_MAX_BYTES + 1) == 0);

	// 2. Verify version boundaries (V1=17, V2=32, V3=53, V4=78, V5=106, V6=134)
	const int caps[6] = { 17, 32, 53, 78, 106, 134 };
	uint8_t buf[134];
	memset(buf, 'A', sizeof buf);
	for (int v = 0; v < 6; v++) {
		int rv = qr_encode(&q, buf, caps[v]);
		assert(rv == v + 1);
		assert(q.ver == v + 1);
		assert(q.size == 17 + 4 * (v + 1));
		// Finder patterns: top-left (0..6,0..6) outer ring dark, inner 3x3 dark
		assert(qr_get(&q, 0, 0) == 1 && qr_get(&q, 6, 0) == 1 && qr_get(&q, 3, 3) == 1);
		assert(qr_get(&q, 1, 1) == 0 && qr_get(&q, 5, 5) == 0);
		// Dark module at (8, size - 8)
		assert(qr_get(&q, 8, q.size - 8) == 1);
		// Timing pattern at (8, 6) == 1, (9, 6) == 0
		assert(qr_get(&q, 8, 6) == 1 && qr_get(&q, 9, 6) == 0);
		// Quiet zone out-of-bounds returns 0
		assert(qr_get(&q, -1, 0) == 0 && qr_get(&q, q.size, 0) == 0);
	}

	// 3. MECARD encoding smoke test
	const char *mc = "MECARD:N:Manuel (EA7JRS);TEL:+34600112233;EMAIL:ea7jrs@example.org;ADR:Cartagena, IM97;;";
	int v = qr_encode_str(&q, mc);
	assert(v >= 4 && v <= 6);

	printf("qr_test: PASS (V1..V6, finder/timing/dark/MECARD ok)\n");
	return 0;
}
