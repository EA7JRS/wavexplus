// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/lang.h"

static int count_utf8_glyphs(const char *s)
{
	int n = 0;
	const uint8_t *p = (const uint8_t *)s;
	while (*p) {
		if (*p < 0x80u) { p += 1; n++; }
		else if ((*p == 0xC2u || *p == 0xC3u) && p[1] >= 0x80u && p[1] <= 0xBFu) { p += 2; n++; }
		else { p += 1; n++; }
	}
	return n;
}

int main(void)
{
	// 1. English
	lang_set(LANG_EN);
	assert(lang_get() == LANG_EN);
	assert(strcmp(tr("Settings"), "Settings") == 0);

	// 2. Spanish
	lang_set(LANG_ES);
	assert(strcmp(tr("Settings"), "Ajustes") == 0);
	assert(strcmp(tr("Signal graph"), "Gráfico señal") == 0);
	assert(count_utf8_glyphs(tr("Signal graph")) == 13);

	// 3. Catalan
	lang_set(LANG_CA);
	assert(strcmp(tr("Settings"), "Ajustos") == 0);
	assert(strcmp(tr("Backlight"), "Retroil·luminació") == 0);
	assert(count_utf8_glyphs(tr("Backlight")) == 17);

	// 4. Portuguese
	lang_set(LANG_PT);
	assert(strcmp(tr("Settings"), "Definições") == 0);
	assert(strcmp(tr("Display & sound"), "Ecrã e som") == 0);
	assert(count_utf8_glyphs(tr("Settings")) == 10);

	// 5. French
	lang_set(LANG_FR);
	assert(strcmp(tr("Settings"), "Paramètres") == 0);
	assert(strcmp(tr("Display & sound"), "Écran et son") == 0);
	assert(strcmp(tr("Backlight"), "Rétroéclairage") == 0);
	assert(strcmp(tr("APRS heard"), "APRS reçus") == 0);
	assert(count_utf8_glyphs(tr("Paramètres")) == 10);

	// 6. Italian
	lang_set(LANG_IT);
	assert(strcmp(tr("Settings"), "Impostazioni") == 0);
	assert(strcmp(tr("Brightness"), "Luminosità") == 0);
	assert(strcmp(tr("On"), "Sì") == 0);
	assert(strcmp(tr("ICE EMERGENCY CARD"), "SCHEDA EMERGENZA") == 0);
	assert(count_utf8_glyphs(tr("Brightness")) == 10);

	// 7. German
	lang_set(LANG_DE);
	assert(strcmp(tr("Settings"), "Einstellungen") == 0);
	assert(strcmp(tr("About"), "Über") == 0);
	assert(strcmp(tr("Freq counter"), "Frequenzzähler") == 0);
	assert(strcmp(tr("Next zone"), "Nächste Zone") == 0);
	assert(strcmp(tr("Marine channels"), "Seefunkkanäle") == 0);
	assert(count_utf8_glyphs(tr("Freq counter")) == 14);

	// 8. Dynamic strings pass through & out-of-range falls back to EN
	assert(strcmp(tr("EA7JRS"), "EA7JRS") == 0);
	lang_set(99);
	assert(lang_get() == LANG_EN);

	printf("lang_test: PASS (all 7 languages EN/ES/CA/PT/FR/IT/DE + UTF-8 Latin-1 ok)\n");
	return 0;
}
