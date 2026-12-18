// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/card.h"
#include "../src/qr.h"

static uint8_t sim_flash[4096];

void flash_read(uint32_t addr, void *buf, uint32_t len)
{
	assert(addr == FLASH_CARD && len <= sizeof sim_flash);
	memcpy(buf, sim_flash, len);
}
void flash_erase_4k(uint32_t addr)
{
	assert(addr == FLASH_CARD);
	memset(sim_flash, 0xFF, sizeof sim_flash);
}
void flash_write(uint32_t addr, const void *buf, uint32_t len)
{
	assert(addr == FLASH_CARD && len <= sizeof sim_flash);
	memcpy(sim_flash, buf, len);
}

int main(void)
{
	// 1. Blank flash (0xFF) -> loads clean defaults
	memset(sim_flash, 0xFF, sizeof sim_flash);
	card_t c;
	assert(card_load(&c) == 0);
	assert(c.magic == CARD_MAGIC && c.ice_on_lock == 1);

	// 2. Save & reload with CRC-32 verification
	strcpy(c.name, "Manuel;EA7:Test");
	strcpy(c.phone, "+34600112233");
	strcpy(c.email, "ea7jrs@ham.org");
	strcpy(c.qth, "Cartagena, IM97");
	strcpy(c.ice_name, "Ana");
	strcpy(c.ice_phone, "+34600998877");
	strcpy(c.blood, "O+");
	strcpy(c.med_note, "No allergies");
	assert(card_save(&c) == 1);

	card_t c2;
	assert(card_load(&c2) == 1);
	assert(strcmp(c2.phone, "+34600112233") == 0);
	assert(strcmp(c2.blood, "O+") == 0);

	// 3. Corrupt 1 bit in flash -> card_load falls back to defaults
	sim_flash[20] ^= 0x01;
	assert(card_load(&c2) == 0);
	assert(c2.phone[0] == 0);

	// 4. MECARD formatting with escaping & QR encoding
	char out[140];
	int trunc = 0;
	int n = card_fmt_mecard(&c, "EA7JRS", out, sizeof out, &trunc);
	assert(n > 0 && n <= QR_MAX_BYTES && trunc == 0);
	assert(strstr(out, "MECARD:N:Manuel\\;EA7\\:Test (EA7JRS);") != NULL);
	assert(strstr(out, "ADR:Cartagena\\, IM97;") != NULL);
	qr_t q;
	assert(qr_encode_str(&q, out) >= 4);

	// 5. ICE formatting & QR encoding
	n = card_fmt_ice(&c, "EA7JRS", out, sizeof out, &trunc);
	assert(n > 0 && n <= QR_MAX_BYTES && trunc == 0);
	assert(strstr(out, "ICE:Ana\nTEL:+34600998877\nBLOOD:O+\nMED:No allergies\nOWNER:") != NULL);
	assert(qr_encode_str(&q, out) >= 3);

	printf("card_test: PASS (FLASH_CARD CRC32, MECARD escaping, ICE & QR ok)\n");
	return 0;
}
