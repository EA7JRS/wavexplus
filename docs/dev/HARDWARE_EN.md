<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# WAVE-X+ (Baofeng DM-32UV) — chips and drivers

Developer reference: which ICs the radio carries and which firmware file
drives each. For anyone contributing or debugging at a low level. Register
addresses come from `src/hw.h` (our own code); part numbers and specs from
the manufacturers' datasheets (see §10). Nothing here reproduces
proprietary documentation. (Spanish version: [HARDWARE.md](HARDWARE.md).)

> Two modem/trunking reference notes are now in [`docs/spec/`](../spec/),
> summarised from **RadioFoundry** (MIT): the firmware cites them in
> `src/phy.c` (`docs/spec/modem-hrc7000.md`) and `src/t3.c`
> (`docs/spec/dmr-trunking.md`).

---

## 1. Block diagram

```
                 +-------------------------------+
   SPI0  <-----> |  SPI NOR flash (XIP)          |   codeplug, calibration,
                 +-------------------------------+   databases and settings
                               |  flash.c / xip.c
                 +-------------------------------+
   LCD i8080 <-- |        HR_C7000  (SoC)        | --> speaker (audio FIFO)
   Keypad    --> |  C-SKY CK803S core @84 MHz    | <-- microphone (FM codec)
   LED       <-- |  + DMR/4FSK baseband modem    |
                 +-------------------------------+
                      |  3-wire bus (GPIO)   |  I2C (2 GPIO)
                 +----------------+   +--------------------+
                 |    FD6818       |   |    RDA5807P        |
                 |  RF transceiver |   |  broadcast FM RX   |
                 |  VHF/UHF FM     |   |  (RDS/RBDS)        |
                 +----------------+   +--------------------+
```

The **HR_C7000** is both the application microcontroller (C-SKY CK803S
core, running the firmware by XIP from flash) and the baseband modem for
the digital modes. The **AMBE+2** voice codec is not a chip: it runs in
software, taken from the stock firmware (see §6).

---

## 2. HR_C7000 — SoC (core + modem)

`src/hw.h`: *«HR_C7000 (C-SKY CK803S) register addresses and board pins of
the Baofeng DM-32UV»*. No public datasheet; timing and register map are
summarised in [`docs/spec/modem-hrc7000.md`](../spec/modem-hrc7000.md)
(from RadioFoundry, MIT).

- **Core**: C-SKY CK803S (V2), APB bus at 84 MHz. `src/board.c` reads the
  core ID (`board_cpuid`, `cr<13,0>`) and probes the DSP/FPU extensions
  (`cpuprobe.S`); built for plain `ck803s`.
- **Register map** (from `hw.h` and the spec): system block (clocks,
  reset, PLL, IO mux) at `SYS 0x11000000`; TX RAM `0x16000000` and RX RAM
  `0x160004B0` (1200 bytes each); audio FIFO and codec registers around
  `0x16000980`; mic PCM `0x18000000` and speaker PCM `0x180000A0`.
- **Start-up and system**: `src/board.c` + `src/hw.h` — power latch,
  watchdog (~4 s, `WDT 0x14010000`), IO mux and pins, DesignWare timers
  (`T1 0x14000000`, 84 MHz, `delay_us`), cache (`CACHE_CR 0xE000F000`),
  debug serial.
- **XIP / flash**: `src/xip.c` — everything touching the flash controller
  runs from RAM (`.ramfunc`), interrupts off.
- **FM / modulation**: `src/c7000.c` — two-point modulation (through the
  FD6818), mic codec, transmitted CTCSS/DCS and tones (1750 Hz, roger
  beep, AFSK).
- **Digital physical layer**: `src/phy.c` — `phy_tx_begin(...)`, reusable
  TX (D-STAR, M17, P25, YSF, WaveX texts, SSTV/SSDV). 4FSK at **4800
  baud**, 38.4 kHz internal sampling, 30 ms timeslots, outer symbols at
  ±1944 Hz; a slot boundary is the first of PHY_RDY / TX / RX in the slot
  (see the spec).
- **Speaker audio**: `src/voice.c` — 32-sample FIFO pushed by a 2 ms
  interrupt.
- **Analog RX DSP**: `src/adsp.c` — CW, notch and noise-reduction filters
  on the audio that enters through the HR_C7000.

## 3. FD6818 — main RF transceiver

`src/rf.c` / `src/rf.h`. Datasheet: **FD6818 Programming Guide REV.1.0.0**
(see §10; marked **CONFIDENTIAL**).

- FM VHF/UHF receiver and AM air band; three-wire bus on GPIO; RX set-up,
  squelch, RSSI, noise reading, SNR, CTCSS and the speaker path.
  **Receive only** in this file (PA off).
