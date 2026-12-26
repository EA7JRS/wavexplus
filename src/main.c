// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX for the Baofeng DM-32: the board, the screen, the keys, GPS and battery, and the WaveX screens.
#include <stdint.h>
#include "mini.h"
#include "hw.h"
#include "board.h"
#include "gfx.h"
#include "gps.h"
#include "rf.h"
#include "radio.h"
#include "led.h"
#include "dlog.h"
#include "port.h"
#include "version.h"
#include "cal.h"
#include "c7000.h"
#include "settings.h"
#include "codec.h"
#include "ui.h"
#include "track.h"
#include "boot.h"
#include "coldram.h"
#include "xip.h"

extern uint32_t __data_start, __data_end, __data_load, __bss_start, __bss_end, __noinit_end;
extern uint32_t __modem_bss_start, __modem_bss_end, __modem_top;
// EA7JRS: the LED red while the radio sends a frame by itself (radio.c auto_tx_show): the loop below, which sets the
// LED, is held meanwhile. Not with Settings > LED Off
static int led_g_on, led_r_on;
void led_show_tx(int on)
{
	extern int ui_led_mode(void);
	if (on && ui_led_mode() == LED_OFF) return;
	if (on && led_g_on) { led_g_on = 0; pin_out(PIN_LED_GREEN, 0); }
	if ((on != 0) != led_r_on) { led_r_on = on != 0; pin_out(PIN_LED_RED, led_r_on); }
}

int main(void);

void reset_c(void)
{
	uint32_t *s = &__data_load, *d = &__data_start;
	while (d < &__data_end) *d++ = *s++;
	for (d = &__bss_start; d < &__bss_end; ) *d++ = 0;
	// EA7JRS: the cold RAM (coldram.h, in the SRAM shared with the modem): cleared as .bss is, and what is left of the
	// region painted, so Radio check can say that nothing else writes there
	for (d = &__modem_bss_start; d < &__modem_bss_end; ) *d++ = 0;
	for (d = &__modem_bss_end; d < &__modem_top; ) *d++ = 0xC01DC01Du;
	// 1.3: the spare RAM between the data (and the crash log after it) and the stack is painted, so Radio check can say how much of it the stack
	// has never touched (board_stack_free)
	{ volatile uint32_t here = 0; uint32_t stop = (uint32_t)&here - 128; for (d = &__noinit_end; (uint32_t)d < stop; ) *d++ = 0xA5A5A5A5u; (void)here; }
	main();
	for (;;) {}
}
uint32_t coldram_spare(void) { return (uint32_t)((char *)&__modem_top - (char *)&__modem_bss_end); }
int coldram_whole(void) { for (const uint32_t *q = &__modem_bss_end; q < &__modem_top; q++) if (*q != 0xC01DC01Du) return 0; return 1; }
uint32_t board_stack_free(void)		// bytes of RAM the stack has not reached since power-on
{
	extern uint32_t __stack_top;
	const uint32_t *q = &__noinit_end; uint32_t n = 0;	// (the crash log sits between the data and this)
	while (q < &__stack_top && *q == 0xA5A5A5A5u) { q++; n += 4; }
	return n;
}

// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the stack's high-water mark, every 5 s. The painted RAM it has never
// reached (board_stack_free) is under STACK_WARN: the least ever is kept in the crash log (over a restart, so one that
// overflows into a crash is still told) and said once, for Tools > Radio check. RAM is short: a warning before a fault
static void stack_watch(void)
{
	static uint8_t told;
	if (crash_log.magic != CRASH_MAGIC) { crash_log.magic = CRASH_MAGIC; crash_log.count = 0; crash_log.quick = 0; crash_log.wd_quick = 0; crash_log.stack_low = 0xFFFF; }
	if (crash_log.stack_low > 8192u && crash_log.stack_low != 0xFFFF) crash_log.stack_low = 0xFFFF;	// (a log from before this field)
	uint32_t f = board_stack_free();
	if (f >= STACK_WARN || f >= crash_log.stack_low) return;
	crash_log.stack_low = (uint16_t)f;
	if (!told) { told = 1; ui_toast("Stack nearly full: Tools > Radio check"); }
}
static void read_battery(void)
{
	int mv = battery_mv();
	{ extern int ui_batt_trim_mv(void); if (mv > 1000) mv += ui_batt_trim_mv(); }	// Settings > Lock & power > Battery trim
	rv.battery_raw = (int16_t)battery_raw; rv.battery_ok = (uint8_t)battery_flag;
	if (mv < 4000 || mv > 10000) return;		// not a plausible 2-cell pack: keep the last value
	rv.battery_mv = (uint16_t)mv;
	int pct = (mv - 6600) * 100 / (8300 - 6600);	// 6.6 V empty .. 8.3 V full
	rv.battery = (uint8_t)(pct < 0 ? 0 : pct > 100 ? 100 : pct);
}

