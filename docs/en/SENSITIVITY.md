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

### 3.4 A general check on the cable, without instruments

With the programming cable and `tools/traza.py` the receiver is checked without a generator: the noise floor, the squelch, the site's noise and the GPS. It gives no absolute values (those take sections 3.1 to 3.3).

1. On the radio, Settings > Scan & more > Cable = Debug log. On the PC, from the repository folder: `py tools\traza.py COM15` (the cable's port; `py -m pip install pyserial` the first time).
2. Before each stretch, type a note and press Enter; **the note first, then the change** on the radio, because the note counts from the moment Enter is pressed. 30 s a stretch.
3. Stretches: without and with the antenna, on 145.500 and 433.500, with Squelch at 4; then 144.800 for a long while (APRS traffic) and a nearby repeater opened several times, with RX DSP on and off.
4. Ctrl+C: the summary per stretch comes out and is kept in `traza-DATE-TIME.txt`.

What to look at:

| What | Where | Expected |
|---|---|---|
| Squelch | `abierto` (open) in the summary | 0 % without a signal, with and without the antenna; opens and shuts with each repeater tail |
| Site noise | `dBm` with the antenna minus `dBm` without | the less the better; over 10 dB hides weak signals |
| Empty channel | `noise` | 43 to 63 on an empty channel; under 20 with a clear signal |
| Learned level | `quiet` | follows the channel's noise in under a minute |
| Audio | `rms` of the `sinad` line | steady; the line comes out with the squelch shut too |
| GPS (2.1.44) | a `gps` line every 5 s | `fix 3D`, `ant ok`, signal from 25 dB-Hz up |
| Own transmissions | `TX` lines | one each time the PTT is pressed |

The level in dBm of section B radios **is not calibrated at the low end** (see the results): it compares stretches with each other, it is not a measurement.

#### Results of 2027-01-01 (section B DM-32UV, WAVE-X+ 2.1.43, rubber antenna, indoors, next to the PC)

| Stretch | dBm | noise | open |
|---|---|---|---|
| 145.500 no antenna | -153 | 53 | 0 % |
| 433.500 no antenna | -160 | 53 | 0 % |
| 145.500 with antenna | -128 | 61 | 0 % |
| 433.500 with antenna | -146 | 53 | 0 % |
| 144.800 with antenna | -121 | 60 | 0 % |

- **Squelch at 4: fine.** Shut in all five; `quiet` rose from -154 to -129 in about 50 s when the antenna went on at 145.500.
- **Local noise**: 25 dB on 145.500, 32 dB on 144.800 and 13 dB on 433.500 over the floor without an antenna. It is the site's (PC, cable, power supplies), not the radio's.
- **The level reads low at the bottom**: the own noise of a 12.5 kHz FM receiver is about -128 dBm, so -153 and -160 cannot be. The fixed offset of section B (`RSSI_B_DB`, 36 dB, in `src/rf.c`) looks too large and is not the same on the two bands. **Pending**: measure with a signal of known level (10 dB steps from -120 to -60 dBm on both bands) before changing it.
- **Audio**: `rms` 8000 to 8600 in every stretch.
- **GPS** (from the module's sentences, at start): 3D fix, 19 satellites used, HDOP 0.6, `ANTENNA OK`, signals up to 36 dB-Hz.
- **Not tried**: APRS (nobody transmitted on 144.800 in 2 minutes), the repeater, FM audio with RX DSP off and the S-meter with a generator.
- **To confirm**: 96 s into 144.800 the trace stopped for 2 s and the SINAD meter restarted, as when the radio transmits; if it was an APRS beacon of its own, it left no `TX` line in the log.

### 3.5 What the maker states, as the yardstick

From Baofeng's user manual for the DM-32UV (version DM32UV_EN_V1.0, February 2025, appendix B). These are the figures the maker declares for the set, whatever the firmware: the bar for the measurements of sections 3.2 and 3.4.

| What | Maker's figure | How it is checked here |
|---|---|---|
| Analog sensitivity | -122 dBm (12 dB SINAD) | generator with a 1 kHz tone and the `sinad` line (3.2, step 2) |
| Digital sensitivity | -120 dBm (BER ≤ 5 %) | step attenuator and share of voice or frames (3.2, step 3) |
| Frequency stability | ±2.5 ppm | a carrier against a reference; Freq trim corrects up to ±5 ppm |
| Adjacent channel selectivity (wide / narrow) | ≥ 65 / ≥ 60 dB | two generators; not measured |
| Intermodulation (wide / narrow) | ≥ 62 / ≥ 58 dB | two generators; not measured |
| Audio | ≤ 1 W, distortion < 10 % | not measured |
| Receive current | ≤ 380 mA | supply with an ammeter; not measured |
| Output power | 8 / 4 / 1 W | wattmeter and dummy load |
| Spurious at the antenna port | ≤ -20 dBm (9 kHz to 12.75 GHz) | analyser; the [I/Q tests](IQ_TESTS_2026-12-26.md) for what is near the carrier |

**What follows for the level of section B radios.** With 12 dB SINAD at -122 dBm, the receiver's own noise in a 12.5 kHz channel sits near -128 dBm. On the radio of 2027-01-01 (section B) the FD6818B's register `0x67`, with the chip's formula and **without** the 36 dB offset (`RSSI_B_DB`), gives -117 dBm on 145.500 and -124 dBm on 433.500 with no antenna: 11 and 4 dB from that floor, not 36. The offset was set in 1.1.1 from a single reading of another radio (01.050) on an empty channel **with an antenna** (-76 dBm), which may have been site noise: on this one, with the antenna, the same empty channel gives -92 dBm before the offset. Everything points to most of the 36 dB being too much, but the detector need not be linear next to the floor: the new value is set with a signal of known level, not with this.

### 3.6 What the DMR standard asks (ETSI TS 102 361)

Baofeng's manual declares the digital protocol as ETSI TS 102 361-1, -2 and -3. The standard **sets no sensitivity**: for the radio requirements it points to EN 300 113 and EN 300 390 (part 1, clause 10.1). What it does set, and can be checked on the radio:

| What | Standard | Value | On 145.500 / 433.500 | How it is checked |
|---|---|---|---|---|
| Transmit frequency error (portable, 50 to 600 MHz) | 361-1, 10.1.3 | ±2 ppm | ±291 Hz / ±867 Hz | a carrier against a reference; stricter than the manual's ±2.5 ppm |
| Symbol clock drift | 361-1, 10.1.4 | ±2 ppm | | I/Q recording of a long call |
| 4FSK rate and levels | 361-1, 10.2 | 4 800 symbols/s; ±1 944 Hz and ±648 Hz | | I/Q recording ([I/Q tests](IQ_TESTS_2026-12-26.md)) |
| Deviation with the test signal (+3 +3 -3 -3...) | 361-1, 10.2.2.3 | 2 749 Hz ±10 % (2 474 to 3 024 Hz) | | FM demodulator without de-emphasis, 15 Hz to 3 kHz |
| Burst power ramp | 361-1, 10.2.3.1.1 | 1.5 ms up and down; within -3 and +1 dB over the 27.5 ms; -57 dBm outside | | I/Q recording of a burst |
| Frequency during the burst | 361-1, 10.2.3.4 | ±100 Hz about the mean | | I/Q recording |
| Transmit time-out (Tier II) | 361-2, 6.1 and annex A | 0 (no limit) to 180 s | | Settings > TX limit |
| Text over IP | 361-3, 5.7.1 | UTF-16BE, UDP port 5016 | | a message with another make of radio |
| Location over IP | 361-3, 5.7.2 | LIP protocol, UDP port 5017 | | |
| Confirmed data: response wait, retries | 361-3, annex A | 180 ms recommended; 8 retries at most; 60 s in all | | a confirmed message to a radio that is off |
| "Feature not supported" answer | 361-2, 5.1.2 | mandatory for every radio: CSBK `NACK_Rsp` | | ask the radio for something it does not do (another radio or the hotspot) |

Where WAVE-X+ stands (read in the code on 2027-01-01, not measured):

- **Text over IP**: read and sent on port 5016 (`src/dmr.c`), the format chosen in Text format for other makes' sake.
- **Transmit time-out**: since 2.1.45, on a DMR channel it stops at 180 s at most even with TX limit at 5 min (`dmr_tot_limit` in `src/dmr_rules.h`); on FM the standard does not apply.
- **Frequency**: Freq trim corrects in tenths of a ppm up to ±5 ppm, enough to bring the radio within ±2 ppm.
- **"Feature not supported"**: since 2.1.45 the radio answers with `NACK_Rsp` (`dmr_fns_nack` in `src/dmr_rules.h`, `csbk_rx` in `src/dmr.c`). Up to 2.1.44 it kept quiet.
- Deviation, ramp and frequency during the burst are the DMR chip's (HR_C7000) with the factory calibration: checked with an I/Q recording.

### 3.7 The SINAD criterion of ETSI's analog standards

ETSI's radio standards for analog voice measure sensitivity at **20 dB SINAD with psophometric weighting** (ITU-T O.41), not the unweighted 12 dB of Baofeng's manual. The log's `sinad` line gives both figures (`sinad` unweighted and `psof` weighted), so it serves both criteria.

Read in the standards' text on 2027-01-01:

| What | EN 300 086 (land mobile, with an antenna connector) | EN 301 178 (portable maritime VHF) |
|---|---|---|
| Maximum usable sensitivity | 20 dB psophometric SINAD with at least half the rated audio power (8.1) | the same (9.3) |
| Limit, normal conditions | +6 dBµV emf (8.1.3) | +6 dBµV emf (9.3.3) |
| Limit, extreme conditions | +12 dBµV emf | +12 dBµV emf |
| Test modulation | 1 kHz tone at 60 % of the maximum deviation (6.1): ±1.5 kHz on 12.5 kHz, ±3 kHz on 25 kHz | 1 kHz, ±1.5 kHz or ±3 kHz (6.4) |
| Adjacent channel selectivity | 60 dB on 12.5 kHz, 70 dB on 20 / 25 kHz; 10 dB less in extreme conditions (8.4.3) | the same (9.5.3) |
| Spurious response rejection | not read | 70 dB (9.6.3) |
| Intermodulation | not read | 68 dB (9.7.3) |
| Blocking | not read | 90 dBµV emf (9.8.3) |
| Transmit frequency error | by band and channel spacing (7.1.3; the table could not be read well) | ±1.5 kHz (8.1.3) |

**In dBm.** An emf of +6 dBµV into 50 Ω is 0 dBµV at the terminals: **-107 dBm**; +12 dBµV emf is -101 dBm. ETSI's bar is 15 dB easier than Baofeng's (-122 dBm), though it asks 20 dB psophometric instead of 12 unweighted.

**How it applies here.** Generator with a 1 kHz tone at ±1.5 kHz (narrow) or ±3 kHz (wide), lower the level until `psof` reads 20.0 dB and note the dBm: it must be -107 or less. Two differences from the standard: the radio's meter works on the demodulated audio before the speaker (the standard measures at the audio output, at half rated power), and with the cable on, PC noise can get in. It is a check, not a certification test. EN 301 178 is the one for the maritime mode (the MARINE app).

Other standards that use SINAD, **cited by Manuel and not checked here**: EN 300 296 (integral antenna), EN 300 225 (survival craft maritime VHF), EN 301 166 (narrow band), EN 300 220 (short range), and for the method ETR 027 and TR 100 028 (uncertainty).
