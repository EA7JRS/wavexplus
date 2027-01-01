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

### 3.4 Chequeo general con el cable, sin instrumentos

Con el cable de programación y `tools/traza.py` se comprueba el receptor sin generador: el suelo de ruido, el silenciador, el ruido del sitio y el GPS. No da valores absolutos (para eso hacen falta los apartados 3.1 a 3.3).

1. En la radio, *Settings > Scan & more > Cable = Debug log*. En el PC, desde la carpeta del repositorio: `py tools\traza.py COM15` (el puerto del cable; `py -m pip install pyserial` la primera vez).
2. Antes de cada tramo se escribe una nota y se pulsa Intro; **primero la nota y después el cambio** en la radio, porque la nota vale desde que se pulsa Intro. 30 s por tramo.
3. Tramos: sin antena y con antena, en 145,500 y en 433,500, con *Squelch* en 4; después 144,800 un rato largo (tráfico APRS) y un repetidor cercano abierto varias veces, con el *RX DSP* puesto y quitado.
4. Ctrl+C: sale el resumen por tramo y queda guardado en `traza-FECHA-HORA.txt`.

Qué mirar:

| Qué | Dónde | Lo esperado |
|---|---|---|
| Silenciador | `abierto` del resumen | 0 % sin señal, con y sin antena; abre y cierra con cada cola del repetidor |
| Ruido del sitio | `dBm` con antena menos `dBm` sin antena | cuanto menos, mejor; más de 10 dB tapa las señales débiles |
| Canal vacío | `noise` | de 43 a 63 en un canal vacío; por debajo de 20 con una señal clara |
| Nivel aprendido | `quiet` | sigue al ruido del canal en menos de un minuto |
| Audio | `rms` de la línea `sinad` | estable; la línea sale aunque el silenciador esté cerrado |
| GPS (2.1.44) | línea `gps` cada 5 s | `fix 3D`, `ant ok`, señal de 25 dB-Hz para arriba |
| Emisión propia | líneas `TX` | una por cada vez que se pulsa el PTT |

El nivel en dBm de la sección B **no está calibrado por abajo** (ver los resultados): sirve para comparar tramos entre sí, no como medida.

#### Resultados del 2027-01-01 (DM-32UV de sección B, WAVE-X+ 2.1.43, antena de goma, interior, junto al PC)

| Tramo | dBm | ruido | abierto |
|---|---|---|---|
| 145,500 sin antena | −153 | 53 | 0 % |
| 433,500 sin antena | −160 | 53 | 0 % |
| 145,500 con antena | −128 | 61 | 0 % |
| 433,500 con antena | −146 | 53 | 0 % |
| 144,800 con antena | −121 | 60 | 0 % |

- **Silenciador en 4: bien.** Cerrado en los cinco casos; `quiet` subió de −154 a −129 en unos 50 s al poner la antena en 145,500.
- **Ruido local**: 25 dB en 145,500, 32 dB en 144,800 y 13 dB en 433,500 sobre el suelo sin antena. Es del sitio (PC, cable, fuentes), no de la radio.
- **El nivel marca de menos por abajo**: el ruido propio de un receptor de FM de 12,5 kHz ronda los −128 dBm, así que −153 y −160 no pueden ser. El descuento fijo de la sección B (`RSSI_B_DB`, 36 dB, en `src/rf.c`) parece excesivo y no es igual en las dos bandas. **Pendiente**: medir con una señal de nivel conocido (pasos de 10 dB de −120 a −60 dBm en las dos bandas) antes de cambiarlo.
- **Audio**: `rms` de 8000 a 8600 en todos los tramos.
- **GPS** (por las frases del módulo, al arrancar): posición 3D, 19 satélites usados, HDOP 0,6, `ANTENNA OK`, señales de hasta 36 dB-Hz.
- **Sin probar**: APRS (nadie emitió en 144,800 en 2 minutos), el repetidor, el audio de FM con el *RX DSP* quitado y el S-meter con generador.
- **A confirmar**: a los 96 s en 144,800 la traza se paró 2 s y el medidor de SINAD se reinició, como cuando la radio emite; si fue una baliza APRS propia, no dejó línea `TX` en el registro.

### 3.5 Lo que dice el fabricante, como criterio

Del manual de usuario de Baofeng para la DM-32UV (versión DM32UV_EN_V1.0, de febrero de 2025, apéndice B). Son las cifras que el fabricante declara para el aparato, con cualquier firmware: sirven de listón para las medidas de los apartados 3.2 y 3.4.

