# WAVE-X+: study to free flash and RAM (state in 2.1.29)

*Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[Español](../es/ESTUDIO_MEMORIA.md) · [Index](../README.md)

The study began on 25 December 2026 on 2.1.17, when the program flash had 13.4 KB free and the stack had 24 bytes to spare. The original study, with the detailed split by blocks, is in the Claude Doc "WAVE-X+: estudio para liberar flash y RAM" (Spanish). This document gathers what was done phase by phase, what was measured on the radio and what is left to finish it.

## 1. Where we are

| Area | 2.1.17 (start) | 2.1.29 (now) |
|---|---|---|
| Program in flash (0x0300C000, 880 KB) | 866.6 KB used, **13.4 KB free** | 750.6 KB used, **129.4 KB free** |
| Main RAM (0x10000 to 0x43A00, 206.5 KB) | stack margin **24 bytes** | stack margin **16,708 bytes** |
| Free modem memory (0x18004F90, 11.8 KB) | unused | 11,272 bytes in use (cold buffers), 856 kept as a watched reserve |
| AMBE codec window in RAM (0x43A00, 81.5 KB) | taken by the codec | still taken (see phase 4) |
| Program flash read | 1 bit, clock ÷4 (as the loader leaves it) | **4 bits, clock ÷2** (2.1.28), checked at power-on |

Measured with the real C-SKY compiler (`csky-elf-size`, `tools/stack_depth.sh`).

## 2. Phases done

| Phase | Version | What | Result | On the radio |
|---|---|---|---|---|
| 0 | 2.1.18 | Third-party IMBE encoder out (nobody called it), duplicate tables, linker order, no jump tables off the signal path; the SCOPE app and 300 bd APRS taken out | free flash 13.4 → 44.1 KB; stack 24 → 7,900 bytes | tried (EA7JRS, 2026-12-25) |
| 1 | 2.1.19 | Main-loop buffers in the modem's free memory (`COLD_RAM`, `src/coldram.h`), with a watched reserve ("Cold ok" in *Radio check*) | stack 7,900 → 19,172 bytes | tried |
| 2 | 2.1.20 | Fonts and icons without empty rows and columns (no decompressor) | program 853.7 → 818.0 KB; free flash 44.5 → 79.3 KB | tried |
| 3 | 2.1.21 | APRS symbols (192) to the data flash, written by the installer; About logo out | program 818.0 → 750.5 KB; free flash 79.3 → 145.3 KB | tried |
| 4a | 2.1.28 | The AMBE codec run where it is in flash, to measure only (*Radio check > OK*, *Codec test*); the installer writes the slot already relocated | see the phase 4 table | measured (2026-12-26) |
| 4a-2 | 2.1.28 | Program flash read 4 bits at a time (`src/xip.c`), checked at power-on, slow before every restart, SK2 at power-on keeps it slow | code out of the cache 3-9 times faster; costs 148 bytes of RAM and 1.2 KB of flash | measured and in use (2026-12-26) |

Since phase 3 the free flash went from 145.3 down to 129.4 KB with the new functions of 2.1.22 to 2.1.29.

## 3. Phase 4: the AMBE codec from flash

Baofeng's AMBE codec (83 KB) is copied at start into an 81.5 KB RAM window and runs there. If it could run from flash, those 81.5 KB would be free (phase 4b).

Measured by EA7JRS with *Codec test*, milliseconds per 20 ms frame (mean / worst):

| Where | Decode | Encode |
|---|---|---|
| RAM (as now) | 3.8 / 4.2 | 13.2 / 13.7 |
| Slow flash | 12.9 / 14.0 | 74.3 / 75.3 |
| Fast flash (2.1.28) | 4.3 / 4.6 | 20.0 / 20.4 |

Same sound and same bits in all three. **Decoding from the fast flash works; encoding does not** (20 ms out of every 20: no time for anything else). Phase 4b as a whole, as planned, cannot be done.

## 3b. Measured on 1 January 2027 (2.1.42)

Built with the C-SKY compiler (`csky-elf-size`, `csky-elf-nm -S -l`, `tools/stack_depth.sh`), and Baofeng's 01.048 codec disassembled (`csky-elf-objdump`, CPU ck803sef).

