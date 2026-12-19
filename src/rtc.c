// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the HR_C7000's built-in RTC. The SoC user manual (section 1.2.3 address map, section 4.12) puts it on
// an internal I2C2 master (base 0x14080000, rotulado "internal RTC only"), device address 0x70, clocked by a
// 32.768 kHz crystal and kept alive by the external FDK button cell when the radio is off. The RTC's own registers
// (offsets on the 0x70 device): 0x00-0x04 VAL_S/M/H/D_L/D_H (the running time: seconds 0-59, minutes 0-59, hours
// 0-23, a 16-bit day counter), 0x0c-0x10 LOAD_* (set the time), 0x11 CCR, 0x13 RSTAT, 0x17 SOFT_RST_N.
//
// This file is READ-ONLY for now: a probe for Radio check so we can see on the real radio whether the I2C2 -> RTC
// path works before anything is wired into timekeeping. It never writes a register, never resets, so it cannot lose
// the time the backup cell holds. Every bus poll is bounded: a wrong guess fails and is reported, it never hangs.
//
// The I2C2 controller is a DesignWare APB I2C (IC_CON/IC_TAR/IC_DATA_CMD/IC_ENABLE/IC_STATUS...), with the SoC's own
// IC_START register at 0xa0 to kick a transfer off.
#include "rtc.h"
#include "hw.h"
#include "board.h"

#define RTC_ADDR 0x70u

// Read one RTC register (its offset on the 0x70 device). 1 = a byte came back. Re-enables the controller each call,
// so a failed read never leaves it stuck. Never spins forever.
static int rtc_rd(uint8_t reg, uint8_t *out)
{
	I2C_ENABLE(I2C2) = 0;
	for (int i = 0; i < 1000 && (I2C_ENABLE_ST(I2C2) & 1); i++) delay_us(1);
	I2C_CON(I2C2) = 0x63u;		// master mode, standard speed, 7-bit, slave disabled, restart enabled
	I2C_TAR(I2C2) = RTC_ADDR;
	(void)I2C_CLR_TX_ABRT(I2C2);	// clear any stale abort (the read clears it)
	I2C_ENABLE(I2C2) = 1;
	while (I2C_RXFLR(I2C2)) (void)I2C_DATA_CMD(I2C2);	// drain stale rx bytes

	I2C_DATA_CMD(I2C2) = reg;	// the register pointer, a write (CMD bit 8 = 0)
	I2C_DATA_CMD(I2C2) = 0x100u;	// a read (CMD bit 8 = 1)
	I2C_START(I2C2) = 1;		// the SoC's own "start the transfer" register (offset 0xa0)

	int ok = 0;
	for (int i = 0; i < 5000; i++) {
		if (I2C_TX_ABRT_SRC(I2C2)) break;	// the RTC did not ACK, or a bus error
		if (I2C_RXFLR(I2C2)) { *out = (uint8_t)(I2C_DATA_CMD(I2C2) & 0xFFu); ok = 1; break; }
		delay_us(1);
	}
	return ok;
}

void rtc_probe(rtc_probe_t *p)
{
	uint8_t v = 0;
	p->ok = (uint8_t)rtc_rd(0x00, &v); p->s = p->ok ? v : 0xFFu;
	p->status = I2C_STATUS(I2C2);		// the controller's state, for a failed read
	p->abort  = I2C_TX_ABRT_SRC(I2C2);
	p->m = rtc_rd(0x01, &v) ? v : 0xFFu;
	p->h = rtc_rd(0x02, &v) ? v : 0xFFu;
	uint8_t dl = 0, dh = 0;
	rtc_rd(0x03, &dl);
	rtc_rd(0x04, &dh);
	p->days = (uint16_t)((uint16_t)dh << 8 | dl);
	I2C_ENABLE(I2C2) = 0;			// leave the controller off again; the RTC keeps counting on its own
}