| Qué | Cifra del fabricante | Cómo se comprueba aquí |
|---|---|---|
| Sensibilidad en analógico | −122 dBm (12 dB SINAD) | generador con tono de 1 kHz y la línea `sinad` (3.2, paso 2) |
| Sensibilidad en digital | −120 dBm (BER ≤ 5 %) | atenuador de paso y porcentaje de voz o tramas (3.2, paso 3) |
| Estabilidad de frecuencia | ±2,5 ppm | portadora contra una referencia; *Freq trim* corrige hasta ±5 ppm |
| Selectividad de canal adyacente (ancho / estrecho) | ≥ 65 / ≥ 60 dB | dos generadores; sin medir |
| Intermodulación (ancho / estrecho) | ≥ 62 / ≥ 58 dB | dos generadores; sin medir |
| Audio | ≤ 1 W, distorsión < 10 % | sin medir |
| Consumo en recepción | ≤ 380 mA | fuente con amperímetro; sin medir |
| Potencia de salida | 8 / 4 / 1 W | vatímetro y carga ficticia |
| Espurias en el conector de antena | ≤ −20 dBm (9 kHz a 12,75 GHz) | analizador; [pruebas I/Q](PRUEBAS_IQ_2026-12-26.md) para lo cercano a la portadora |

**Lo que sale de aquí para el nivel de la sección B.** Con 12 dB SINAD a −122 dBm, el ruido propio del receptor en un canal de 12,5 kHz queda hacia −128 dBm. En la radio del 2027-01-01 (sección B) el registro `0x67` del FD6818B, con la fórmula del chip y **sin** el descuento de 36 dB (`RSSI_B_DB`), da −117 dBm en 145,500 y −124 dBm en 433,500 sin antena: a 11 y 4 dB de ese suelo, no a 36. El descuento se puso en la 1.1.1 a partir de una sola lectura de otra radio (01.050) en un canal vacío **con antena** (−76 dBm), que pudo ser ruido del sitio: en esta, con antena, el mismo canal vacío da −92 dBm antes del descuento. Todo apunta a que 36 dB sobran en buena parte, pero el detector no tiene por qué ser lineal junto al suelo: el valor nuevo se fija con una señal de nivel conocido, no con esto.

### 3.6 Lo que pide la norma de DMR (ETSI TS 102 361)

El manual de Baofeng declara el protocolo digital conforme a ETSI TS 102 361-1, -2 y -3. La norma **no fija la sensibilidad**: para los requisitos de radio remite a EN 300 113 y EN 300 390 (parte 1, apartado 10.1). Lo que sí fija, y se puede comprobar en la radio:

| Qué | Norma | Valor | En 145,500 / 433,500 | Cómo se comprueba |
|---|---|---|---|---|
| Error de frecuencia al emitir (portátil, 50 a 600 MHz) | 361-1, 10.1.3 | ±2 ppm | ±291 Hz / ±867 Hz | portadora contra una referencia; es más estricto que los ±2,5 ppm del manual |
| Deriva del reloj de símbolos | 361-1, 10.1.4 | ±2 ppm | | grabación I/Q de una llamada larga |
| Velocidad y niveles de la 4FSK | 361-1, 10.2 | 4 800 símbolos/s; ±1 944 Hz y ±648 Hz | | grabación I/Q ([pruebas I/Q](PRUEBAS_IQ_2026-12-26.md)) |
| Desviación con la señal de prueba (+3 +3 −3 −3...) | 361-1, 10.2.2.3 | 2 749 Hz ±10 % (2 474 a 3 024 Hz) | | demodulador de FM sin de-énfasis, 15 Hz a 3 kHz |
| Rampa de potencia de la ráfaga | 361-1, 10.2.3.1.1 | 1,5 ms de subida y de bajada; entre −3 y +1 dB durante los 27,5 ms; −57 dBm fuera | | grabación I/Q de una ráfaga |
| Frecuencia durante la ráfaga | 361-1, 10.2.3.4 | ±100 Hz sobre la media | | grabación I/Q |
| Límite de emisión continua (Tier II) | 361-2, 6.1 y anexo A | de 0 (sin límite) a 180 s | | *Settings > TX limit* |
| Texto sobre IP | 361-3, 5.7.1 | UTF-16BE, puerto UDP 5016 | | mensaje con otra marca de radio |
| Posición sobre IP | 361-3, 5.7.2 | protocolo LIP, puerto UDP 5017 | | |
| Datos confirmados: espera de la respuesta, reintentos | 361-3, anexo A | 180 ms recomendados; 8 reintentos como máximo; 60 s en total | | mensaje confirmado a una radio apagada |
| Respuesta «función no disponible» | 361-2, 5.1.2 | obligatoria para toda radio: CSBK `NACK_Rsp` | | pedir a la radio algo que no hace (con otra radio o el hotspot) |

