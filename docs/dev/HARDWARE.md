<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# WAVE-X+ (Baofeng DM-32UV) — chips y drivers

Referencia de desarrollo: qué circuitos integrados lleva la radio y qué
archivo del firmware maneja cada uno. Pensado para quien contribuya o
depure a bajo nivel. Las direcciones de registro salen de `src/hw.h`
(código propio); los números de parte y specs de los datasheets de los
fabricantes (ver §10). Nada aquí reproduce documentación propietaria.

> Dos documentos de referencia del módem y del *trunking* están ahora en
> [`docs/spec/`](../spec/), resumidos de **RadioFoundry** (MIT): el
> firmware los cita en `src/phy.c` (`docs/spec/modem-hrc7000.md`) y
> `src/t3.c` (`docs/spec/dmr-trunking.md`).

---

## 1. Diagrama de bloques

```
                 +-------------------------------+
   SPI0  <-----> |  Flash SPI NOR (XIP)          |   codeplug, calibración,
                 +-------------------------------+   bases de datos y ajustes
                               |  flash.c / xip.c
                 +-------------------------------+
   LCD i8080 <-- |        HR_C7000  (SoC)        | --> altavoz (FIFO audio)
   Teclado   --> |  núcleo C-SKY CK803S @84 MHz  | <-- micrófono (códec FM)
   LED       <-- |  + módem banda base DMR/4FSK  |
                 +-------------------------------+
                      |  bus 3 hilos (GPIO)  |  I2C (2 GPIO)
                 +----------------+   +--------------------+
                 |    FD6818       |   |    RDA5807P        |
                 |  transceptor    |   |  FM comercial RX   |
                 |  VHF/UHF FM     |   |  (RDS/RBDS)        |
                 +----------------+   +--------------------+
```

El **HR_C7000** es a la vez el microcontrolador de aplicación (núcleo
C-SKY CK803S, que ejecuta el firmware por XIP desde la flash) y el módem
de banda base de los modos digitales. El códec de voz **AMBE+2** no es un
chip: va en software, tomado del firmware original (ver §6).

---

## 2. HR_C7000 — SoC (núcleo + módem)

`src/hw.h`: *«HR_C7000 (C-SKY CK803S) register addresses and board pins of
the Baofeng DM-32UV»*. Sin datasheet público; los tiempos y el mapa de
registros están resumidos en [`docs/spec/modem-hrc7000.md`](../spec/modem-hrc7000.md)
(de RadioFoundry, MIT).

- **Núcleo**: C-SKY CK803S (V2), bus APB a 84 MHz. `src/board.c` lee el ID
  del núcleo (`board_cpuid`, registro `cr<13,0>`) y sondea las extensiones
  DSP/FPU (`cpuprobe.S`); se compila para `ck803s` liso.
- **Mapa de registros** (de `hw.h` y de la spec): bloque de sistema
  (relojes, reset, PLL, mux de IO) en `SYS 0x11000000`; RAM de TX
  `0x16000000` y de RX `0x160004B0` (1200 bytes cada una); FIFO de audio
  y registros del códec sobre `0x16000980`; PCM de micrófono `0x18000000`
  y de altavoz `0x180000A0`.
- **Arranque y sistema**: `src/board.c` + `src/hw.h` — enganche de
  alimentación, *watchdog* (~4 s, `WDT 0x14010000`), mux de IO y pines,
  temporizadores DesignWare (`T1 0x14000000`, 84 MHz, `delay_us`), caché
  (`CACHE_CR 0xE000F000`), serie de depuración.
- **XIP / flash**: `src/xip.c` — todo lo que toca el controlador de flash
  corre desde RAM (`.ramfunc`), con interrupciones apagadas.
- **Lado FM / modulación**: `src/c7000.c` — modulación de dos puntos (a
  través del FD6818), códec del micrófono, CTCSS/DCS TX y tonos (1750 Hz,
  *roger beep*, AFSK).