- Identification: register 0 after a reset gives the chip id — `0x4819` =
  FD6818, `0x4829` = FD6818B (`rf.h`, `chip_id`); `section` marks the
  locked RF section (`A`/`B`/`-`).
- Chip modes (from the datasheet index): voice, SCRAMBLE, DTMF, SELCALL,
  1050 Hz, FSK, DISC baseband and BYPASS (for DMR/dPMR), VCO, sub-audio
  (CTCSS/DCS), VOX/TOT, SQ with RSSI/NOISE/SNR, SOFT MUTE.
- FM **transmit** is modulated by the HR_C7000 (`c7000.c`) through this
  chip (two-point modulation).

## 4. RDA5807P — broadcast FM radio

`src/bcast.c` + `src/rds.c`. Datasheet: **RDA5807P** (I-Biznes/RDA, §10).

- Stereo FM receiver **76–108 MHz**, digital low-IF, AGC, 32.768 kHz
  crystal, 50/75 µs de-emphasis, RSSI, 2.7–5.5 V supply, I2C.
- **Bus**: bit-bang I2C on two GPIO (open drain, ~100 kHz), sequential
  writes (address `0x10`, registers 02, 03…).
- **RDS/RBDS**: `rds.c` builds station name, radio text and PI code from
  register `0x0B`. Extras (bass, mono/stereo) from the stock firmware
  (issue #44: Auto off counts it as activity).

## 5. SPI NOR flash

`src/flash.c` + `src/xip.c`. Holds the codeplug, factory calibration,
databases and settings. SPI0, mode 0/3.

> **Capacity — to confirm.** The `flash.c` comment says "16 MB" and the
> map below reaches `0xFFF000` (~16 MB, 128 Mbit). The uploaded datasheet,
> **SST25VF016B**, is **16 Mbit = 2 MB**, which does **not** cover that
> map. Either the main part is 128 Mbit (and the SST25VF016B is secondary
> or the wrong datasheet), or there are two memories. Read the chip
> marking on the board to settle it. (SST25VF016B: SPI mode 0/3, up to 80
> MHz, 4 KB sectors and 32/64 KB blocks, chip-erase 35 ms, sector 18 ms,
> byte-program 7 µs.)

Map (from `src/flash.h`):

| Address | Size | Content | Driver |
|---|---|---|---|
| `0x030E8000` | — | AMBE+2 codec slot (from stock firmware) | `codec.c` |
| `0x71E000` / `0x71F000` | 2×4 KB | WaveX settings (alternated) | — |
| `0x750000`–`0x770000` | 32 sect. | APRS symbol pictures (`symdb.c`) | APRS+ |
| `0x770000`–`0x79A000` | 40 sect. | SSTV send-picture, `"WXTX"` | `sstvtx.c` |
| `0x800000`–`0xF68000` | — | DMR ID database (24 B/record) | `iddb` |
| `0xF68000`–`0xF78000` | 16 sect. | talkgroup names (`tgdb.c`) | APRS+ |
| `0xF78000`–`0xF80000` | 8 sect. | GPS track (12 B/point ring) | — |
| `0xF80000`–`0xFB0000` | — | channels and zones | `chans.c` |
| `0xFB0000` | 1 sect. | satellites from the website, `"WXTL"` | `sats.c` |
| `0xFB1000`–`0xFB8000` | 7 sect. | last SSDV image (112 packets) | `ssdv.c` / `ssdvtx.c` |
| `0xFB8000`–`0xFBB000` | 2+2 sect. | APRS settings and messages | `aprs.c` |
| `0xFBC000` / `0xFBD000` | 1+1 sect. | WaveX 1.7 contacts and waypoints | compatibility |
| `0xFC0000`–`0xFF0000` | — | repeaters from the website, `"WXRP"` | RPT |
| `0xFF0000`–`0xFFF000` | — | **WAVE-X+ own area**: fork settings (`xplus.c`), Inbox (`inbox.c`), QR/ICE card (`card.c`), VOR list (`vordb.c`) | fork |

> WAVE-X+ only writes its own sectors and the ones WaveX already used; it
> never touches the codeplug, contacts or factory calibration.

## 6. AMBE+2 voice codec (software)

`src/codec.c` + `src/ambe.c`. **No vocoder chip**: AMBE+2 runs on the core
itself. The installer carves the codec from the owner's stock firmware (on
their PC) and writes it to the slot (`0x030E8000`); WAVE-X+ runs it from
RAM. **No codec bytes are part of WAVE-X+.** Reference: *The AMBE+2™
version 1.6 Vocoder* (EF Johnson / DVSI; patented vocoder — see §10).

- `ambe.c`: AMBE+2 frames as DMR carries them (72 bits on air, four
  interleaved code words) ↔ 49 voice bits, with error correction and soft
  decision (`ambe_soft_fix`) for the 4FSK receivers (NXDN, dPMR).
