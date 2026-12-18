// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../src/tgs_db.inc"

int main(void)
{
	assert(NTGS_DB >= 2000);
	// Verify strictly sorted ascending order & valid NUL-terminated entries
	for (int i = 1; i < NTGS_DB; i++) {
		assert(tgs_db[i].id > tgs_db[i - 1].id);
		assert(tgs_db_pool[tgs_db[i].off] != '\0');
	}

	// Verify well-known international & Spain (EA) talkgroups
	assert(tgs_db_find(1) != NULL && strcmp(tgs_db_find(1), "Local") == 0);
	assert(tgs_db_find(91) != NULL && strstr(tgs_db_find(91), "World") != NULL);
	assert(tgs_db_find(214) != NULL && strcmp(tgs_db_find(214), "Spain") == 0);
	assert(tgs_db_find(2147) != NULL && strstr(tgs_db_find(2147), "EA7") != NULL);

	// Verify non-existent IDs return NULL cleanly
	assert(tgs_db_find(0) == NULL);
	assert(tgs_db_find(99999999u) == NULL);

	printf("tgs_test: PASS (%d sorted TGs, binary search & EA/Intl hits ok)\n", NTGS_DB);
	return 0;
}