Dónde está WAVE-X+ (revisado en el código el 2027-01-01, sin medir):

- **Texto sobre IP**: se lee y se envía por el puerto 5016 (`src/dmr.c`), con el formato a elegir en *Text format* por compatibilidad con otras marcas.
- **Límite de emisión**: desde la 2.1.45, en un canal DMR se corta a los 180 s como mucho aunque *TX limit* esté en 5 min (`dmr_tot_limit` en `src/dmr_rules.h`); en FM la norma no aplica.
- **Ajuste de frecuencia**: *Freq trim* corrige en décimas de ppm hasta ±5 ppm, suficiente para dejar la radio dentro de ±2 ppm.
- **«Función no disponible»**: desde la 2.1.45 la radio contesta con `NACK_Rsp` (`dmr_fns_nack` en `src/dmr_rules.h`, `csbk_rx` en `src/dmr.c`). Hasta la 2.1.44 callaba.
- Desviación, rampa y frecuencia durante la ráfaga las hace el chip de DMR (HR_C7000) con la calibración de fábrica: se comprueban con una grabación I/Q.

### 3.7 El criterio SINAD de las normas ETSI de analógico

Las normas de radio de ETSI para voz analógica miden la sensibilidad con **20 dB de SINAD con ponderación psofométrica** (UIT-T O.41), no con los 12 dB sin ponderar del manual de Baofeng. La línea `sinad` del registro da las dos cifras (`sinad` sin ponderar y `psof` ponderada), así que sirve para los dos criterios.

Leídas en el texto de la norma el 2027-01-01:

| Qué | EN 300 086 (móvil terrestre, con conector de antena) | EN 301 178 (portátil de VHF marítimo) |
|---|---|---|
| Sensibilidad máxima utilizable | 20 dB SINAD psofométrico con al menos la mitad de la potencia de audio nominal (8.1) | lo mismo (9.3) |
| Límite, condiciones normales | +6 dBµV fem (8.1.3) | +6 dBµV fem (9.3.3) |
| Límite, condiciones extremas | +12 dBµV fem | +12 dBµV fem |
| Modulación de prueba | tono de 1 kHz al 60 % de la desviación máxima (6.1): ±1,5 kHz en 12,5 kHz, ±3 kHz en 25 kHz | 1 kHz, ±1,5 kHz o ±3 kHz (6.4) |
| Selectividad de canal adyacente | 60 dB en 12,5 kHz, 70 dB en 20 / 25 kHz; 10 dB menos en extremas (8.4.3) | lo mismo (9.5.3) |
| Rechazo de respuestas espurias | sin leer | 70 dB (9.6.3) |
| Intermodulación | sin leer | 68 dB (9.7.3) |
| Bloqueo | sin leer | 90 dBµV fem (9.8.3) |
| Error de frecuencia al emitir | según banda y canalización (7.1.3; la tabla no se pudo leer bien) | ±1,5 kHz (8.1.3) |

**En dBm.** Una fem de +6 dBµV sobre 50 Ω son 0 dBµV en bornes: **−107 dBm**; +12 dBµV fem son −101 dBm. El listón de ETSI es 15 dB más fácil que el de Baofeng (−122 dBm), aunque pide 20 dB psofométricos en lugar de 12 sin ponderar.

**Cómo se aplica aquí.** Generador con tono de 1 kHz a ±1,5 kHz (canal estrecho) o ±3 kHz (ancho), bajar el nivel hasta que `psof` marque 20,0 dB y anotar los dBm: tiene que ser −107 o menos. Dos diferencias con la norma: el medidor de la radio trabaja sobre el audio demodulado antes del altavoz (la norma mide en la salida de audio, con media potencia nominal), y con el cable puesto puede entrar ruido del PC. Vale como comprobación, no como ensayo de certificación. La EN 301 178 es la que toca al modo marítimo (app *MARINE*).

Otras normas que usan SINAD, **citadas por Manuel y sin comprobar aquí**: EN 300 296 (antena integrada), EN 300 225 (VHF marítimo de supervivencia), EN 301 166 (banda estrecha), EN 300 220 (corto alcance), y para el método de medida ETR 027 y TR 100 028 (incertidumbre).
