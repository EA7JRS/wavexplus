// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WAVE-X+: air band channel names and roles (src/air_names.h)
#include <stdio.h>
#include <string.h>
#include "air_names.h"

static int n_chk, bad;
static void chk(int ok, const char *what) { n_chk++; if (!ok) { bad++; printf("FAIL %s\n", what); } }
static int typed(uint32_t name, uint32_t want, int kind) { int k; uint32_t h = air_name_to_hz(name, &k); return h == want && k == kind; }
int main(void)
{
	// names of the 8.33 grid, as the radio steps it (radio.c step_apply: .000, .008333, .016667)
	chk(air_chan_name(132000000u, 0) == 132000000u, "132.000 on 25 kHz: 132.000");
	chk(air_chan_name(132000000u, 1) == 132005000u, "132.000 on 8.33: 132.005");
	chk(air_chan_name(132008333u, 1) == 132010000u && air_chan_name(132008333u, 0) == 132010000u, "132.00833: 132.010");
	chk(air_chan_name(132016667u, 1) == 132015000u, "132.01667: 132.015");
	chk(air_chan_name(132025000u, 0) == 132025000u && air_chan_name(132025000u, 1) == 132030000u, "132.025: 132.025 / 132.030");
	chk(air_chan_name(118033333u, 1) == 118035000u && air_chan_name(118041667u, 1) == 118040000u, "118.035 and 118.040");
	chk(air_chan_name(136991667u, 1) == 136990000u, "the top of the band");
	chk(air_chan_name(132012000u, 1) == 132012000u, "off the grid: itself");
	chk(air_chan_name(145500000u, 1) == 145500000u && air_chan_name(113200000u, 1) == 113200000u, "outside the voice band: itself");
	// typed names
	chk(typed(132005000u, 132000000u, 2) && typed(132010000u, 132008333u, 2) && typed(132015000u, 132016667u, 2), "132.005 / .010 / .015");
	chk(typed(132000000u, 132000000u, 1) && typed(132025000u, 132025000u, 1), "25 kHz names");
	chk(typed(118930000u, 118925000u, 2) && typed(118940000u, 118941667u, 2) && typed(118985000u, 118983333u, 2), "more 8.33 names");
	chk(typed(132020000u, 132020000u, 0) && typed(132012500u, 132012500u, 0), "not a channel name: as typed");
	chk(typed(145010000u, 145010000u, 0) && typed(113150000u, 113150000u, 0), "outside the voice band: as typed");
	{ int all = 1; for (uint32_t b = 117975000u; b < 137000000u; b += 25000u) for (int s = 0; s < 3; s++) {
		uint32_t f = b + (s == 0 ? 0u : s == 1 ? 8333u : 16667u); int k; all &= air_name_to_hz(air_chan_name(f, 1), &k) == f && k == 2; all &= air_name_to_hz(air_chan_name(b, 0), &k) == b && k == 1; }
	  chk(all, "every channel: name and back"); }
	// roles
	chk(!strcmp(air_role(121500000u), "Emergency") && !strcmp(air_role(121450000u), "Emergency guard band"), "121.5 and its guard band");
	chk(!strcmp(air_role(121750000u), "Aerodrome surface") && !strcmp(air_role(121991667u), "Aerodrome surface"), "aerodrome surface");
	chk(!strcmp(air_role(123100000u), "SAR auxiliary") && !strcmp(air_role(123450000u), "Air to air"), "SAR and air to air");
	chk(!strcmp(air_role(131725000u), "ACARS data") && !strcmp(air_role(136975000u), "Data link (VDL)"), "data");
	chk(!strcmp(air_role(122500000u), "National voice") && !strcmp(air_role(130000000u), "National voice"), "national");
	chk(!strcmp(air_role(118100000u), "ATC voice") && !strcmp(air_role(132008333u), "ATC voice"), "ATC voice");
	chk(!strcmp(air_role(108100000u), "ILS localizer") && !strcmp(air_role(109350000u), "ILS localizer"), "ILS on odd tenths");
	chk(!strcmp(air_role(108200000u), "VOR") && !strcmp(air_role(108250000u), "VOR") && !strcmp(air_role(113200000u), "VOR"), "VOR");
	chk(!strcmp(air_role(243000000u), "Military emergency") && !strcmp(air_role(282800000u), "Military UHF"), "UHF military");
	chk(!strcmp(air_role(145500000u), ""), "not air: nothing");
	printf("air_names: %d checks, %d failed\n", n_chk, bad);
	return bad != 0;
}
