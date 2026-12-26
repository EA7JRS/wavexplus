# WAVE-X+: sensibilidad en recepción frente a otros firmwares

*Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[English](../en/SENSITIVITY.md) · [Índice](../README.md)

> **Estado (2.1.29): estimación, sin medir en la radio.** Nadie ha medido todavía la sensibilidad de la DM-32UV con WAVE-X+ ni con otro firmware, y no hay cifras publicadas por modo. Lo que sigue es (1) lo que se puede razonar de cómo está hecha la radio, (2) lo que miden las pruebas del simulador de WAVE-X+ con ruido blanco y (3) un método para medirlo en la radio. Cuando haya medidas, sustituirán a la estimación.

## 1. Qué fija el hardware y qué cambia el firmware

Los tres firmwares de la DM-32UV corren en la **misma radio**: el mismo amplificador de entrada, el mismo chip de RF (FD6818 / FD6818B) y el mismo módem (HR_C7000). El firmware **no cambia el ruido del receptor**, así que no puede cambiar la sensibilidad analógica más allá de los filtros que elige. Lo que sí cambia es cómo se decodifica una señal digital débil: con el mismo ruido, un decodificador mejor saca tramas o voz unos dB más abajo.

Dato del fabricante para el firmware original: **0,22 µV** (≈ −120 dBm) tanto para 12 dB SINAD en analógico como para BER 5 % en digital (hoja de características de Baofeng, tal como la publica un distribuidor). No consta si es en VHF o en UHF ni con qué ancho.

## 2. Comparativa por modo

Firmwares: **Baofeng** (original), **WaveX 1.5** (el de uv32-wavex, del que deriva WAVE-X+) y **WAVE-X+ 2.1.29**. C/N = relación portadora/ruido en el ancho del canal, en la simulación (`make test`).

