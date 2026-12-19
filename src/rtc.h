// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#pragma once
#include <stdint.h>

// The HR_C7000's built-in RTC, read for a diagnostic probe (Radio check, key 0). Read-only for now: nothing here
// resets, initialises or writes the RTC, so it cannot lose the time the backup cell keeps.
typedef struct {
	uint8_t  ok;		// 1 = the seconds register came back (the RTC answered on I2C2)
	uint8_t  s, m, h;	// raw VAL_S / VAL_M / VAL_H (0-59, 0-59, 0-23); 0xFF = no answer
	uint16_t days;		// VAL_D_H : VAL_D_L (days since the RTC was last loaded)
	uint32_t status;	// I2C2 IC_STATUS after the seconds read
	uint32_t abort;		// I2C2 IC_TX_ABRT_SOURCE (non-zero = the RTC did not ACK on the bus)
} rtc_probe_t;

void rtc_probe(rtc_probe_t *p);
