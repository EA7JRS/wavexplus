# Tabla de Frecuencias TX/RX y Modos Disponibles — Baofeng DM-32UV (WAVE-X+ 2.1.50)

## 1. Cobertura de Frecuencias por Hardware y Política IARU (`src/rf.c`)

| Rango de Frecuencia | Recepción (RX) | Transmisión (TX) | Modulación, límites de hardware y normativa aplicada |
|---|---|---|---|
| **16.000 – 108.000 MHz** | Sí (RX) | Bloqueada | Sin etapa PA TX por debajo de 136 MHz. FM (25/12,5 kHz), **SSB** (USB; rotulada LSB < 10 MHz), **CW** (nota 700 Hz) y broadcast FM (87.5–108 MHz con RDS). |
| **108.000 – 137.000 MHz** | Sí (Solo AM) | Bloqueada | Demodulación automática en **AM** para toda la banda aérea civil (`108–136.975 MHz`) y radiofaros VOR, con paso exacto **`8.33k`** (`25000 / 3 Hz`, 0 Hz de deriva). |
| **137.000 – 174.000 MHz** | Sí (RX) | TX según Región | **Hardware PA:** 136–174 MHz. **Política IARU:** R1 `144.0–146.0 MHz`; R2/R3 `144.0–148.0 MHz`. **VHF Marina (`156.000–162.025 MHz`):** Solo RX. Con *Settings > Zones & region > TX range > Wide* el PTT emite en `136–174 MHz`, salvo el canal LSD 70 (`156.525`) y AIS (`161.975`, `162.025`). |
| **174.000 – 400.000 MHz** | Sí (RX) | Bloqueada* | *Con compilación `-DWAVEX_TX220` habilita `222.0–225.0 MHz` (Región 2 IARU). |
| **400.000 – 470.000 MHz** | Sí (RX) | TX según Región | **Hardware PA:** 400–470 MHz. **Política IARU:** R1/R3 `430.0–440.0 MHz`; R2 `420.0–450.0 MHz`. **Bloqueo estricto TX:** `406.0–406.1 MHz` (Cospas-Sarsat). PMR446 (`446.0–446.2 MHz`): solo RX de serie. Con *TX range > Wide* el PTT emite en `420–470 MHz`. |
| **470.000 – 740.000 MHz** | Sí (RX) | Bloqueada | Recepción continua de serie sin transmisión. |
| **740.000 – 1300.000 MHz** | RX Wide Receive | Bloqueada | Requiere activar *Settings > Scan & more > Wide receive* (incluye banda 23 cm: `1240–1300 MHz`). `824–849` y `869–894 MHz` (telefonía móvil) no se reciben nunca. |

## 2. Anchos de Banda y Filtros FM (`src/rf.c`, registro `0x43`)

| Modo / Ajuste | Registro `0x43` | Filtro RF / Canal | Uso recomendado |
|---|---|---|---|
| **FM Wide (25 kHz)** | `0x4028` | 3,75 kHz RF / 25 kHz ch | Repetidores y símplex con desviación ±5 kHz (audio limpio sin recortes). |
| **FM Narrow (12,5 kHz)** | `0x2048` (B) / `0x3008` (A) | 2,5–3,0 kHz RF / 12,5 kHz ch | Canales estrechos (±2,5 kHz) y mayor rechazo de canal adyacente. |
| **FM Narrower (`SET_FMNRW`)** | `0x2058` (B) / `0x2018` (A) | 2,5 kHz RF / 6,25 kHz ch | Recepción selectiva en bandas muy congestionadas. |

## 3. Selector Rápido de Bandas (`BANDS`, `src/bands.inc`)

