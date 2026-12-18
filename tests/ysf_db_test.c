// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../src/ysf_wiresx_db.inc"

int main(void)
{
	assert(NYSF_DB >= 10);
	for (int i = 1; i < NYSF_DB; i++) {
		assert(ysf_db[i].id > ysf_db[i - 1].id);
		assert(ysf_db_pool[ysf_db[i].off] != '\0');
	}
	// Verify binary search hits & misses
	assert(ysf_wiresx_name(ysf_db[0].id) != NULL);
	assert(ysf_wiresx_name(ysf_db[NYSF_DB - 1].id) != NULL);
	assert(ysf_wiresx_name(0) == NULL);
	assert(ysf_wiresx_name(999999u) == NULL);

	printf("ysf_db_test: PASS (%d sorted YSF/WIRES-X IDs, binary search ok)\n", NYSF_DB);
	return 0;
}
