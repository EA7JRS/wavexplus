<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# DMR Tier III trunking — reference

Summary in our own words of the facts WAVE-X+ relies on. Source:
**RadioFoundry** (MIT), <https://radiofoundry.org/docs/spec/dmr-trunking>.
Cited by `src/t3.c`. For the complete document use the canonical page.

## Standards

Based on **ETSI TS 102 361-4** (Tier III trunking), with TS 102 361-1 (air
interface) and TS 102 361-2 (voice and generic services). Section numbers
refer to -4 unless marked otherwise.

## Scope

Only the standard's own trunking protocol (**FID 0**), no proprietary one.
CSBKs with other FIDs are counted and ignored.

## CSBK layout

After BPTC decoding, a CSBK is **12 octets**:

| Octet | Field |
|---|---|
| 0 | Last-Block flag, Protect flag, 6-bit opcode |
| 1 | Feature Set ID (FID) |
| 2–9 | fields, MSB first |
| 10–11 | CRC-CCITT |

CRC masks: CSBK `0xA5A5`, MBC header `0xAAAA`, MBC continuation none.

## Opcodes decoded

`C_ALOHA`, `C_BCAST`, `C_AHOY`, `C_ACKVIT`, `C_MOVE`, `C_RAND`, `C_ACKD`,
`C_ACKU`, `P_ACKD`, `P_ACKU`, `P_CLEAR`, `P_PROTECT`, `P_MAINT`, and the
grants PV, TV, BTV, PD, TD (with duplex and multi-item variants).

## System identity

The 16-bit **C_SYScode** holds MODEL (2 bits), NET and SITE (14 bits
together) and PAR (2 bits). PAR sets which control categories may use the
TSCC.

## Notes

- Channel numbers (LPCN, 1–4094) resolve through learned channels, a
  programmed table or a fixed formula.
- Authentication uses a 128-bit key and an RC4-based response, only when a
  key is configured.
- Some features are marked unverified on air, such as the packet-data IP
  SMS path.
