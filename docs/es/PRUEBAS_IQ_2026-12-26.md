# WAVE-X+: pruebas de emisión con grabaciones I/Q (26 de diciembre de 2026)

*Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[English](../en/IQ_TESTS_2026-12-26.md) · [Índice](../README.md)

> **Informe fechado.** Medidas del **26 de diciembre de 2026** sobre los firmwares de prueba 2.1.27–2.1.29. No se actualiza a versiones posteriores: documenta ese día y esos builds. El registro de cambios al día está en [RELEASE_NOTES](../RELEASE_NOTES.md).

Lo que la Baofeng DM-32UV **emite** con WAVE-X+, medido por EA7JRS con un receptor de referencia el 26 de diciembre de 2026. Estas pruebas llevaron a las versiones 2.1.28 (flash rápida, CW limpio, APRS 1200 por el camino de sonido) y 2.1.29 (APRS al ancho del VFO).

## 1. Método

| | |
|---|---|
| Receptor | SDRplay RSPdx-R2 con SDRconnect, grabación I/Q en WAV (62,5 kS/s, 125 kS/s o 1 MS/s; 16 bits) |
| Referencia de frecuencia | GPSDO Leo Bodnar LBE-1420 en la entrada de reloj del RSPdx-R2 |
| Radio | Baofeng DM-32UV, *Freq trim* −0,2 ppm (la radio iba +0,2 ppm), antena de goma y el SDR cerca (sin cable) |
| Firmwares | oficial WAVE-X+ 2.1.27 y versiones de prueba `2.1.27-F4B` a `F4L` y `2.1.28-W1` a `W7` |
| Análisis | discriminador FM digital sobre la I/Q (filtro de 8 kHz), estadística por emisión: desviación de pico al 99 %, ancho de banda que contiene el 99 % de la potencia, armónicos y bandas laterales en dBc; decodificación de las tramas APRS con el demodulador de la propia radio (`src/afsk.c`, en el simulador) y con uno independiente |

Ojo: el nivel en el SDR no está calibrado, así que no se mide potencia de salida, solo frecuencia, desviación y espectro. Lo que la radio **recibe** (sensibilidad) no se ha medido aún: ver [Sensibilidad](SENSIBILIDAD.md).

## 2. Flash de programa rápida (2.1.28)

Medido en la radio con *Tools > Radio check > OK* (*Codec test*), en milisegundos por trama de voz de 20 ms (media / máximo):

| Dónde corre el códec | Decodificar | Codificar |
|---|---|---|
| RAM | 3,8 / 4,2 | 13,2 / 13,7 |
| Flash, modo lento del cargador (1 bit, reloj ÷4) | 12,9 / 14,0 | 74,3 / 75,3 |
| Flash, modo rápido (4 bits) | 4,3 / 4,6 | 20,0 / 20,4 |

Codificar desde la flash lenta (74 ms por trama de 20) no cabe en tiempo real; desde la rápida, sí. DMR y M17 salen igual con la flash lenta (encendiendo con SK2) y con la rápida.

## 3. CW: la portadora limpia (2.1.28)

Bandas laterales del tono local (pitch 750 Hz y luego 500 Hz) respecto a la portadora:

| Firmware | ±pitch | ±3·pitch y otros |
|---|---|---|
| Oficial 2.1.27 | −20 a −24 dBc | −22 dBc |
| `F4D` (desviación y PTT del módem a cero) | −35 dBc | −43 / −49 dBc |
| `F4E` (y amplitudes de modulación a cero) = 2.1.28 | −40 a −45 dBc | −47 a −51 dBc (ruido propio de la radio) |

Quedan dos espurias a −259 y +374 Hz (−35 / −38 dBc) que son de la radio y no cambian con el firmware. La portadora quedó a −3 Hz en 144,025 MHz con *Freq trim* a −0,2 ppm.

## 4. APRS AFSK 1200

### 4.1 Antes: el generador de tonos del módem

Con la 2.1.27 las balizas salían con **0,8 a 1,35 kHz** de desviación de pico, distinta de una baliza a otra: el campo de desviación del generador de tonos del HR_C7000 no da más (~1,5 kHz como máximo).

### 4.2 Por el camino de sonido (2.1.28)

