# WAVE-X+: receive sensitivity against other firmware

*Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[Español](../es/SENSIBILIDAD.md) · [Index](../README.md)

> **Status (2.1.29): an estimate, not measured on the radio.** Nobody has measured the DM-32UV's sensitivity with WAVE-X+ or any other firmware yet, and no per-mode figures have been published. What follows is (1) what can be reasoned from how the radio is built, (2) what WAVE-X+'s simulator tests measure with white noise and (3) a method to measure it on the radio. Measurements will replace the estimate when there are some.

## 1. What the hardware sets and what the firmware changes

The DM-32UV's three firmwares run on the **same radio**: the same front end, the same RF chip (FD6818 / FD6818B) and the same modem (HR_C7000). The firmware **does not change the receiver's noise**, so it cannot change analog sensitivity beyond the filters it picks. What it does change is how a weak digital signal is decoded: with the same noise, a better decoder gets frames or voice out a few dB lower.

The maker's figure for the stock firmware: **0.22 µV** (≈ −120 dBm) both for 12 dB SINAD in analog and for 5 % BER in digital (Baofeng's data sheet as a dealer publishes it). It does not say whether VHF or UHF, nor at which width.

## 2. Mode by mode

Firmware: **Baofeng** (stock), **WaveX 1.5** (by uv32-wavex, which WAVE-X+ derives from) and **WAVE-X+ 2.1.29**. C/N = carrier to noise in the channel width, in the simulation (`make test`).

| Mode | Baofeng stock | WaveX 1.5 | WAVE-X+ 2.1.29 | Where the figure comes from |
|---|---|---|---|---|
| FM (voice) | 0.22 µV, 12 dB SINAD (maker) | same: same receiver | same; optional 6.25 kHz *FM narrow* filter (a little more selectivity on busy channels) | reasoning |
| AM air band | set by the receiver | set by the receiver | 1.7 / 2.5 / 3.0 kHz filters or *Auto*, experimental | reasoning |
| DMR | decoded by the HR_C7000 | same (HR_C7000 layer 2) | same | reasoning: same chip, same sensitivity |
| D-STAR | not received | sync with its polarity (PR #102 sent to WaveX) | **C/N 7 dB: 98 % of voice frames** (63 % before); 5 dB: 79 % (36 % before); header from the first frame | `tests/dstar_air_test.c` |
| C4FM (YSF) | not received | hard decision | C/N 5 dB: FICH **80 %** (69 % hard), voice 76 % (72 % hard) | `tests/dig_air_test.c` |
| P25 Phase 1 | not received | soft decision (already in WaveX 1.5) | same as WaveX 1.5: C/N 9 dB 93 % (79 % hard), 8 dB 80 % (57 % hard) | `tests/p25_air_test.c` |
| NXDN 4800 | not received | hard decision | C/N 6 dB ≥ 75 % of frames; voice at 5 dB 88 % (85 % hard) | `tests/dig_air_test.c` |
| NXDN 9600 | not received | no filter of its own | C/N 4 dB ≥ 55 % (28 % before; its own 0.2 RRC filter) | `tests/dig_air_test.c` |
| M17 | not received | hard decision | C/N 3 dB ≥ 70 % of frames; 4 dB 90 %; 6 dB 98.5 % | `tests/dig_air_test.c` |
| APRS AFSK 1200 | not known to receive it in analog | a simple demodulator | 3 slicers in parallel and 1-2 bits put right: WA8LMF CD track 2 **946** frames (520 before; Dire Wolf 927 in the same test); at noise 0.5 / 0.6: 37 / 25 of 40 (27 / 11 without the bit fix) | `tests/aprs_test.c`, FUNCTIONS 1.1 and 5.2.3 |
| APRS FSK 4800 | no | no | yes (APRS LoRa+ trackers), AX.25, FX.25 and IL2P | — |
| TETRA (π/4-DQPSK, 18,000 symbols/s) | no | no | being built (2.1.29-T*: receive through the 32 kHz wide tap, M17Forge's core). The standard for a terminal: **−112 dBm static, −103 dBm dynamic** (TU50, 8 % MER on SCH/F) | ETSI EN 300 394-1 V3.2.0, tables 7.16 and A.2 |

In short: in **FM and DMR** the three firmwares should hear the same, since the hardware does it. In the **digital modes the processor decodes** (D-STAR, C4FM, NXDN, M17, APRS) WAVE-X+ gets the signal out **1 to 3 dB lower** than a hard decision with the same noise, by the simulation; roughly 10-40 % more line-of-sight range. P25 is the same as WaveX 1.5. Baofeng's stock firmware does not receive those modes.

Caveats: the simulation uses white noise and models the radio's filters, not the real receiver; it has no fading except for P25; the "before" figures are WaveX's at the time of each change, and some improvements were sent to WaveX (if it took them, WaveX has the same figure).

## 3. How to measure it on the radio

### 3.1 Equipment

- A signal source of known level: an RF generator with modulation, or a second transmitter at **low power** through a **step attenuator** (at least 120 dB in all, into a dummy load; never on an antenna).
- A fixed attenuator or splitter so nothing overloads, and screened cable (the DM-32UV with its antenna off, an SMA adapter).
- For the digital modes, a transmitter that sends them (another DM-32UV, an MMDVM, a transmitting SDR or a test file).
- The RSPdx-R2 with the GPSDO, to check frequency and relative level.

### 3.2 Procedure

1. **Reference**: radio without antenna, source off, note the noise (*Tools > Radio check*: *Signal*, *Noise*).
2. **FM, 12 dB SINAD**: 1 kHz tone, 3 kHz deviation (wide) or 1.5 kHz (narrow); lower the level to 12 dB SINAD at the speaker output (a SINAD meter or a PC program). Note dBm.
3. **Digital**: with the attenuator, step down 1 dB at a time and send the same sequence at each step (say 60 s of voice or 100 frames). Note the **threshold**: the level where 90 % decodes (voice or frames) and where the lock goes.
4. **APRS 1200 / 4800**: 100 beacons a step; count those that show up (the `AX.25` counter in *Settings > APRS*).
5. **Repeat with each firmware** (Baofeng, WaveX, WAVE-X+), same radio, same frequency and temperature, so the difference is the firmware alone.
6. Measure on VHF (145 MHz) and UHF (435 MHz).
7. **TETRA**: the standard's method is ETSI EN 300 394-1 (clause 9.3.1): test signal T1 at −103 dBm with TU50 fading or static, and the error rate at the test connector. Without a TETRA generator, the practical reference is the share of blocks right against the carrier's level through the attenuator.

### 3.3 Results sheet

| Mode | Frequency | Width | Baofeng (dBm) | WaveX (dBm) | WAVE-X+ (dBm) | Criterion |
|---|---|---|---|---|---|---|
| FM | 145.500 | narrow | | | | 12 dB SINAD |
| FM | 435.000 | wide | | | | 12 dB SINAD |
| DMR | | | | | | 90 % voice |
| D-STAR | | | | | | 90 % voice |
| C4FM | | | | | | 90 % FICH |
| P25 | | | | | | 90 % voice |
| NXDN 4800 / 9600 | | | | | | 90 % voice |
| M17 | | | | | | 90 % frames |
| APRS 1200 | 144.800 | narrow | | | | 90 of 100 beacons |
| APRS FSK 4800 | 432.500 | | | | | 90 of 100 beacons |
| TETRA | 390–430 | 25 kHz | — | — | | blocks right (*Wide tap* / TETRA screen); ETSI reference −112 dBm static |
