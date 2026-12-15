# WAVE-X+ para Baofeng DM-32UV (v2.0.1)

Firmware alternativo de código abierto (**GPL-3.0-or-later**) para el transceptor portátil **Baofeng DM-32UV** (arquitectura C-SKY CK803S, chip RF `FD6818 / FD6818B` y módem banda base `HR_C7000`), mantenido por **Manuel — EA7JRS**.

- **Instalador web (Chrome / Edge):** https://ea7jrs.github.io/wavexplus/
- **Descargas y binarios (Releases):** https://github.com/EA7JRS/wavexplus/releases
- **Integración continua:** compilación automática, pruebas de host (`make test`) y publicación del instalador web offline mediante GitHub Actions.

---

## Instalación rápida

1. Conecta el DM-32UV al PC con el cable de programación (conector K1).
2. Abre https://ea7jrs.github.io/wavexplus/ en **Google Chrome** o **Microsoft Edge** (Web Serial).
3. Pulsa **Connect**, selecciona el puerto serie y elige la imagen con cabecera `BFUV32-V2` (`wavexplus-dm32-*-baofeng.bin`) o utiliza el instalador offline (`wavexplus-dm32-*-installer.html`) disponible en cada *Release*.

> **Conservación del codeplug:** las actualizaciones están diseñadas para preservar los canales, zonas, contactos y migrar los ajustes internos automáticamente, aunque se recomienda hacer copia de seguridad previa antes de flashear.

---

## Características principales y modos de operación

### 1. Voz analógica y portadora
- **FM analógica (TX + RX):** ancho 25 kHz / 12,5 kHz, 50 tonos CTCSS, DCS normal/invertido, tono 1750 Hz, DTMF, MDC1200, buscador de tonos/códigos y DSP analógico en punto fijo.
- **AM y SSB (solo RX):** demodulación automática AM en banda aérea (`108–136 MHz`), USB/LSB en HF/VHF/UHF con pasos finos (`10 Hz / 100 Hz / 1 kHz`) y filtros de banda base ajustables (*SSB filter*, *AM filter*).
- **CW / Morse (TX + RX):** portadora manipulada A1A con nota lateral de 700 Hz, conformado coseno alzado de 5 ms, *semi break-in* de 0,8 s y decodificador Morse en recepción.

### 2. Modos digitales de voz (TX + RX)
- **DMR Tier II:** 2 slots TDMA, Color Code 0–15, *roaming* (con opción *Keep TG*), llamadas de grupo y privadas, LRRP GPS, modo Hotspot MMDVM y mensajería SMS ampliada:
  - Formatos compatibles en RX/TX: **Standard** (UTF-16LE UDP 5016), **ETSI** (UTF-16BE UDP 5016), **Motorola M-SMS** (TMS UDP 4007 con prefijo estándar `CR LF` `0D 00 0A 00`), **Baofeng D-SMS** (`DPF 3 / SAP 3`) y **Hytera/Baofeng H-SMS** (`DPF 13 / SAP 10` confirmado con bloques de 18 bytes y CRC-32 verificado).
  - Indicador diferenciado en la app **Text** para canal Privado frente a Talk Group.
- **D-STAR:** GMSK 4800 bit/s (AMBE), Viterbi blando en cabecera, datos lentos (D-PRS, GPS-A/NMEA, puerto serie D-RATS 115200 8N1) y enlazado a reflectores.
- **YSF / C4FM:** modos DN / VW, metadatos de indicativo/GPS y control de salas y reflectores **WIRES-X**.
- **M17:** 4FSK 4800 sym/s con **Codec 2 3200** en enteros, Viterbi blando, decodificación Chase en LICH y metadatos GNSS en trama LSF.
- **P25 Phase 1:** C4FM 4800 sym/s (IMBE), NAC, talkgroups, seguidor de sistemas *trunking* (registro de *grants* Phase 2) y reflectores P25.
- **NXDN 48 / 96:** 6,25 kHz (4800 bit/s) y 12,5 kHz (9600 bit/s), RAN y talkgroups.

### 3. APRS, datos e imagen
- **APRS VHF / UHF / HF (TX + RX):**
  - **AFSK 1200 bd** (Bell 202 en 2 m, triple *slicer* en RX), **AFSK 300 bd** (HF 1600/1800 Hz) y **FSK 4800 bd G3RUH** (±1,2 kHz, BT 0,5) para interoperabilidad directa en 70 cm con trackers **APRS-LoRa-Plus**.
  - Soporte simultáneo en RX y configurable en TX para **AX.25**, **FX.25** (FEC Reed-Solomon) e **IL2P**.
  - SmartBeacon, mensajería con ACK, digipeater, modo **KISS TNC** por cable y salida de waypoints `$GPWPL`.
- **SSTV (TX + RX):** recepción y emisión de imágenes SSTV analógicas con detección automática del código VIS.
- **SSDV (RX):** reconstrucción de imágenes JPEG recibidas en FSK con Reed-Solomon (4800 bd ±1,2 kHz o 2400 bd).