| Modo | Baofeng original | WaveX 1.5 | WAVE-X+ 2.1.29 | Fuente de la cifra |
|---|---|---|---|---|
| FM (voz) | 0,22 µV, 12 dB SINAD (fabricante) | igual: mismo receptor | igual; filtro *FM narrow* de 6,25 kHz opcional (algo más de selectividad con canales llenos) | razonamiento |
| AM banda aérea | lo fija el receptor | lo fija el receptor | filtros 1,7 / 2,5 / 3,0 kHz o *Auto*, experimental | razonamiento |
| DMR | lo decodifica el HR_C7000 | ídem (capa 2 del HR_C7000) | ídem | razonamiento: mismo chip, misma sensibilidad |
| D-STAR | no lo recibe | sincronía con su polaridad (PR #102 enviado a WaveX) | **C/N 7 dB: 98 % de tramas de voz** (63 % antes); 5 dB: 79 % (36 % antes); cabecera desde la primera trama | `tests/dstar_air_test.c` |
| C4FM (YSF) | no lo recibe | decisión dura | C/N 5 dB: FICH **80 %** (69 % duro), voz 76 % (72 % duro) | `tests/dig_air_test.c` |
| P25 fase 1 | no lo recibe | decisión blanda (ya en WaveX 1.5) | igual que WaveX 1.5: C/N 9 dB 93 % (79 % duro), 8 dB 80 % (57 % duro) | `tests/p25_air_test.c` |
| NXDN 4800 | no lo recibe | decisión dura | C/N 6 dB ≥ 75 % de tramas; voz a 5 dB 88 % (85 % duro) | `tests/dig_air_test.c` |
| NXDN 9600 | no lo recibe | sin filtro propio | C/N 4 dB ≥ 55 % (28 % antes, con su filtro RRC de 0,2) | `tests/dig_air_test.c` |
| M17 | no lo recibe | decisión dura | C/N 3 dB ≥ 70 % de tramas; 4 dB 90 %; 6 dB 98,5 % | `tests/dig_air_test.c` |
| APRS AFSK 1200 | no consta que lo reciba en analógico | demodulador simple | 3 decisores en paralelo y 1-2 bits corregidos: pista 2 del CD WA8LMF **946** tramas (520 antes; Dire Wolf 927 en la misma prueba); con ruido 0,5 / 0,6: 37 / 25 de 40 (27 / 11 sin corregir bits) | `tests/aprs_test.c`, FUNCIONES 1.1 y 5.2.3 |
| APRS FSK 4800 | no | no | sí (trackers APRS LoRa+), AX.25, FX.25 e IL2P | — |
| TETRA (π/4-DQPSK, 18 000 símbolos/s) | no | no | en desarrollo (2.1.29-T*: recepción por la toma ancha de 32 kHz, núcleo de M17Forge). Norma para un terminal: **−112 dBm estática, −103 dBm dinámica** (TU50, MER 8 % en SCH/F) | ETSI EN 300 394-1 V3.2.0, tablas 7.16 y A.2 |

Lectura rápida: en **FM y DMR** los tres firmwares deberían oír igual, porque lo hace el hardware. En los **modos digitales que decodifica el procesador** (D-STAR, C4FM, NXDN, M17, APRS) WAVE-X+ saca la señal entre **1 y 3 dB más abajo** que una decisión dura con el mismo ruido, según la simulación; eso son, a grandes rasgos, un 10-40 % más de distancia en visión directa. P25 queda igual que en WaveX 1.5. El firmware original de Baofeng no recibe esos modos.

Cautelas: la simulación usa ruido blanco y los filtros de la radio modelados, no el receptor real; no incluye desvanecimientos salvo en P25; los porcentajes de «antes» son de WaveX en el momento de cada cambio, y algunas mejoras se enviaron a WaveX (si las aceptó, WaveX tendrá la misma cifra).

## 3. Cómo medirla en la radio

### 3.1 Equipo

- Una fuente de señal con nivel conocido: generador de RF con modulación, o un segundo transmisor a **baja potencia** a través de un **atenuador de paso** (al menos 120 dB en total, con carga ficticia; nunca a antena).
- Un divisor o atenuador fijo para no saturar, y cable apantallado (la DM-32UV con su antena quitada, adaptador SMA).
- Para los modos digitales, un transmisor que los emita (otra DM-32UV, un MMDVM, un SDR que transmita o un fichero de prueba).
- El RSPdx-R2 con el GPSDO, para comprobar la frecuencia y el nivel relativo.

### 3.2 Procedimiento

1. **Referencia**: con la radio sin antena y la fuente apagada, anotar el ruido (*Tools > Radio check*: *Signal*, *Noise*).
2. **FM, 12 dB SINAD**: tono de 1 kHz, desviación 3 kHz (ancho) o 1,5 kHz (estrecho); bajar el nivel hasta 12 dB SINAD en la salida de altavoz (medidor de SINAD o un programa en el PC). Anotar dBm.
3. **Digitales**: con el atenuador, bajar en pasos de 1 dB y en cada paso enviar la misma secuencia (por ejemplo 60 s de voz o 100 tramas). Anotar el **umbral**: el nivel donde se decodifica el 90 % (voz o tramas) y donde se pierde el enganche.
4. **APRS 1200 / 4800**: 100 balizas por paso; contar las que aparecen (contador `AX.25` de *Settings > APRS*).
5. **Repetir con cada firmware** (Baofeng, WaveX, WAVE-X+), la misma radio, misma frecuencia y temperatura. Así la diferencia es solo del firmware.
6. Medir en VHF (145 MHz) y en UHF (435 MHz).
7. **TETRA**: el método de la norma es ETSI EN 300 394-1 (apartado 9.3.1): señal de prueba T1 a −103 dBm con desvanecimiento TU50 o estática, y la tasa de errores en el conector de prueba. Sin generador TETRA, la referencia práctica es el porcentaje de bloques correctos frente al nivel de la portadora con el atenuador.

### 3.3 Hoja de resultados

| Modo | Frecuencia | Ancho | Baofeng (dBm) | WaveX (dBm) | WAVE-X+ (dBm) | Criterio |
|---|---|---|---|---|---|---|
| FM | 145,500 | estrecho | | | | 12 dB SINAD |
| FM | 435,000 | ancho | | | | 12 dB SINAD |
| DMR | | | | | | 90 % voz |
| D-STAR | | | | | | 90 % voz |
| C4FM | | | | | | 90 % FICH |
| P25 | | | | | | 90 % voz |
| NXDN 4800 / 9600 | | | | | | 90 % voz |
| M17 | | | | | | 90 % tramas |
| APRS 1200 | 144,800 | estrecho | | | | 90 de 100 balizas |
| APRS FSK 4800 | 432,500 | | | | | 90 de 100 balizas |
| TETRA | 390–430 | 25 kHz | — | — | | bloques correctos (*Wide tap* / pantalla TETRA); referencia ETSI −112 dBm estática |