- **Capa física digital**: `src/phy.c` — `phy_tx_begin(...)`, TX
  reutilizable (D-STAR, M17, P25, YSF, textos WaveX, SSTV/SSDV). 4FSK a
  **4800 baudios**, muestreo interno 38,4 kHz, ranuras de 30 ms, símbolos
  externos a ±1944 Hz; la frontera de ranura es la primera de PHY_RDY /
  TX / RX de la ranura (ver la spec).
- **Audio al altavoz**: `src/voice.c` — FIFO de 32 muestras empujada por
  una interrupción de 2 ms.
- **DSP de RX analógica**: `src/adsp.c` — filtros de CW, *notch* y
  reducción de ruido sobre el audio que entra por el HR_C7000.

## 3. FD6818 — transceptor RF principal

`src/rf.c` / `src/rf.h`. Datasheet: **FD6818 Programming Guide REV.1.0.0**
(ver §10; marcado **CONFIDENTIAL**).

- Receptor FM VHF/UHF y banda aérea AM; bus de tres hilos sobre GPIO;
  configuración de RX, *squelch*, RSSI, lectura de ruido, SNR, CTCSS y
  camino al altavoz. **Solo recepción** en este archivo (PA apagado).
- Identificación: el registro 0 tras un reset da el *chip id* — `0x4819`
  = FD6818, `0x4829` = FD6818B (`rf.h`, `chip_id`); `section` marca la
  sección RF enganchada (`A`/`B`/`-`).
- Modos del chip (del índice del datasheet): voz, SCRAMBLE, DTMF,
  SELCALL, 1050 Hz, FSK, DISC *baseband* y BYPASS (para DMR/dPMR), VCO,
  sub-audio (CTCSS/DCS), VOX/TOT, SQ con RSSI/NOISE/SNR, SOFT MUTE.
- La **transmisión** FM la modula el HR_C7000 (`c7000.c`) a través de
  este chip (modulación de dos puntos).

## 4. RDA5807P — radio FM comercial

`src/bcast.c` + `src/rds.c`. Datasheet: **RDA5807P** (I-Biznes/RDA, §10).

- Receptor FM estéreo **76–108 MHz**, *low-IF* digital, AGC, cristal de
  32,768 kHz, de-énfasis 50/75 µs, RSSI, alimentación 2,7–5,5 V, I2C.
- **Bus**: I2C *bit-bang* sobre dos GPIO (*open drain*, ~100 kHz),
  escritura secuencial (dirección `0x10`, registros 02, 03…).