| Banda | Rango (MHz) | TX | Memorias Band Stacking iniciales |
|---|---|---|---|
| **17m HF** | 18.068 – 18.168 | RX | 18.080 CW · 18.130 USB |
| **15m HF** | 21.000 – 21.450 | RX | 21.050 CW · 21.200 USB |
| **12m HF** | 24.890 – 24.990 | RX | 24.900 CW · 24.940 USB |
| **11m CB** | 26.965 – 27.405 | RX | 27.005 CW · 27.385 USB · 27.185 FM |
| **10m HF** | 28.000 – 29.700 | RX | 28.050 CW · 28.500 USB · 29.600 FM |
| **8m** | 40.660 – 40.700 | RX | 40.675 CW · 40.680 USB |
| **6m** | 50.000 – 54.000 | RX | 50.090 CW · 50.150 USB · 51.510 FM |
| **4m** | 70.000 – 70.500 | RX | 70.050 CW · 70.200 USB · 70.450 FM |
| **Air AM** | 108.000 – 137.000 | RX | 121.500 AM (pasos `25k`, `12.5k`, `8.33k`) |
| **2m VHF** | 144.000 – 148.000 | **TX/RX** | 145.500 FM (146.520 R2) · 144.050 CW · 144.300 USB |
| **Marine** | 156.000 – 162.025 | RX | 156.800 FM (CH 16) + 57 canales ITU (`CH 01–28`, `60–88`) |
| **70cm UHF** | 420.000 – 450.000 | **TX/RX** | 433.500 FM (446.000 R2) · 432.050 CW · 432.200 USB |
| **PMR446** | 446.000 – 446.200 | RX | 446.00625 FM |
| **23cm** | 1240.000 – 1300.000 | RX | 1296.050 CW · 1269.000 USB · 1297.500 FM |

## 4. Modos de Operación Disponibles

- **Voz Analógica / Portadora:** FM Wide/Narrow (`TX + RX`), AM con paso `8.33k` (`Solo RX`), SSB USB/LSB (`Solo RX`), CW A1A (`TX + RX`).
- **Voz Digital (`TX + RX`):** DMR Tier II (AMBE, 2 slots, SMS Standard/ETSI/M-SMS/D-SMS/H-SMS, Hotspot), D-STAR (AMBE, D-PRS, D-RATS), YSF/C4FM (AMBE, WIRES-X), M17 (Codec 2 3200, GNSS LSF), P25 Phase 1 y 2 (IMBE; trunking: concesiones, sitio RFSS, denegación/cola, roaming), NXDN 48/96 (AMBE).
- **TETRA (`Solo RX`):** solo recepción — red, país y operador (UIT-T E.212), descifrado por red con la SCK, roaming por ubicación, y voz con las tablas de ETSI (EN 300 395-2) cargadas por el instalador web. **No hay TX, y es una limitación de hardware, no de firmware:** TETRA usa **π/4-DQPSK**, una modulación *lineal y de envolvente no constante* (la amplitud varía). El `FD6818 / HR_C7000` solo genera modulación de *envolvente constante* (FM y 4FSK, lo del DMR); no tiene modulador I/Q ni amplificador lineal, así que no puede producir la forma de onda de TETRA (tampoco en modo directo DMO). El RX funciona solo porque demodula por software la **copia ancha del discriminador a 32 kHz** del HR_C7000 — recibir necesita la señal, no un transmisor lineal. Para TX de TETRA haría falta otro hardware (un transceptor con modulador I/Q y PA lineal, p. ej. un SDR).
- **Datos e Imagen (`TX + RX`):** APRS (AFSK 1200/300, FSK 4800 G3RUH; AX.25, FX.25, IL2P; KISS TNC), SSTV (VIS automático), SSDV (`RX`; `TX` de la imagen guardada).
- **Paging, Marino, Emergencia y Utilidades:** POCSAG/FLEX/DAPNET, DSC Marino Ch 70 (`156.525 MHz`), Cospas-Sarsat 406 MHz (`406.031 MHz`), AIS / AIS-SART, **Contact QR (`MECARD:`)**, **ICE Card (`ICE on lock`)** e interfaz en **7 idiomas** (`EN / ES / CA / PT / FR / IT / DE`).
