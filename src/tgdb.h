// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#pragma once
#include <stdint.h>
const char *tgs_db_find(uint32_t id);	// a DMR talkgroup's name from the data flash (FLASH_TGDB), or 0
void tgdb_reset(void);			// forget the cached header/name (after the installer rewrites the database)
