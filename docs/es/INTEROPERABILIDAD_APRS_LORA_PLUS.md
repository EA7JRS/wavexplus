# Compatibilidad e Interoperabilidad: WAVE-X+ (Baofeng DM-32UV) ↔ APRS-LoRa-Plus (ESP32)

## 1. Arquitectura RF
- **Baofeng DM-32UV (WAVE-X+ 2.0.10):** transceptor FM/FDMA con chip RF `FD6818 / FD6818B` y módem banda base `HR_C7000` (hasta 4800 símbolos/s). Sin módem LoRa ni demodulador FSK a 9600 baudios.
- **APRS-LoRa-Plus (ESP32):** soporta placas con **Semtech SX1262 / SX1268 / SX127x** (LoRa + FSK hasta 9600 bd + modos de baliza) y placas FM **NiceRF SA868** como la **LilyGO T-TWR Plus** (AFSK 1200, FSK 9600, M17, FM voz, AIS RX y DAPNET RX).

## 2. Matriz de compatibilidad por modo

| Modo / Protocolo | Estado | Hardware compatible | Condiciones y notas de enlace |
|---|---|---|---|
| **APRS AFSK 1200** (Bell 202) | **TX ↔ RX directo** | DM-32UV ↔ LilyGO T-TWR Plus (SA868) | Enlace directo en 2 m (`144.800 MHz` R1 / `144.390 MHz` R2). Soporta **AX.25**, **FX.25** (16/32/64 B FEC) e **IL2P** en RX simultáneamente. |
| **APRS FSK G3RUH** (4800 vs 9600 bd) | **TX ↔ RX a 4800 bd** | DM-32UV ↔ Placas SX1262 / SX1268 / SX127x | El DM-32 opera a **4800 bit/s** (±1,2 kHz, BT 0,5). Bajar el perfil FSK de APRS-LoRa-Plus (9600 bd por defecto) a **4800 bd / ±1,2 kHz** en 70 cm. Compatible con AX.25, FX.25 e IL2P. |
| **APRS LoRa** (`433.775 MHz`) | **Sin RF directa** | Vía iGate / APRS-IS o puente | El DM-32 carece de módem LoRa. |
| **SSDV (Imágenes JPEG)** | **TX ↔ RX en FSK** | SX1262/68 (TX) ↔ DM-32UV (RX) | Configurar SSDV en APRS-LoRa-Plus en **FSK con Reed-Solomon** a **4800 bd (±1,2 kHz)** o **2400 bd**. SSDV sobre LoRa no es legible por el DM-32. |
| **M17 (4FSK 4800 sym/s)** | **Capa física común** | DM-32UV ↔ LilyGO T-TWR Plus (SA868) | 4FSK RRC α=0,5 sobre audio plano. DM-32 usa voz M17 (Codec 2) + GNSS en LSF; APRS-LoRa-Plus envía paquetes APRS sobre M17 (`0x02`) y lee GNSS del LSF. |
| **POCSAG / DAPNET** | **Solo RX (ambos)** | DM-32UV y SX1262/68 / SA868 | Ambos decodifican DAPNET a **1200 bd** (`439.9875 MHz` UHF; DM-32 también `144.8625 MHz` VHF, 512/1200/2400 bd y FLEX). |
| **CW / Morse (A1A)** | **TX ↔ RX directo** | DM-32UV ↔ SX1262/68 y T-TWR (SA868) | Portadora manipulada A1A (nota 700 Hz en DM-32). |
| **FM Voz Analógica** | **TX ↔ RX directo** | DM-32UV ↔ LilyGO T-TWR Plus (SA868) | FM 12,5 / 25 kHz con CTCSS/DCS. |
| **AIS / AIS-SART** | **Puente NMEA 0183** | T-TWR (SA868) / dAISy → DM-32UV | T-TWR emite `!AIVDM` por UART/USB; DM-32 lo procesa por cable con alarmas CPA/TCPA y SART/MOB. |
| **WSPR / FT8 / FT4 / FST4W / RTTY / LR-FHSS** | **Solo APRS-LoRa-Plus** | SX1262 / SX1268 (solo TX en tracker) | El DM-32 puede escuchar tonos en **SSB (RX)** hacia WSJT-X. |
| **DMR / P25 / NXDN / YSF / D-STAR / SSTV / 406 / DSC** | **Solo WAVE-X+ DM-32** | Baofeng DM-32UV | Modos propios del DM-32. |
