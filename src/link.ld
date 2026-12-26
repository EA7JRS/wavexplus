/* SPDX-License-Identifier: GPL-3.0-or-later
 * WaveX DM-32: behind the Baofeng loader. Program flash is executed in place at 0x0300C000 (880 KB up to the codec
 * slot at 0x030E8000); main SRAM is 0x00010000-0x00057FFF, of which 0x43A00-0x57FFF is the voice codec's window (it runs
 * there, copied from the codec slot at start-up). WaveX's data, then its stack, end below the window. */
ENTRY(_start)
MEMORY {
	FLASH (rx)  : ORIGIN = 0x0300C000, LENGTH = 0xDC000
	RAM   (rwx) : ORIGIN = 0x00010000, LENGTH = 0x33A00
	/* EA7JRS: the free part of the SRAM shared with the modem (coldram.h): above the codec's tables (they end
	 * below 0x18004000, codec.c) and up to 0x18007EF0 */
	MODEM (rw)  : ORIGIN = 0x18004F90, LENGTH = 0x2F60
}
__stack_top = 0x00043A00;
__codec_window = 0x00043A00;
SECTIONS {
	.text : {
		KEEP(*(.text.start))
		*(.text .text.*)
		*(.rodata .rodata.*)
		. = ALIGN(4);
	} > FLASH
	/* EA7JRS: the vector table (aligned to 1 KB, board.c) first in the RAM, where it needs no padding in front of it
	 * whatever the data's size (it was the first of .bss, after up to 1 KB of nothing). Not cleared at start-up:
	 * board_init writes all of it before it points the CPU there */
	.vectors (NOLOAD) : {
		*(.vectors)
	} > RAM
	.data : {
		__data_start = .;
		*(SORT_BY_ALIGNMENT(.data) SORT_BY_ALIGNMENT(.data.*))
		*(.ramfunc .ramfunc.*)
		. = ALIGN(4);
		__data_end = .;
	} > RAM AT > FLASH
	__data_load = LOADADDR(.data);
	.bss (NOLOAD) : {
		__bss_start = .;
		/* EA7JRS: the most aligned first (the vector table is aligned to 1024): 0.5 KB less padding */
		*(SORT_BY_ALIGNMENT(.bss) SORT_BY_ALIGNMENT(.bss.*) COMMON)
		. = ALIGN(4);
		__bss_end = .;
	} > RAM
	.noinit (NOLOAD) : {		/* kept over a reset: the crash log (not zeroed at start-up) */
		*(.noinit .noinit.*)
		. = ALIGN(4);
		__noinit_end = .;	/* from here to the stack: spare (painted at start-up, main.c) */
	} > RAM
	.modem_bss (NOLOAD) : {		/* cold buffers (coldram.h): cleared at start-up, the rest painted */
		__modem_bss_start = .;
		*(.modem_bss .modem_bss.*)
		. = ALIGN(4);
		__modem_bss_end = .;
	} > MODEM
	__modem_top = ORIGIN(MODEM) + LENGTH(MODEM);
	/DISCARD/ : { *(.comment) *(.note*) }
}
