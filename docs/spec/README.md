<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# docs/spec — modem and trunking references

Factual reference notes that the firmware source cites by name. They are
**summaries in our own words**, drawn from **RadioFoundry**'s published
documentation, which is **MIT-licensed** (GPL-3 compatible):

- Canonical source: <https://radiofoundry.org/docs/spec/>
- RadioFoundry project: <https://github.com/radiofoundry/radiofoundry>

They record the facts WAVE-X+ relies on (register map, timing, PDU
layouts). They are **not** a copy of RadioFoundry's full documents; for
the complete text, use the canonical pages above.

| File | What | Cited by |
|---|---|---|
| [`modem-hrc7000.md`](modem-hrc7000.md) | HR_C7000 baseband modem: registers, RAM map, slot timing, 4FSK | `src/phy.c` |
| [`dmr-trunking.md`](dmr-trunking.md) | DMR Tier III (ETSI TS 102 361-4): CSBK layout, opcodes | `src/t3.c` |

Chip datasheets (FD6818, RDA5807P, SST25VF016B, ST7789VW, AMBE+2) are
third-party and **not** kept here; see [`../dev/HARDWARE.md`](../dev/HARDWARE.md) §10.
