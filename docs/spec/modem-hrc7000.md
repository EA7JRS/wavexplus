<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# HR_C7000 baseband modem — reference

Summary in our own words of the facts WAVE-X+ relies on. Source:
**RadioFoundry** (MIT), <https://radiofoundry.org/docs/spec/modem-hrc7000>.
Cited by `src/phy.c`. For the complete document use the canonical page.

## What it is

The HR_C7000 (HRC7000 family, "C-SKY class" radios) carries both the
application CPU core and the DMR/4FSK baseband modem. The AMBE+2 voice
codec is **not** part of RadioFoundry or WAVE-X+: it is taken from each
radio's stock firmware.

## Air / modem

- 4FSK, **4800 baud**; internal sampling **38.4 kHz**.
- Outer symbols at **±1944 Hz**; a carrier offset adds DC on top.
- Timeslots are **30 ms**. The TX and RX timeslot interrupts each fire
  every 30 ms.
- **PHY_RDY** (system interrupt bit 12) comes first in each slot and sets
  the slot clock; in physical-layer mode the TX and RX timeslot
  interrupts follow in the same slot. A slot boundary is the first of
  these three seen in a slot.
- The RF TX interrupt fires **3.1 ms** before each TX burst (with
  `RF_CONTROL 0x00041F1A`). Each burst is preceded by a 24-bit CACH.

## Register / RAM map

| Address | Use |
|---|---|
| `0x11000000` | register block (clocks, reset, IO mux) |
| `0x16000000` | TX RAM (1200 bytes) |
| `0x160004B0` | RX RAM (1200 bytes) |
| `0x16000960`–`0x1600097A` | AMBE voice RAM |
| `0x16000980` | prompt FIFO |
| `0x160009C0` | codec registers |
| `0x18000000`–`0x1800009F` | mic PCM |
| `0x180000A0`–`0x1800013F` | speaker PCM |

Example registers: `WORK_MODE 0x100`, `RF_MODE 0x104`,
`LAYER2_CONTROL 0x400`.

> These addresses match `src/hw.h` (system block `0x11000000`) and the
> audio FIFO used by `src/voice.c`.