- `codec.c`: measures and can run the codec where it lies in flash.

## 7. Display, keypad, LED

- **LCD**: `src/lcd.c` — 240×320 **ST7789VW** (Sitronix), RGB565, on the
  HR_C7000's i8080 controller. Datasheet §10.
- **Keypad**: `src/keys.c` — 5×4 matrix whose rows are the LCD data lines
  (DB0–DB4), plus SK1/SK2 and PTT.
- **LED**: `src/led.c` / `led.h` — top LED patterns.
- **CW keyer**: `src/cwkeyer.c`.

## 8. Quick driver → chip → file table

| Driver | Chip / block | Files |
|---|---|---|
| Start-up, clocks, mux, watchdog, timers | HR_C7000 (CK803S) | `board.c`, `hw.h`, `cpuprobe.S` |
| Execute-in-place (XIP) | HR_C7000 + SPI flash | `xip.c` |
| Flash reads | SPI NOR flash | `flash.c`, `flash.h` |
| FM modulation, mic, tones, CTCSS/DCS TX | HR_C7000 + FD6818 | `c7000.c` |
| Digital-mode physical layer (TX) | HR_C7000 (modem) | `phy.c`, `phy.h` |
| Speaker audio (FIFO) | HR_C7000 | `voice.c` |
| Analog RX DSP | HR_C7000 | `adsp.c` |
| FM/AM receiver, squelch, RSSI, CTCSS | FD6818 | `rf.c`, `rf.h` |
| Broadcast FM + RDS | RDA5807P | `bcast.c`, `rds.c` |
| Vocoder (software) | AMBE+2 v1.6 | `codec.c`, `ambe.c` |
| Display | ST7789VW (i8080) | `lcd.c` |
| Keypad / PTT | 5×4 matrix | `keys.c` |
| LED | top LED | `led.c` |
| Installer protocol (USB serial) | — | `port.c`, `port.h` |

## 9. Modem and trunking references (in the repo)

Summarised from RadioFoundry (**MIT**, GPL-3 compatible), now in
[`docs/spec/`](../spec/):

- [`modem-hrc7000.md`](../spec/modem-hrc7000.md) — HR_C7000 modem timing
  and registers. Cited by `src/phy.c`.
- [`dmr-trunking.md`](../spec/dmr-trunking.md) — DMR Tier III (ETSI TS 102
  361-4). Cited by `src/t3.c`.

## 10. Manufacturers' datasheets (NOT in the repo)

The chip datasheets are **third-party and all rights reserved**; they are
not redistributed with the firmware. They are used only as a reference for
the data above. Keep them outside the public repository:

| Chip | Document | Licence note |
|---|---|---|
| FD6818 | *FD6818 Programming Guide* REV.1.0.0 | **CONFIDENTIAL** — do not publish |
| RDA5807P | *RDA5807P Single-Chip FM Receiver* | © RDA / I-Biznes |
| SST25VF016B | *16 Mbit SPI Serial Flash* (Microchip/SST, S71271) | © Microchip |
| ST7789VW | *ST7789VW Datasheet* v1.0 (Sitronix) | © Sitronix, all rights reserved |
| AMBE+2 | *The AMBE+2™ v1.6 Vocoder* (EF Johnson / DVSI) | © EFJ; patented vocoder |
| HR_C7000 | — (no public datasheet) | see `docs/spec/modem-hrc7000.md` |

## 11. Investigation notes (2.1.38)

Two datasheet-suggested improvements were investigated and **not** done:

- **LCD anti-tearing via the ST7789 TE line**: `lcd.c` already enables the
  panel's TE output (`0x35`), but `hw.h` defines **no** TE/FMARK pin and the bus
  is i8080 with the data lines shared with the keypad; no GPIO reads the TE
  signal. Syncing writes to V-blank is **not possible** without hardware
  changes. (The flash quad-SPI is already enabled, so there's no room there
  either.)
- **FD6818 modulation/mic tuning**: FM deviation (`dev_sh`, `dev_lvl`) is a
  **factory-calibrated, regulatory limit** (12.5/25 kHz masks), and TX goes
  through the **HR_C7000's two-point modulation** (`c7000.c`), not the FD6818
  mic path. Touching those registers risks going out of mask or breaking
  calibration for no real gain, so it is left alone. What the firmware already
  uses from the FD6818: SNR soft mute, scrambler, SNR, RSSI+noise squelch,
  CTCSS/DCS, VOX, AM air band.

The **5-tone SELCALL** (which the FD6818 also supports in hardware) was
implemented in **software** (`selcall.c`) like the rest of the signalling:
tones through the HR_C7000, Goertzel decoding on the flat audio.
