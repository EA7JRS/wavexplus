// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#pragma once
#include <stdint.h>
const char *tgs_db_find(uint32_t id);	// a DMR talkgroup's name from the data flash (FLASH_TGDB), or 0
void tgdb_reset(void);			// forget the cached header/name (after the installer rewrites the database)
uint32_t tgdb_count(void);		// EA7JRS: talkgroups in the database (0 if none loaded), for browsing them
int tgdb_get(uint32_t i, uint32_t *id, char *name, int max);	// EA7JRS: entry i (sorted by id): *id and its name; 1 if read
