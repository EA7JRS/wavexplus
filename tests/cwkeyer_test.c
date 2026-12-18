// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#include <assert.h>
#include <stdio.h>
#include "../src/cwkeyer.h"

int main(void)
{
	// 1. Straight mode mirrors paddle directly
	cwkeyer_config(CWK_STRAIGHT, 15);
	assert(cwkeyer_tick(10, 0, 0) == 0);
	assert(cwkeyer_tick(10, 1, 0) == 1);
	assert(cwkeyer_tick(10, 0, 0) == 0);

	// 2. Iambic A at 15 WPM (dit = 80 ms, dah = 240 ms, space = 80 ms)
	cwkeyer_config(CWK_IAMBIC_A, 15);
	cwkeyer_reset();
	assert(cwkeyer_tick(10, 1, 0) == 1); // start dit (80 ms)
	assert(cwkeyer_tick(70, 0, 0) == 1); // 10 ms left
	assert(cwkeyer_tick(10, 0, 0) == 0); // enters 80 ms space
	assert(cwkeyer_tick(80, 0, 0) == 0); // back to idle

	// 3. Iambic A squeeze alternates dit -> dah
	cwkeyer_reset();
	assert(cwkeyer_tick(10, 1, 1) == 1); // starts dit (80 ms), latches dah
	assert(cwkeyer_tick(80, 1, 1) == 0); // enters space (80 ms)
	assert(cwkeyer_tick(80, 1, 1) == 1); // starts dah (240 ms)
	assert(cwkeyer_tick(200, 0, 0) == 1); // still in dah (40 ms left)
	assert(cwkeyer_tick(40, 0, 0) == 0);  // enters space

	// 4. Iambic B completes squeeze with extra opposite element after release
	cwkeyer_config(CWK_IAMBIC_B, 20); // dit = 60 ms, dah = 180 ms
	cwkeyer_reset();
	assert(cwkeyer_tick(10, 1, 1) == 1); // starts dit (60 ms), latches dah
	assert(cwkeyer_tick(60, 0, 0) == 0); // released during dit -> space (60 ms)
	assert(cwkeyer_tick(60, 0, 0) == 1); // Iambic B sends latched dah!

	printf("cwkeyer_test: PASS (Straight, Iambic A/B, PARIS timing ok)\n");
	return 0;
}