- **RDS/RBDS**: `rds.c` arma nombre de emisora, *radio text* y código PI
  del registro `0x0B`. Extras (graves, mono/estéreo) del firmware
  original (incidencia #44: el *Auto off* lo cuenta como actividad).

## 5. Flash SPI NOR

`src/flash.c` + `src/xip.c`. Guarda el *codeplug*, la calibración de
fábrica, las bases de datos y los ajustes. SPI0, modo 0/3.

> **Capacidad — a confirmar.** El comentario de `flash.c` dice «16 MB» y
> el mapa de abajo llega a `0xFFF000` (~16 MB, 128 Mbit). El datasheet
> subido, **SST25VF016B**, es de **16 Mbit = 2 MB**, que **no** cubre ese
> mapa. O la pieza principal es de 128 Mbit (y el SST25VF016B es
> secundario o el datasheet equivocado), o hay dos memorias. Conviene
> leer el marcado del chip en la placa para fijarlo. (SST25VF016B: SPI
> modo 0/3, hasta 80 MHz, sectores de 4 KB y bloques de 32/64 KB, borrado
> de chip 35 ms, de sector 18 ms, *byte-program* 7 µs.)

Mapa (de `src/flash.h`):

| Dirección | Tamaño | Contenido | Driver |
|---|---|---|---|
| `0x030E8000` | — | ranura del códec AMBE+2 (del firmware original) | `codec.c` |
| `0x71E000` / `0x71F000` | 2×4 KB | ajustes WaveX (se turnan) | — |
| `0x750000`–`0x770000` | 32 sect. | imágenes de símbolos APRS (`symdb.c`) | APRS+ |
| `0x770000`–`0x79A000` | 40 sect. | foto a enviar por SSTV, `"WXTX"` | `sstvtx.c` |
| `0x800000`–`0xF68000` | — | base de datos de IDs DMR (24 B/registro) | `iddb` |
| `0xF68000`–`0xF78000` | 16 sect. | nombres de *talkgroups* (`tgdb.c`) | APRS+ |
| `0xF78000`–`0xF80000` | 8 sect. | *track* GPS (anillo de 12 B/punto) | — |
| `0xF80000`–`0xFB0000` | — | canales y zonas | `chans.c` |
| `0xFB0000` | 1 sect. | satélites del sitio web, `"WXTL"` | `sats.c` |
| `0xFB1000`–`0xFB8000` | 7 sect. | última imagen SSDV (112 paquetes) | `ssdv.c` / `ssdvtx.c` |
| `0xFB8000`–`0xFBB000` | 2+2 sect. | ajustes y mensajes APRS | `aprs.c` |
| `0xFBC000` / `0xFBD000` | 1+1 sect. | contactos y *waypoints* de WaveX 1.7 | compatibilidad |
| `0xFC0000`–`0xFF0000` | — | repetidores del sitio web, `"WXRP"` | RPT |
| `0xFF0000`–`0xFFF000` | — | **zona propia de WAVE-X+**: ajustes del fork (`xplus.c`), *Inbox* (`inbox.c`), tarjeta QR/ICE (`card.c`), lista VOR (`vordb.c`) | fork |

> WAVE-X+ solo escribe en sus sectores y en los que WaveX ya usaba; nunca
> toca el *codeplug*, los contactos ni la calibración de fábrica.

## 6. Códec de voz AMBE+2 (software)

`src/codec.c` + `src/ambe.c`. **No hay chip de vocoder**: el AMBE+2 se
ejecuta en el propio núcleo. El instalador recorta el códec del firmware
original del dueño (en su PC) y lo escribe en la ranura (`0x030E8000`);
WAVE-X+ lo corre desde RAM. **Ningún byte del códec forma parte de
WAVE-X+.** Referencia: *The AMBE+2™ version 1.6 Vocoder* (EF Johnson /
DVSI; vocoder patentado — ver §10).

- `ambe.c`: tramas AMBE+2 de DMR (72 bits al aire, cuatro palabras de
  código entrelazadas) ↔ 49 bits de voz, con corrección de errores y
  decisión blanda (`ambe_soft_fix`) para los receptores 4FSK (NXDN, dPMR).
- `codec.c`: mide y puede ejecutar el códec donde yace en la flash.

## 7. Pantalla, teclado, LED

- **LCD**: `src/lcd.c` — panel 240×320 **ST7789VW** (Sitronix), RGB565,
  por el controlador i8080 del HR_C7000. Datasheet §10.
- **Teclado**: `src/keys.c` — matriz 5×4 cuyas filas son las líneas de
  datos del LCD (DB0–DB4), más SK1/SK2 y el PTT.
- **LED**: `src/led.c` / `led.h` — patrones del LED superior.
- **Manipulador CW**: `src/cwkeyer.c`.

## 8. Tabla rápida driver → chip → archivo

| Driver | Chip / bloque | Archivos |
|---|---|---|
| Arranque, relojes, mux, *watchdog*, timers | HR_C7000 (CK803S) | `board.c`, `hw.h`, `cpuprobe.S` |
| Ejecución en flash (XIP) | HR_C7000 + flash SPI | `xip.c` |
| Lectura de la flash | Flash SPI NOR | `flash.c`, `flash.h` |
| Modulación FM, mic, tonos, CTCSS/DCS TX | HR_C7000 + FD6818 | `c7000.c` |
| Capa física de modos digitales (TX) | HR_C7000 (módem) | `phy.c`, `phy.h` |
| Audio al altavoz (FIFO) | HR_C7000 | `voice.c` |
| DSP de RX analógica | HR_C7000 | `adsp.c` |
| Receptor FM/AM, *squelch*, RSSI, CTCSS | FD6818 | `rf.c`, `rf.h` |
| Radio FM comercial + RDS | RDA5807P | `bcast.c`, `rds.c` |
| Vocoder (software) | AMBE+2 v1.6 | `codec.c`, `ambe.c` |
| Pantalla | ST7789VW (i8080) | `lcd.c` |
| Teclado / PTT | matriz 5×4 | `keys.c` |
| LED | LED superior | `led.c` |
| Protocolo del instalador (USB serie) | — | `port.c`, `port.h` |

## 9. Referencias del módem y el *trunking* (en el repo)

Resumidas de RadioFoundry (**MIT**, compatible con GPL-3), ahora en
[`docs/spec/`](../spec/):

- [`modem-hrc7000.md`](../spec/modem-hrc7000.md) — tiempos y registros del
  módem HR_C7000. Citado por `src/phy.c`.
- [`dmr-trunking.md`](../spec/dmr-trunking.md) — DMR Tier III (ETSI TS 102
  361-4). Citado por `src/t3.c`.

## 10. Datasheets de los fabricantes (NO en el repo)

Los datasheets de los chips son **de terceros y con derechos reservados**;
no se redistribuyen con el firmware. Se usan solo como referencia de los
datos de arriba. Guárdalos fuera del repositorio público:

| Chip | Documento | Nota de licencia |
|---|---|---|
| FD6818 | *FD6818 Programming Guide* REV.1.0.0 | **CONFIDENTIAL** — no publicar |
| RDA5807P | *RDA5807P Single-Chip FM Receiver* | © RDA / I-Biznes |
| SST25VF016B | *16 Mbit SPI Serial Flash* (Microchip/SST, S71271) | © Microchip |
| ST7789VW | *ST7789VW Datasheet* v1.0 (Sitronix) | © Sitronix, all rights reserved |
| AMBE+2 | *The AMBE+2™ v1.6 Vocoder* (EF Johnson / DVSI) | © EFJ; vocoder patentado |
| HR_C7000 | — (sin datasheet público) | ver `docs/spec/modem-hrc7000.md` |

## 11. Notas de investigación (2.1.38)

Dos mejoras que sugerían los datasheets se estudiaron y **no** se hicieron:

- **Anti-tearing del LCD por la línea TE del ST7789**: `lcd.c` ya activa la
  salida TE del panel (`0x35`), pero `hw.h` **no** define ningún pin TE/FMARK
  y el bus es i8080 con las líneas de datos compartidas con el teclado; ningún
  GPIO lee la señal TE. Sincronizar las escrituras con el V-blank **no es
  posible** sin cambiar el hardware. (El quad-SPI de la flash ya está activado,
  así que por ahí tampoco hay margen.)
- **Ajuste de modulación/micro del FD6818**: la desviación de FM (`dev_sh`,
  `dev_lvl`) es un **límite regulatorio calibrado en fábrica** (máscaras de
  12,5/25 kHz), y además la TX va por la **modulación de dos puntos del
  HR_C7000** (`c7000.c`), no por el micro del FD6818. Tocar esos registros
  arriesga salir de máscara o romper la calibración sin ganancia real, así que
  se deja intacto. Lo que el firmware ya aprovecha del FD6818: *soft mute* por
  SNR, *scrambler*, SNR, squelch con RSSI+ruido, CTCSS/DCS, VOX, AM aérea.

Sí se implementó el **SELCALL de 5 tonos** (que el FD6818 también soporta por
hardware), pero en **software** (`selcall.c`) como el resto de la señalización:
tonos por el HR_C7000 y decodificación Goertzel sobre el audio plano.
