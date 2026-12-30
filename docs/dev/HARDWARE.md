<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# WAVE-X+ (Baofeng DM-32UV) — chips y drivers

Referencia de desarrollo: qué circuitos integrados lleva la radio y qué
archivo del firmware maneja cada uno. Pensado para quien contribuya o
depure a bajo nivel. Las direcciones de registro salen de `src/hw.h`
(código propio); nada aquí reproduce documentación propietaria de los
fabricantes.

> Dos documentos de referencia **externos** se citan en el código pero
> no están en el repositorio (son medidas de banco de RadioFoundry para
> la familia DM-32, no nuestras): `docs/spec/modem-hrc7000.md` (tiempos
> del módem, citado por `src/phy.c`) y `docs/spec/dmr-trunking.md`
> (citado por `src/t3.c`). Si se consiguen con permiso, su sitio es
> `docs/spec/`.

---

## 1. Diagrama de bloques

```
                 +-------------------------------+
   SPI0  <-----> |  Flash SPI NOR 16 MB (XIP)    |   codeplug, calibración,
                 +-------------------------------+   bases de datos y ajustes
                               |  flash.c / xip.c
                 +-------------------------------+
   LCD i8080 <-- |        HR_C7000  (SoC)        | --> altavoz (FIFO audio)
   Teclado   --> |  núcleo C-SKY CK803S @84 MHz  | <-- micrófono (códec FM)
   LED       <-- |  + módem banda base DMR/4FSK  |
                 +-------------------------------+
                      |  bus 3 hilos (GPIO)  |  I2C (2 GPIO)
                 +----------------+   +--------------------+
                 |    FD6818       |   |     RDA5807        |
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

`src/hw.h` lo describe: *«HR_C7000 (C-SKY CK803S) register addresses and
board pins of the Baofeng DM-32UV»*.

- **Núcleo**: C-SKY CK803S (V2), bus APB a 84 MHz. `src/board.c` lee el
  ID del núcleo (`board_cpuid`, registro `cr<13,0>`) y sondea si trae las
  extensiones DSP/FPU (`cpuprobe.S`); se compila para `ck803s` liso.
- **Arranque y sistema**: `src/board.c` + `src/hw.h` — enganche de
  alimentación (power latch), *watchdog* (~4 s, `WDT 0x14010000`), mux de
  IO y pines, temporizadores DesignWare (`T1 0x14000000`, cuenta atrás a
  84 MHz para `delay_us`), caché (`CACHE_CR 0xE000F000`), puerto serie de
  depuración. Bloque de sistema (relojes, reset, PLL, mux) en `SYS
  0x11000000`.
- **XIP / acceso a la flash**: `src/xip.c` — todo lo que toca el
  controlador de flash corre desde RAM (`.ramfunc`), con interrupciones
  apagadas, porque durante una escritura la flash puede no ser legible.
- **Lado FM / modulación**: `src/c7000.c` — modulación de dos puntos
  (*two-point*, a través del FD6818), códec del micrófono, CTCSS/DCS
  transmitido y generador de tonos (1750 Hz, *roger beep*, AFSK).
- **Capa física de los modos digitales**: `src/phy.c` —
  `phy_tx_begin(tx_hz, power, dev_hz, idle, fuente, mic)` es la TX
  reutilizable (D-STAR, M17, P25, YSF, textos WaveX y SSTV/SSDV la usan);
  los tiempos de ranura (*slot boundary*, PHY_RDY) son las medidas de
  banco citadas en `docs/spec/modem-hrc7000.md`.
- **Audio al altavoz**: `src/voice.c` — FIFO de 32 muestras (64 bytes),
  empujada por una interrupción de 2 ms desde la cola de muestras cuando
  `AUDIO_CONTROL` lo permite.
- **DSP de recepción analógica**: `src/adsp.c` — el audio del FD6818
  entra por el HR_C7000 (ruta de los decodificadores, 8 kHz) y sale por
  el camino de voz digital; filtros de CW, *notch* y reducción de ruido.

## 3. FD6818 — transceptor RF principal

`src/rf.c` / `src/rf.h`: receptor FM VHF/UHF (y banda aérea AM).

- Bus de tres hilos sobre GPIO; configuración de RX, *squelch*, nivel de
  señal, lectura de ruido, RSSI, CTCSS y camino al altavoz. **Solo
  recepción** en este archivo: las selecciones de PA y el *drive* de PA
  quedan apagados aquí.
- Identificación: el registro 0 tras un reset da el *chip id* —
  `0x4819` = FD6818, `0x4829` = FD6818B (`rf.h`, campo `chip_id`); el
  campo `section` marca la sección RF enganchada (`A`/`B`/`-`).
- La **transmisión** FM la modula el HR_C7000 (`c7000.c`) a través de
  este chip (modulación de dos puntos).

## 4. RDA5807 — radio FM comercial

`src/bcast.c` + `src/rds.h` / `src/rds.c`: receptor de FM de radiodifusión.

- **Bus**: I2C *bit-bang* sobre dos GPIO (*open drain*, ~100 kHz).
  Escrituras en modo secuencial del chip (dirección `0x10`, registros 02,
  03… en orden).
- **RDS/RBDS**: `rds.c` arma el nombre de emisora, el *radio text* y el
  código PI a partir de los grupos tal como los da el registro `0x0B` del
  RDA5807.
- Extras (realce de graves, mono/estéreo forzado) tomados del firmware
  original (`bcast.c`, §*RDA5807 extras*). Suena por el mismo altavoz; el
  *Auto off* lo cuenta como actividad (incidencia #44).

## 5. Flash SPI NOR de 16 MB

`src/flash.c` (*«reads the 16 MB data flash on SPI0»*, solo lectura desde
el firmware salvo las zonas propias) + `src/xip.c` (ejecución en el
sitio). Guarda el *codeplug*, la calibración de fábrica, las bases de
datos y los ajustes. Mapa (de `src/flash.h`):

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
| `0xFC0000`–`0xFF0000` | — | repetidores del sitio web, `"WXRP"` | `vordb`/RPT |
| `0xFF0000`–`0xFFF000` | — | **zona propia de WAVE-X+**: ajustes del fork (`xplus.c`), *Inbox* (`inbox.c`), tarjeta QR/ICE (`card.c`), lista VOR (`vordb.c`) | fork |

> WAVE-X+ solo escribe en sus sectores y en los que WaveX ya usaba; nunca
> toca el *codeplug*, los contactos ni la calibración de fábrica.

## 6. Códec de voz AMBE+2 (software)

`src/codec.c` + `src/ambe.c`. **No hay chip de vocoder**: el códec AMBE+2
se ejecuta en el propio núcleo. El instalador recorta el códec del
firmware original del dueño (en su PC) y lo escribe en la ranura
(`0x030E8000`); WAVE-X+ lo corre desde RAM. **Ningún byte del códec forma
parte de WAVE-X+.**

- `ambe.c` adapta las tramas AMBE+2 como las lleva DMR (72 bits al aire,
  cuatro palabras de código entrelazadas) ↔ 49 bits de voz, con
  corrección de errores (y decisión blanda `ambe_soft_fix` para los
  receptores 4FSK: NXDN, dPMR).
- `codec.c` mide y puede ejecutar el códec donde yace en la flash
  (estudio de flash/RAM).

## 7. Pantalla, teclado, LED

- **LCD**: `src/lcd.c` — panel 240×320 tipo **ST7789**, RGB565, por el
  controlador i8080 del HR_C7000.
- **Teclado**: `src/keys.c` — matriz 5×4 cuyas filas son las líneas de
  datos del LCD (DB0–DB4), más SK1/SK2 (una columna baja sin fila
  activada) y el PTT.
- **LED**: `src/led.c` / `src/led.h` — patrones del LED superior.
- **Manipulador CW**: `src/cwkeyer.c` — entradas del manipulador.

## 8. Tabla rápida driver → chip → archivo

| Driver | Chip / bloque | Archivos |
|---|---|---|
| Arranque, relojes, mux, *watchdog*, timers | HR_C7000 (núcleo CK803S) | `board.c`, `hw.h`, `cpuprobe.S` |
| Ejecución en flash (XIP) | HR_C7000 + flash SPI | `xip.c` |
| Lectura de datos de la flash | Flash SPI NOR 16 MB | `flash.c`, `flash.h` |
| Modulación FM, mic, tonos, CTCSS/DCS TX | HR_C7000 (lado FM) + FD6818 | `c7000.c` |
| Capa física de modos digitales (TX) | HR_C7000 (módem) | `phy.c`, `phy.h` |
| Audio al altavoz (FIFO) | HR_C7000 | `voice.c` |
| DSP de RX analógica (CW/notch/NR) | HR_C7000 | `adsp.c` |
| Receptor FM/AM, *squelch*, RSSI, CTCSS | FD6818 | `rf.c`, `rf.h` |
| Radio FM comercial + RDS | RDA5807 | `bcast.c`, `rds.c` |
| Vocoder (software) | AMBE+2 (de firmware original) | `codec.c`, `ambe.c` |
| Pantalla | LCD ST7789 (i8080) | `lcd.c` |
| Teclado / PTT | matriz 5×4 | `keys.c` |
| LED | LED superior | `led.c` |
| Protocolo del instalador (USB serie) | — | `port.c`, `port.h` |

## 9. Referencias externas citadas por el código

- `docs/spec/modem-hrc7000.md` — tiempos del módem HR_C7000 (medidas de
  banco de RadioFoundry). Citado por `src/phy.c`. **No incluido** (no es
  documentación nuestra).
- `docs/spec/dmr-trunking.md` — citado por `src/t3.c`. **No incluido.**

Si se obtiene permiso para publicarlas, su carpeta es `docs/spec/`.