Los tonos se generan como sonido a 8 kHz y van al modulador por el camino de reproducción del HR_C7000, con el micrófono silenciado. Nivel de los tonos frente a desviación de pico (99 %), en **FM ancha**:

| Nivel | Pico | Nota |
|---|---|---|
| 12 / 24 / 40 | 0,79 / 1,63 / 2,76 kHz | |
| 44 | 3,5 kHz | |
| 37 | 3,13–3,21 kHz | |
| **35** | **2,82–2,89 kHz** | elegido para ancho |
| 300–600 | 4,53 kHz | recortado por el limitador de la radio |

Tercer armónico −67 dBc. 6 de 6 tramas decodificadas en AX.25, FX.25 e IL2P.

### 4.3 FM estrecha (2.1.29)

En estrecho la radio da la mitad de desviación por nivel y su limitador se queda cerca de 2,2 kHz:

| Prueba | Ajuste | Pico (99 %) | Tramas |
|---|---|---|---|
| W1 | nivel 26 / 30 / 34 | 1,09 / 1,27 / 1,45 kHz | 6 de 6 |
| W2 | nivel 48 / 56 / 64 | 2,02 / 2,17 / 2,21 kHz (3.er armónico −68 dBc con 48, −59 con 64) | 8 de 8 |
| W3 | nivel 48 | **1,97 kHz**, banda 5,6 kHz | 6 de 6 |
| W4 | nivel 48 y registro de desviación 115 / 125 / 135 % | 3,5 / 5,0 / 7,0 kHz | |
| W5 | ídem 103 / 106 / 109 % | 2,24 / 2,53 / 2,82 kHz | 8 de 8 |
| W6 | ídem 106 % fijo | 2,12 kHz | 12 de 12 |
| W7 | nivel 48 (versión final) | **1,65 kHz**, banda 4,8 kHz, 3.er armónico −64 a −67 dBc | 6 de 6 |

El registro de desviación del FD6818 subía el pico por encima del limitador, pero **no repite** (106 % dio 2,53 kHz en W5 y 2,12 kHz en W6, misma radio y mismas condiciones) y es muy brusco (+15 % → de 2,0 a 3,5 kHz): se descartó. Con el mismo nivel 48 el estrecho también varía de una prueba a otra (W3 1,97, W7 1,65 kHz) por una causa aún no hallada; todas las tramas se decodifican.

La RSGB pide 2,5 kHz de pico en 144,800 (canal de 12,5 kHz en la Región 1 de la IARU); WAVE-X+ queda algo por debajo y sin ensanchar el canal. La desviación no cambia la potencia emitida ni da más alcance: unos 2 dB más de audio en el receptor, que los decodificadores AFSK no necesitan.

### 4.4 Equilibrio de tonos

El tono de 2200 Hz sale unos 2 dB más fuerte que el de 1200 Hz en todas las tramas: es la cadena de audio de la radio (preénfasis). No merece compensarlo.

### 4.5 Recepción en estrecho

Con la 2.1.28-W7, la app APRS en estrecho no deja entrar ruido con el silenciador del VFO y sigue recibiendo las balizas de otras estaciones (EA7JRS).

## 5. Modos digitales y analógicos

Grabaciones de la 2.1.27-F4D, de la flash lenta y de la oficial 2.1.27, todas con el mismo resultado:

| Modo | Lo medido |
|---|---|
| FM estrecha (voz) | correcta |
| DMR | ráfagas de 30 / 60 ms, sincronía MS presente |
| D-STAR | GMSK de 2 niveles, ±1,3 kHz |
| C4FM (YSF) | sincronía YSF presente; niveles exteriores ~2,2–2,4 kHz (Yaesu ~2,7) |
| P25 fase 1 | sincronía presente |
| NXDN 4800 / 9600 | 2400 / 4800 símbolos/s correctos |
| M17 | sincronía presente (también con CAN 0) |
| APRS FSK 4800 (G3RUH) | decodificado con un decodificador independiente |

## 6. Pendiente

- Medir la potencia con un vatímetro (el nivel de ~0,5 W sigue estimado).
- Hallar por qué la desviación en estrecho varía entre pruebas.
- Medir la **recepción** (sensibilidad por modo): método en [Sensibilidad](SENSIBILIDAD.md).