int main(void)
{
	board_init();
	dbg_puts("\nWAVE-X+ " WAVEXPLUS_VERSION "\n");
	disp_init();
	// EA7JRS (phase 4a-2): the program flash read four bits at a time (xip.h), unless SK2 is held at power-on, the last
	// start ended in a crash or did not last 10 s, or the fast reads do not give what the slow ones gave
	xip_boot(keys_scan() == K_SK2);
	dbg_puts(xip_state()->fast ? "Flash: fast\n" : "Flash: slow\n");
	int own_pic = boot_screen();	// your own picture, if the PC page put one in
	if (!own_pic) boot_logo();	// else the WaveX one
	settings_load();	// the saved settings (data flash): before ui_init, which applies them
	ui_init();
	// 1.7 (Eric, PR #157), brought into WAVE-X+: the time kept by the battery-backed RTC, so the clock is right before the
	// GPS gives one (or with the GPS off). The GPS takes over when it has the time, and keeps the RTC updated.
	{ uint8_t rtc[7]; if (board_rtc_read(rtc) && ui_seed_rtc(rtc)) dbg_puts("RTC restore: time loaded\n"); else dbg_puts("RTC restore: no valid time\n"); }
	cal_load();		// the factory calibration: TX center, PA drive, deviation
	c7_init(cal_tx_center());
	codec_start();		// the voice codec from the slot to RAM (if the installer put one there)
	rf_init();		// the receiver: which RF section, then idle
	boot_jingle(ui_boot_sound(), 0);	// the WaveX notes (Settings > Start-up sound); EA7JRS: no waves, they would land on the WAVE-X+ logo
	radio_init();		// the codeplug's channels, the receiver on the first channel
	port_init();		// the cable: PC link, hotspot or KISS
	read_battery();
	gps_power(ui_gps_on());
	ui_redraw();
	backlight(1);
	// 1.1: a restart after a crash says so; the watchdog (Settings > Watchdog) unless SK2 is held at power-on
	if (crash_log.magic == CRASH_MAGIC && crash_log.fresh) { crash_log.fresh = 0; ui_toast("Restarted after a crash: Tools > Radio check"); }
	{ const char *n = radio_boot_note(); if (n) ui_toast(n); }
#ifdef WAVEX_NORPT
	{ int n = radio_boot_clean();	// a personal build kept clean: its one-time clean-up ran (radio.c)
	  if (n >= 0) {
		static char t[64] = "Repeaters and offsets removed\n";
		char *q = t + 30, d[6]; int k = 0;
		do { d[k++] = (char)('0' + n % 10); n /= 10; } while (n && k < 5);
		while (k) *q++ = d[--k];
		for (const char *w = " channels taken out"; *w;) *q++ = *w++;
		*q = 0;
		ui_clean_start(); ui_redraw(); ui_toast(t);
	  } }
#endif
	if (ui_watchdog_on() && keys_scan() != K_SK2) wd_start();
	uint32_t up_ms = 0;

	int held = K_NONE, count = 0, lit = 1, off_scans = 0;
	uint32_t last = millis(), held_ms = 0, idle_ms = 0, batt_ms = 0;
	for (;;) {
		gps_poll();
		port_poll();
		// the channel knob, read on every pass (not by interrupt): one step for each change of B, the way by A
		{
			static int enc_b = -1;
			int eb = pin_get(PIN_ENC_B) ? 1 : 0, ea = pin_get(PIN_ENC_A) ? 1 : 0;
			if (enc_b < 0) enc_b = eb;
			else if (eb != enc_b) {
				enc_b = eb;
				if (!lit) { lit = 1; backlight(1); }
				else ui_knob(ea == eb ? -1 : 1);
				idle_ms = 0;
			}
		}
		uint32_t now = millis(), dt = now - last;
		{ static uint32_t pk; if (now - pk >= 3) { pk = now; rf_sub_peek(); } }	// 1.2.1: tone / code flags, every 3 ms
		if (dt < 10) continue;
		last = now;
		wd_feed();
		if (up_ms < 10000 && (up_ms += dt) >= 10000) wd_up_10s();
		gps_tick(dt);
		radio_tick(dt);
		gps_rx_capture();	// EA7JRS: keep the GPS FIFO drained across the heavy per-pass work (ui_tick redraw)
		dlog_tick();			// EA7JRS: the debug log (dlog.h)
		ui_tick(dt);
		batt_ms += dt;
		if (batt_ms >= 5000) { batt_ms = 0; read_battery(); stack_watch(); }
		off_scans = pin_get(PIN_PWR_SENSE) ? off_scans + 1 : 0;
		if (off_scans > 30) { if (rf_transmitting()) radio_ptt(0); track_flush(); settings_flush(); power_off(); }	// knob off 0.3 s
		settings_tick(dt);
		int k = keys_scan();
		ui_key_raw(k);
		// PTT: its own pin, read every scan, two scans to change (it shares the cable's RX line)
		static int ptt_now, ptt_n, ptt_tx;	// EA7JRS: ptt_tx = TX raised by the physical PTT (not VOX / beacon / digital / data)
		int p = !pin_get(PIN_PTT) && !port_ptt_masked();	// the PC talking on the line is not PTT
		if (p != ptt_now) { if (++ptt_n >= 2) { ptt_now = p; ptt_n = 0; if (!lit && p) { lit = 1; backlight(1); } ui_ptt(p); ptt_tx = p ? rf_transmitting() : 0; } }
		else ptt_n = 0;
		// ERROR (EA7JRS): safety net against a stuck carrier / open mic after releasing PTT. A transmission raised by the
		// physical PTT must end when it is released; if it hasn't (a missed release edge, a teardown that didn't finish),
		// force receive within a scan. VOX, beacons, digital and data don't go through this press, so they are untouched.
		if (!ptt_now && ptt_tx && rf_transmitting()) { radio_ptt(0); ptt_tx = 0; }
		if (k == K_PTT) k = K_NONE;
		// backlight: off after the Settings time with no key; the first key only wakes it
		uint32_t limit = ui_backlight_ms();
		static uint32_t apo_ms;			// Auto power off: no key, no PTT, nothing heard for this long
		{ extern int ui_wake_on_signal(void); if (!lit && rv.rx && ui_wake_on_signal()) { lit = 1; backlight(1); idle_ms = 0; } }	// Dim, wake on signal
		{ extern int ui_pc_active(void); if (ui_pc_active()) { idle_ms = 0; if (!lit) { lit = 1; backlight(1); } } }	// 1.3.1: the PC at work: the screen lit
		{ extern int ui_page_wake(void); if (ui_page_wake()) { if (!lit) { lit = 1; backlight(1); } idle_ms = 0; } }	// a new page: screen on
		if (k == K_NONE && !ptt_now) { idle_ms += dt; if (lit && limit && idle_ms > limit) { lit = 0; backlight(0); } }
		else idle_ms = 0;
		{	// 1.2: the top LED as on the stock firmware: green while receiving, red while transmitting; and with "RX/TX + blink"
			// a short green blink every 5 s while the screen is dim, so you can see the radio is on (GitHub #24). With "All"
			// (led.h) also emergencies, a muted signal, something unread, a scan and a low battery
			extern int ui_led_mode(void); extern int ui_led_flags(void);
			int f = ui_led_flags(), g, r;
			led_in_t in = { (uint8_t)ui_led_mode(), rv.tx, rv.rx, rv.blocked, (uint8_t)(f & 1), (uint8_t)((f >> 1) & 1), (uint8_t)radio_scanning(),
				(uint8_t)(rv.battery_mv && rv.battery < 15), (uint8_t)lit };
			led_step(&in, dt, &g, &r);
			if (r != led_r_on) { led_r_on = r; pin_out(PIN_LED_RED, r); }
			if (g != led_g_on) { led_g_on = g; pin_out(PIN_LED_GREEN, g); }
		}
		{ extern int ui_fm_radio_on(void);		// EA7JRS (issue #44): broadcast FM plays through the RDA5807, not the main
			// receiver, so rv.rx stays 0 while you listen; count it as activity so Auto off does not power the radio down mid-song
		if (k != K_NONE || ptt_now || rv.rx || ui_fm_radio_on()) apo_ms = 0;
		else if (ui_apo_ms() && (apo_ms += dt) > ui_apo_ms()) { track_flush(); settings_flush(); power_off(); } }
		if (ui_sleep_due() && !rf_transmitting()) { track_flush(); settings_flush(); power_off(); }	// 1.1: the sleep timer
		track_tick(dt);
		if (k == held) {
			if (k != K_NONE && ++count == 2) {
				if (!lit) { lit = 1; backlight(1); }
				else ui_key(k);
				held_ms = 0;
			} else if (k == K_UP || k == K_DOWN || k == K_P1 || k == K_P2) {
				held_ms += dt;
				if (held_ms > 500 && count % 8 == 0 && lit) ui_key(k);
			}
		} else {
			held = k;
			count = 0;
		}
	}
}
