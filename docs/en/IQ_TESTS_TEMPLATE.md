<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# WAVE-X+: template for I/Q transmit-test reports

*Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[Español](../es/PLANTILLA_PRUEBAS_IQ.md) · [Index](../README.md)

> **How to use this template.** Copy this file to `docs/en/IQ_TESTS_<YYYY-MM-DD>.md` (and the Spanish one to `docs/es/PRUEBAS_IQ_<YYYY-MM-DD>.md`), put the date in the title, fill in only what you measure and delete what you don't touch. **No invented figures**: an unmeasured cell stays empty or "—". The date goes in the title and the filename (it is a dated report, not bumped to later versions). Add the link in `docs/README.md`.

What the Baofeng DM-32UV **transmits** with WAVE-X+, measured by EA7JRS against a reference receiver on `<date>`. Tests tied to versions `<version/s>`.

## 1. Method

| | |
|---|---|
| Receiver | `<e.g. SDRplay RSPdx-R2 with SDRconnect, I/Q WAV recording, <rate> kS/s, 16 bits>` |
| Frequency reference | `<e.g. GPSDO Leo Bodnar LBE-1420 into the receiver's clock>` |
| Radio | Baofeng DM-32UV, *Freq trim* `<±x.x ppm>`, `<antenna / coupling>` |
| Firmwares | `<official 2.1.xx and test builds 2.1.xx-Xn>` |
| Analysis | `<digital FM discriminator on the I/Q; 99 % peak deviation, 99 %-power bandwidth, harmonics and sidebands in dBc; decoding with src/*.c in the simulator and an independent decoder>` |

Note: the receiver level `<is / is not>` calibrated. `<What is and isn't measured.>`

## 2. `<Test topic, e.g. CW carrier / APRS deviation>`

`<Tables with whatever columns apply. Useful columns:>`

| Firmware / setting | Peak (99 %) | 99 % bandwidth | Harmonics / spurs (dBc) | Frames decoded |
|---|---|---|---|---|
| `<build>` | `<kHz>` | `<kHz>` | `<dBc>` | `<n of n>` |

## 3. LR-FHSS (sample for sigidwiki / Artemis)

A fresh recording for the LR-FHSS entry (none on sigidwiki). Target: I/Q centred on **434.000 MHz**, **125 kS/s or more**, **AGC off**, with the **6-char locator** in the beacon.

| Item | Value |
|---|---|
| Centre frequency / rate / bits | `<434.000 MHz / … kS/s / 16>` |
| Hop sequence and header count | `<lrfhss.hopSeq / hdrCount>` |
| `PB1 <callsign> <locator> <dBm>` decoded | `<yes/no, text>` |
| Fragments inside the recorded band | `<x of 13>` |
| WAV name (with the frequency if the recorder writes no `auxi`) | `<..._434000000HZ.wav>` |

## 4. P25 trunking check (optional)

With a signal or recording of a P25 control channel: confirm the radio shows site/system and flags deny/queue/roaming (see [Functions 5.1b](FUNCTIONS.md)).

| What | Observed |
|---|---|
| "Control ch. sys … site …" | `<yes/no>` |
| BUSY / QUEUED on deny/queue | `<yes/no>` |
| ROAM on system change | `<yes/no>` |
| Phase 2 (TDMA) followed on RX | `<yes/no>` |

## 5. Digital and analog modes

| Mode | Measured |
|---|---|
| FM narrow (voice) | `<…>` |
| DMR | `<…>` |
| D-STAR | `<…>` |
| C4FM (YSF) | `<…>` |
| P25 phase 1 / 2 | `<…>` |
| NXDN 4800 / 9600 | `<…>` |
| M17 | `<…>` |
| TETRA (RX) | `<…>` |
| APRS FSK 4800 (G3RUH) | `<…>` |

## 6. Pending

- `<what is left to measure>`
