# TX/RX Frequency & Mode Reference — Baofeng DM-32UV (WAVE-X+ 2.1.53)

## 1. Hardware & IARU Policy Frequency Coverage (`src/rf.c`)

| Frequency Range | Receive (RX) | Transmit (TX) | Modulation, Hardware Limits & Enforced Policy |
|---|---|---|---|
| **16.000 – 108.000 MHz** | Yes (RX) | Blocked | No TX PA stage below 136 MHz. FM (25/12.5 kHz), **SSB** (USB; labeled LSB < 10 MHz), **CW** (700 Hz sidetone), and WFM broadcast (87.5–108 MHz with RDS). |
| **108.000 – 137.000 MHz** | Yes (AM Only) | Blocked | Automatic **AM** demodulation across the full civil VHF airband (`108–136.975 MHz`) and VOR beacons, with exact **`8.33k`** step (`25000 / 3 Hz`, 0 Hz drift). |
| **137.000 – 174.000 MHz** | Yes (RX) | IARU Region TX | **PA Hardware:** 136–174 MHz. **IARU Policy:** R1 `144.0–146.0 MHz`; R2/R3 `144.0–148.0 MHz`. **Marine VHF (`156.000–162.025 MHz`):** RX only. With Settings > Zones & region > TX range > Wide, PTT transmits over `136–174 MHz`, except DSC channel 70 (`156.525`) and AIS (`161.975`, `162.025`). |
| **174.000 – 400.000 MHz** | Yes (RX) | Blocked* | *Building with `-DWAVEX_TX220` enables `222.0–225.0 MHz` (IARU Region 2). |
| **400.000 – 470.000 MHz** | Yes (RX) | IARU Region TX | **PA Hardware:** 400–470 MHz. **IARU Policy:** R1/R3 `430.0–440.0 MHz`; R2 `420.0–450.0 MHz`. **Hard TX lockout:** `406.0–406.1 MHz` (Cospas-Sarsat). PMR446 (`446.0–446.2 MHz`): RX only as it comes. With TX range > Wide, PTT transmits over `420–470 MHz`. |
| **470.000 – 740.000 MHz** | Yes (RX) | Blocked | Continuous standard RX coverage; receive-only. |
| **740.000 – 1300.000 MHz** | RX Wide Receive | Blocked | Requires *Settings > Scan & more > Wide receive* (includes 23 cm band: `1240–1300 MHz`). `824–849` and `869–894 MHz` (cellular telephones) are never received. |

## 2. FM Bandwidth & IF/RF Filters (`src/rf.c`, register `0x43`)

| Mode / Setting | Register `0x43` | RF Filter / Channel | Recommended Use |
|---|---|---|---|
| **FM Wide (25 kHz)** | `0x4028` | 3.75 kHz RF / 25 kHz ch | Full-deviation (±5 kHz) repeaters and simplex without audio clipping. |
| **FM Narrow (12.5 kHz)** | `0x2048` (B) / `0x3008` (A) | 2.5–3.0 kHz RF / 12.5 kHz ch | Narrowband (±2.5 kHz) channels with improved adjacent-channel rejection. |
| **FM Narrower (`SET_FMNRW`)** | `0x2058` (B) / `0x2018` (A) | 2.5 kHz RF / 6.25 kHz ch | High-selectivity RX in crowded urban bands. |

## 3. Quick Band Selector (`BANDS`, `src/bands.inc`)

| Band | Range (MHz) | TX | Default Band-Stacking Slots |
|---|---|---|---|
| **17m HF** | 18.068 – 18.168 | RX | 18.080 CW · 18.130 USB |
| **15m HF** | 21.000 – 21.450 | RX | 21.050 CW · 21.200 USB |
| **12m HF** | 24.890 – 24.990 | RX | 24.900 CW · 24.940 USB |
| **11m CB** | 26.965 – 27.405 | RX | 27.005 CW · 27.385 USB · 27.185 FM |
| **10m HF** | 28.000 – 29.700 | RX | 28.050 CW · 28.500 USB · 29.600 FM |
| **8m** | 40.660 – 40.700 | RX | 40.675 CW · 40.680 USB |
| **6m** | 50.000 – 54.000 | RX | 50.090 CW · 50.150 USB · 51.510 FM |
| **4m** | 70.000 – 70.500 | RX | 70.050 CW · 70.200 USB · 70.450 FM |
| **Air AM** | 108.000 – 137.000 | RX | 121.500 AM (`25k`, `12.5k`, `8.33k` steps) |
| **2m VHF** | 144.000 – 148.000 | **TX/RX** | 145.500 FM (146.520 R2) · 144.050 CW · 144.300 USB |
| **Marine** | 156.000 – 162.025 | RX | 156.800 FM (CH 16) + 57 ITU channels (`CH 01–28`, `60–88`) |
| **70cm UHF** | 420.000 – 450.000 | **TX/RX** | 433.500 FM (446.000 R2) · 432.050 CW · 432.200 USB |
| **PMR446** | 446.000 – 446.200 | RX | 446.00625 FM |
| **23cm** | 1240.000 – 1300.000 | RX | 1296.050 CW · 1269.000 USB · 1297.500 FM |

## 4. Available Operating Modes

- **Analog Voice / Carrier:** FM Wide/Narrow (`TX + RX`), AM with `8.33k` step (`RX Only`), SSB USB/LSB (`RX Only`), CW A1A (`TX + RX`).
- **Digital Voice (`TX + RX`):** DMR Tier II (AMBE, 2 timeslots, Standard/ETSI/M-SMS/D-SMS/H-SMS, Hotspot), D-STAR (AMBE, D-PRS, D-RATS), YSF/C4FM (AMBE, WIRES-X), M17 (Codec 2 3200, GNSS LSF), P25 Phase 1 and 2 (IMBE; trunking: grants, RFSS site, deny/queue, roaming), NXDN 48/96 (AMBE).
- **TETRA (`RX Only`):** reception only — network, country and operator (ITU-T E.212), per-network SCK decryption, roaming by location, and voice with ETSI's codebooks (EN 300 395-2) loaded by the web installer. **No TX, and it is a hardware limit, not a firmware one:** TETRA uses **π/4-DQPSK**, a *linear, non-constant-envelope* modulation (the amplitude varies). The `FD6818 / HR_C7000` can only produce *constant-envelope* FM and 4FSK (DMR); it has no I/Q modulator and no linear power amplifier, so it cannot generate the TETRA waveform (the same applies to DMO direct mode). RX works only because it demodulates the HR_C7000's **32 kHz wide discriminator tap** in software — receiving needs the signal, not a linear transmitter. TETRA TX would require different hardware (a transceiver with an I/Q modulator and a linear PA, e.g. an SDR).
- **Data & Image (`TX + RX`):** APRS (AFSK 1200/300, FSK 4800 G3RUH; AX.25, FX.25, IL2P; KISS TNC), SSTV (automatic VIS), SSDV (`RX`; `TX` of the stored image).
- **Paging, Marine, Emergency & Utilities:** POCSAG/FLEX/DAPNET, Marine DSC Ch 70 (`156.525 MHz`), Cospas-Sarsat 406 MHz (`406.031 MHz`), AIS / AIS-SART, **Contact QR (`MECARD:`)**, **ICE Card (`ICE on lock`)**, and **7-language UI** (`EN / ES / CA / PT / FR / IT / DE`).
