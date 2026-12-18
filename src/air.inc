// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: the VHF air band (108-137 MHz, AM), to listen: its parts and the frequencies that are the same everywhere,
// on the VFO in AM with the step (25 or 8.33 kHz) and the width chosen here. Never transmitted on (rf.c). The
// frequencies of each airport and control centre differ: tune them from here with the step. Included by ui.c.

static const struct { const char *name; uint32_t hz; } air_ch[] = {
	{ "Emergency",   121500000u },		// the guard frequency
	{ "SAR",         123100000u },		// search and rescue, auxiliary
	{ "Air to air",  123450000u },
	{ "NAV VOR/ILS", 108000000u },		// 108-117.975: beacons and landing aids
	{ "COM tower",   118000000u },		// 118-137: voice
	{ "COM ground",  121700000u },
	{ "COM area",    127000000u },
	{ "ACARS",       131725000u },		// data
	{ "ACARS 2",     131525000u },
	{ "ACARS 3",     131825000u },
	{ "VDL 2",       136975000u },		// data
};
#define NAIR ((int)(sizeof air_ch / sizeof air_ch[0]))
static int air_sel;
static uint8_t air_833, air_narrow;	// the step (0 25 kHz, 1 8.33 kHz) and the width (0 wide, 1 narrow) OK tunes with
static void air_row(int i, char *a, char *b) { put_s(a, air_ch[i].name); put_freq(b, air_ch[i].hz, 3); }
static void air_draw(void)
{
	char hint[48], *p = put_s(hint, "#:");
	p = put_s(p, air_833 ? "8.33k" : "25k"); p = put_s(p, "  *:"); p = put_s(p, air_narrow ? "Narrow" : "Wide"); put_s(p, "  OK:tune  RX");
	list_draw("Air band", hint);
}
static void air_open(void) { list_set(NAIR, air_sel, air_row); lst_small = 1; air_draw(); }
static void air_key(int k)
{
	if (list_key(k)) { air_sel = lst_i; air_draw(); return; }
	air_sel = lst_i;
	if (k == K_HASH) { air_833 ^= 1; air_draw(); return; }
	if (k == K_STAR || k == K_P1 || k == K_P2) { air_narrow ^= 1; air_draw(); return; }
	if (k != K_OK) return;
	vfo_clean();
	settings[SET_MODE].v = 10; *slot(SET_MODE) = 10;		// AM
	radio_set_dmr(10, settings[SET_CC].v, settings[SET_TS].v + 1, TG_OF(settings[SET_TG].v));
	settings[SET_BW].v = (uint8_t)!air_narrow; *slot(SET_BW) = settings[SET_BW].v; settings_apply(SET_BW);
	settings[SET_STEP].v = air_833 ? 5 : 4; *slot(SET_STEP) = settings[SET_STEP].v; settings_apply(SET_STEP);
	settings_dirty();
	radio_vfo(air_ch[air_sel].hz);
	screen = S_HOME; home_draw();
	toast(air_ch[air_sel].name);
}
