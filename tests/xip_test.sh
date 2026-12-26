#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The program flash's fast read mode (src/xip.c): the rules that keep the radio from staying dark.
#  - Only xip.c writes the flash controller's and the cache's registers, and only from functions that run from RAM.
#  - Every restart goes back to the slow mode first: the PC link's restart, a crash, and the power-off.
# With the C-SKY tools on the PATH and a built firmware, the functions' addresses are checked as well.
fails=0; n=0
ok() { n=$((n+1)); if [ "$1" = 1 ]; then echo "ok   $2"; else echo "FAIL $2"; fails=$((fails+1)); fi; }
REGS='QUAD_ENABLE|LCSFC_BAUDR|CACHE_CR|CACHE_INV|CACHE_REGION0'

# 1. Nobody else writes those registers
others=$(grep -nE "($REGS) *(\|=|&=|=)[^=]" src/*.c src/*.inc src/*.S 2>/dev/null | grep -v '^src/xip.c:' | wc -l)
ok $([ "$others" = 0 ] && echo 1 || echo 0) "only xip.c writes the flash mode and the cache ($others elsewhere)"

# 2. In xip.c, every write is inside a RAMFUNC function
bad=$(awk -v regs="$REGS" '
	/^static RAMFUNC|^RAMFUNC/ { ram = 1 }
	/^[a-z].*\)$/ && !/RAMFUNC/ { ram = 0 }
	/^(const|int|void|uint32_t) [a-z_*]+\(.*\)/ && !/RAMFUNC/ { ram = 0 }
	$0 ~ "(" regs ") *(\\|=|&=|=)[^=]" { if (!ram) bad++ }
	END { print bad + 0 }' src/xip.c)
ok $([ "$bad" = 0 ] && echo 1 || echo 0) "every write is in a function that runs from RAM ($bad outside)"

# 3. A RAM function calls nothing but RAM functions
calls=$(awk '
	/^static RAMFUNC/ { ram = 1; next }
	ram && /^}/ { ram = 0 }
	ram { while (match($0, /[a-z_][a-z_0-9]*\(/)) { f = substr($0, RSTART, RLENGTH - 1); $0 = substr($0, RSTART + RLENGTH);
		if (f != "flash_sum" && f != "cache_as_found" && f != "barrier" && f != "__asm__" && f != "volatile" && f != "if" && f != "for" && f != "r") print f } }' src/xip.c | sort -u | tr '\n' ' ')
ok $([ -z "$calls" ] && echo 1 || echo 0) "the RAM functions call only each other ($calls)"

# 4. xip_safe() before each restart
before() {	# file, function's first line, the line that restarts
	awk -v f="$2" -v r="$3" 'index($0, f) == 1 { in_f = 1; safe = 0 } in_f && /xip_safe\(\)/ { safe = 1 }
		in_f && index($0, r) { print safe; done = 1; exit } in_f && /^}/ { in_f = 0 } END { if (!done) print 0 }' "$1"
}
ok "$(before src/port.c 'static void reboot(void)' 'REG(WDT + 0x10) = 1')" "the PC link's restart goes slow first"
ok "$(before src/board.c 'void trap_c(void)' 'wd_go(24000u)')" "a crash goes slow first"
ok "$(before src/board.c 'void power_off(void)' 'pin_set(PIN_PWR_LATCH, 0)')" "the power-off goes slow first"
ok $([ "$(grep -cE 'wd_go\(' src/board.c)" = 3 ] && echo 1 || echo 0) "the watchdog is armed from the three known places"

# 5. The built firmware, if there is one and the tools to read it
if command -v csky-elf-nm >/dev/null 2>&1 && [ -f build/wavex-dm32.elf ]; then
	out=$(csky-elf-nm build/wavex-dm32.elf | awk '$3 ~ /^(flash_sum|cache_as_found|go_fast|go_slow|go_safe)(\.|$)/ { c++; if (substr($1, 1, 4) != "0001" && substr($1, 1, 4) != "0002" && substr($1, 1, 4) != "0003" && substr($1, 1, 4) != "0004") bad++ } END { print c + 0, bad + 0 }')
	ok $([ "$out" = "5 0" ] && echo 1 || echo 0) "built: the five functions are in RAM (found and outside: $out)"
fi
echo "xip: $n checks, $fails failed"; [ $fails = 0 ]