### 4. Emergencia, marítimo, paging y vigilancia silenciosa (VFO B)
- **Canales marinos ITU (`Marine CH`):** selector de los 57 canales VHF marinos (`CH 01–28` y `CH 60–88`, solo RX) con roles etiquetados (`Distress`, `DSC`, `Safety`, `Bridge`, `AIS-1/2`).
- **DSC Marino Canal 70 (solo RX):** `156.525 MHz` (ITU-R M.493, FSK 1200 bd), decodificación de llamadas de socorro, urgencia, seguridad y rutina, MMSI, coordenadas y salida NMEA `$CDDSC`.
- **Radiobalizas Cospas-Sarsat 406 MHz (solo RX):** `406.031 MHz` (1.ª generación T.001: EPIRB, ELT, PLB), corrección BCH-1/BCH-2, Hex ID, posición GNSS y alarma sonora.
- **POCSAG y FLEX / DAPNET (solo RX):** POCSAG 512 / 1200 / 2400 bd y FLEX 1600 bd, mensajes multibloque hasta 240 caracteres con *scroll*, corrección BCH(31,21) de 2 bits y filtro por prefijo RIC.
- **AIS / AIS-SART:** vigilancia en VFO B (`161.975 / 162.025 MHz`) y recepción de sentencias `!AIVDM` por puerto serie con cálculo de CPA/TCPA y alertas SART/MOB.
- **Dual Watch silencioso en VFO B:** mantiene el altavoz silenciado ante tramas de datos crudas en VFO B (`DSC 70`, `EPIRB 406`, `AIS/SART`, `POCSAG/DAPNET` o `APRS`) sin interrumpir el audio de VFO A, disparando alerta visual/sonora solo al decodificar un mensaje o baliza válida.

### 5. Cobertura de frecuencias, Band Stacking y política IARU
- **RX estándar:** `16.000 – 740.000 MHz` (incluye radiodifusión FM `87.5–108 MHz` con RDS y banda aérea AM `108–136 MHz`).
- **RX extendida (*Wide receive*):** hasta `1300.000 MHz` (incluye banda de 23 cm `1240–1300 MHz`, experimental).
- **TX por hardware y región IARU (`src/rf.c`):**
  - Hardware PA: `136–174 MHz` y `400–470 MHz` (`222–225 MHz` opcional con `-DWAVEX_TX220`).
  - Política IARU automática por GPS/zona horaria: R1 `144–146 / 430–440 MHz`, R2 `144–148 / 420–450 MHz`, R3 `144–148 / 430–440 MHz`.
  - Bloqueos estrictos de TX: `406.0–406.1 MHz` (socorro Cospas-Sarsat, bloqueo permanente), VHF marina (`156.000–162.025 MHz`) y PMR446 (`446.0–446.2 MHz`).
- **Selector `BANDS` (Band Stacking):** 14 bandas rápidas (`17m HF` hasta `23cm`) con hasta 3 memorias independientes de frecuencia, modo y banda lateral por banda.

### 6. Interfaz, navegación, satélites y temas solares
- **Temas de alto contraste y cambio solar automático (`src/gfx.c`, `src/ui.c`):**
  - Modos **Auto** (`Light` / `WaveX`) y **APRS+ auto** (`APRS+ light` / `APRS+ dark`) sincronizados con el amanecer y atardecer reales por elevación solar GPS (`> -0.833°`, respaldo `07:00–19:00`), con actualización inmediata al cambiar tema o fijar GPS e indicador `Auto: Day / Night`.
  - Barras de selección y anillos de icono de alto contraste en temas claros, oscuros y **Outdoor** (amarillo `#FFFF00` con texto negro).
  - Temas nocturnos tácticos de baja luminosidad (`Night red`, `APRS+ amber / red / green / blue`).
- **Ajuste directo de zona horaria UTC:** selección numérica directa de *offset* UTC (incluyendo fracciones de 30/45 min) manteniendo intacta la hora UTC interna para GPS y APRS.
- **Navegación GPS y Satélites:** brújula COG, navegación *GO TO* a waypoints (rumbo, distancia y llegada) y seguimiento de satélites con VFO A/B.
- **Puerto serie K1 (`115200 8N1`):** modos PC link, **Hotspot MMDVM**, **KISS TNC**, **CAT (Hamlib 2014)**, **NMEA out/in**, **D-RATS** y **Debug log**.

---

## Documentación técnica (Español / English)

| Documento | Español | English |
|---|---|---|
| **Interoperabilidad WAVE-X+ ↔ APRS-LoRa-Plus** | [Markdown](docs/es/INTEROPERABILIDAD_APRS_LORA_PLUS.md) · [PDF](docs/es/interoperabilidad_wavex_aprsloraplus_es.pdf) | [Markdown](docs/en/INTEROPERABILITY_APRS_LORA_PLUS.md) · [PDF](docs/en/interoperability_wavex_aprsloraplus_en.pdf) |
| **Tabla TX/RX de Frecuencias y Modos DM-32UV** | [Markdown](docs/es/TABLA_TXRX_MODOS_DM32.md) · [PDF](docs/es/tabla_txrx_modos_dm32_es.pdf) | [Markdown](docs/en/TXRX_FREQUENCIES_MODES_DM32.md) · [PDF](docs/en/txrx_frequencies_modes_dm32_en.pdf) |

---

## Compilación y pruebas locales

```bash
# Ejecutar la suite completa de pruebas en PC (116 pruebas)
make test

# Compilar firmware para DM-32UV (requiere toolchain csky-elf)
make TC="$HOME/tc/csky-elf/bin/csky-elf-"

# Generar el instalador web offline autocontenido
python3 tools/make_flasher.py "WAVE-X+ 2.0.1"
```

---

## Licencia

Distribuido bajo licencia **GNU General Public License v3.0 o posterior (`GPL-3.0-or-later`)**.
