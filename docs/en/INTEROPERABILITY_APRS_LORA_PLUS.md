# Interoperability Guide: WAVE-X+ (Baofeng DM-32UV) ↔ APRS-LoRa-Plus (ESP32)

## 1. RF Architecture
- **Baofeng DM-32UV (WAVE-X+ 2.0.10):** FM/FDMA handheld built on the `FD6818 / FD6818B` RF transceiver and `HR_C7000` baseband modem (up to 4800 symbols/s). No LoRa modem and no 9600-baud FSK path.
- **APRS-LoRa-Plus (ESP32):** supports **Semtech SX1262 / SX1268 / SX127x** boards (LoRa + FSK up to 9600 bps + beacon modes) and **NiceRF SA868** FM boards such as the **LilyGO T-TWR Plus** (AFSK 1200, FSK 9600, M17, FM voice, AIS RX, and DAPNET RX).

## 2. Mode Compatibility Matrix

| Mode / Protocol | Status | Compatible Hardware | Link Conditions & Notes |
|---|---|---|---|
| **APRS AFSK 1200** (Bell 202) | **Direct TX ↔ RX** | DM-32UV ↔ LilyGO T-TWR Plus (SA868) | Direct over-the-air link on 2 m (`144.800 MHz` R1 / `144.390 MHz` R2). Simultaneously decodes **AX.25**, **FX.25** (16/32/64 B FEC), and **IL2P** on RX. |
| **APRS FSK G3RUH** (4800 vs 9600 bps) | **TX ↔ RX at 4800 bps** | DM-32UV ↔ SX1262 / SX1268 / SX127x boards | DM-32 operates at **4800 bps** (±1.2 kHz dev, BT 0.5). Set the APRS-LoRa-Plus FSK profile (9600 bps default) to **4800 bps / ±1.2 kHz** on 70 cm. Works with AX.25, FX.25, and IL2P. |
| **APRS LoRa** (`433.775 MHz`) | **No Direct RF** | Via iGate / APRS-IS or bridge only | The DM-32 has no LoRa modem. |
| **SSDV (JPEG Images)** | **TX ↔ RX over FSK** | SX1262/68 (TX) ↔ DM-32UV (RX) | Set SSDV in APRS-LoRa-Plus to **FSK with Reed-Solomon** at **4800 bps (±1.2 kHz)** or **2400 bps**. SSDV over LoRa cannot be decoded by the DM-32. |
| **M17 (4FSK 4800 sym/s)** | **Shared PHY Layer** | DM-32UV ↔ LilyGO T-TWR Plus (SA868) | 4FSK RRC α=0.5 over flat audio. DM-32 uses M17 voice (Codec 2) + GNSS LSF; APRS-LoRa-Plus sends APRS packets over M17 (`0x02`) and extracts GNSS from voice LSF frames. |
| **POCSAG / DAPNET** | **RX Only (Both)** | DM-32UV & SX1262/68 / SA868 | Both decode DAPNET at **1200 bps** (`439.9875 MHz` UHF; DM-32 also supports `144.8625 MHz` VHF, 512/1200/2400 bps, and FLEX). |
| **CW / Morse (A1A)** | **Direct TX ↔ RX** | DM-32UV ↔ SX1262/68 & T-TWR (SA868) | Keyed A1A carrier (700 Hz sidetone on DM-32). |
| **Analog FM Voice** | **Direct TX ↔ RX** | DM-32UV ↔ LilyGO T-TWR Plus (SA868) | 12.5 / 25 kHz FM with CTCSS/DCS. |
| **AIS / AIS-SART** | **NMEA 0183 Bridge** | T-TWR (SA868) / dAISy → DM-32UV | T-TWR outputs `!AIVDM` via UART/USB; DM-32 parses it over serial with CPA/TCPA and SART/MOB alarms. |
| **WSPR / FT8 / FT4 / FST4W / RTTY / LR-FHSS** | **APRS-LoRa-Plus Only** | SX1262 / SX1268 (beacon TX only) | DM-32 can monitor tones in **SSB (RX)** fed to WSJT-X. |
| **DMR / P25 / NXDN / YSF / D-STAR / SSTV / 406 / DSC** | **WAVE-X+ DM-32 Only** | Baofeng DM-32UV | Exclusive to the DM-32. |