| Area | 2.1.29 | 2.1.42 |
|---|---|---|
| Program in flash (880 KB) | 750.6 KB used, 129.4 KB free | 827.1 KB used, **52.9 KB free** |
| Stack margin | 16 708 bytes | **8 876 bytes** |

**TETRA, measured:** 54 078 bytes of flash (52.8 KB: the `src/tetra` core, its tables, ACELP, TEA and the `tetra_ui.inc` screen) and 59 bytes of RAM of its own (it works in borrowed memory, `fsk4_borrow`). Taking it out would leave about 106 KB of flash free and does not change the stack.

**Inside the AMBE codec** (83 456 bytes, 191 functions; call graph from the seven entries `codec.c` calls):

| Part | Bytes | Functions |
|---|---|---|
| Encoder only | 46 160 (45.1 KB) | 71 |
| Decoder only | 16 076 (15.7 KB) | 35 |
| Shared by both | 9 788 (9.6 KB) | 49 |
| `fec_init` (nothing else calls it) | 564 | 1 |
| Never called by WAVE-X+ | 10 868 (10.6 KB) | 30 |

All the code is relative to itself, so what is called from the copy in the flash stays in the flash, and what is called from the copy in RAM stays in RAM. Decoding from the flash (4.3 ms a frame, measured) and encoding from RAM, the RAM window only needs what the encoder reaches: 56 512 bytes. **26 944 bytes (26.3 KB) are left over, but in 23 gaps**: the two largest are 6 564 and 5 544 bytes (12.1 KB), then four of 1.9 to 2.0 KB and the rest under 1.5 KB. They serve for named buffers placed by hand in each gap (as `COLD_RAM`), not as one stretch of RAM. The only address of its own that the encoder side uses (0x2E8C) is already relocated today.

**RAM: the largest**, bytes: `up` 16 384 (the 4FSK modems' ring, `fsk4.c`), `dvmem` 11 648, `q` 8 192 (the transmit queue of the text with the UV-32s, `wxtext.c`), `state` 7 168 (codec), `cp_ch` 4 368, `tap_ring` 4 096, voice `q` 4 096, `txq` 4 096 (P25), `mem_ch` 3 328, `tc` 3 240 (PPP), `zl` 3 072, `pages` 3 024.
**2.1.43: the transmit queue of the text with the UV-32s** (`wxtext.c`) holds the bits (128 bytes), not the symbols (8 192): 8 052 bytes of RAM less, the stack margin from 8 876 to 16 928 bytes, 176 bytes of flash. It also fixes the texts of more than 25 characters, which went over themselves in the queue.

## 4. What is left to finish the study

In the proposed order; each item with its description first and a test firmware before merging.

1. **Close 4a-2 in the test checklist**: reinstall from the installer with the fast flash on and check the radio starts without taking the battery out; FM with the microphone as before. Not covered yet: a hang that ends in the watchdog reset (it is not known whether that keeps the divider; power off and on gets out of it): measure it by causing one in a test build.
2. **Partial phase 4b, the decoder alone from flash**: split from the codec what only the decoder uses, leave it in flash and keep the encoder in RAM. First, a static analysis (which functions each side uses, how many KB it frees; 4a already has the call tree of the seven entries). Only worth it if it frees more than ~20 KB of RAM. It needs a reinstall with the installer (new slot).
3. **The codec's tables in flash** (about 12 KB of modem memory): measure with *Codec test* whether reading them from the fast flash slows decoding or encoding.
4. **Take out of the codec slot the 11.6 KB WAVE-X+ never calls** (slot flash, not program flash): only if the slot needs room.
5. **Phase 5, regroup the code**: with the fast flash the cost of a cache miss dropped a lot, so the two levers dropped for processor time must be **measured again**: the signal path at `-Os` and LTO (−9.6 to −16.7 KB of flash, measured on 2.1.17). Measure processor load in DMR, P25 Phase 2 and M17 with each.
6. **Close the study**: a final table of flash, RAM and stack; take out of *Codec test* what was only there to measure, if Manuel wants.

Dropped: compressing with a decompressor (phases 2 and 3 gave more without one), moving the boot logo to the data flash (Manuel's decision), and the whole 4b (encoding does not keep up).
