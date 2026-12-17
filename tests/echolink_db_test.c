// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../src/echolink_db.inc"

int main(void)
{
	assert(NECHOLINK_CMD == 5);
	assert(strcmp(echolink_cmd[0].dtmf, "#") == 0);
	assert(strcmp(echolink_cmd[4].dtmf, "9999") == 0);

	assert(NECHOLINK_DB >= 10);
	for (int i = 1; i < NECHOLINK_DB; i++) {
		assert(echolink_db[i].id > echolink_db[i - 1].id);
		assert(echolink_db_pool[echolink_db[i].off] != '\0');
	}
	assert(echolink_name(9999) != NULL && strcmp(echolink_name(9999), "*ECHOTEST*") == 0);
	assert(echolink_name(214000) != NULL && strstr(echolink_name(214000), "SPAIN") != NULL);
	assert(echolink_name(0) == NULL);
	assert(echolink_name(99999999u) == NULL);

	printf("echolink_db_test: PASS (%d sorted conferences + %d DTMF cmds ok)\n", NECHOLINK_DB, NECHOLINK_CMD);
	return 0;
}
