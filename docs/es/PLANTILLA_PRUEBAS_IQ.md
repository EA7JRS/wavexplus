<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# WAVE-X+: plantilla para informes de pruebas con grabaciones I/Q

*Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[English](../en/IQ_TESTS_TEMPLATE.md) · [Índice](../README.md)

> **Cómo usar esta plantilla.** Copia este archivo a `docs/es/PRUEBAS_IQ_<AAAA-MM-DD>.md` (y el inglés a `docs/en/IQ_TESTS_<AAAA-MM-DD>.md`), pon la fecha en el título, rellena solo lo que midas y borra lo que no toques. **No se inventan cifras**: una celda sin medir se deja vacía o con «—». La fecha va en el título y en el nombre del fichero (es un informe fechado, no se sube a versiones posteriores). Añade el enlace en `docs/README.md`.

Lo que la Baofeng DM-32UV **emite** con WAVE-X+, medido por EA7JRS con un receptor de referencia el `<fecha>`. Pruebas asociadas a las versiones `<versión/-es>`.

## 1. Método

| | |
|---|---|
| Receptor | `<p. ej. SDRplay RSPdx-R2 con SDRconnect, grabación I/Q en WAV, <tasa> kS/s, 16 bits>` |
| Referencia de frecuencia | `<p. ej. GPSDO Leo Bodnar LBE-1420 al reloj del receptor>` |
| Radio | Baofeng DM-32UV, *Freq trim* `<±x,x ppm>`, `<antena / acoplo>` |
| Firmwares | `<oficial 2.1.xx y builds de prueba 2.1.xx-Xn>` |
| Análisis | `<discriminador FM digital sobre la I/Q; desviación de pico al 99 %, ancho que contiene el 99 % de la potencia, armónicos y bandas laterales en dBc; decodificación con src/*.c en el simulador y con un decodificador independiente>` |

Ojo: el nivel en el receptor `<está / no está>` calibrado. `<Qué se mide y qué no.>`

## 2. `<Tema de la prueba, p. ej. portadora CW / desviación APRS>`

`<Tablas con las columnas que apliquen. Ejemplos de columnas útiles:>`

| Firmware / ajuste | Pico (99 %) | Ancho 99 % | Armónicos / espurias (dBc) | Tramas decodificadas |
|---|---|---|---|---|
| `<build>` | `<kHz>` | `<kHz>` | `<dBc>` | `<n de n>` |

## 3. LR-FHSS (muestra para sigidwiki / Artemis)

Grabación nueva para la ficha de LR-FHSS (no hay en sigidwiki). Objetivo: I/Q centrada en **434,000 MHz**, **125 kS/s o más**, **AGC apagado**, con el **locator de 6** en la baliza.

| Dato | Valor |
|---|---|
| Frecuencia central / tasa / bits | `<434,000 MHz / … kS/s / 16>` |
| Secuencia de saltos y nº de cabeceras | `<lrfhss.hopSeq / hdrCount>` |
| `PB1 <indicativo> <locator> <dBm>` decodificado | `<sí/no, texto>` |
| Fragmentos dentro de la banda grabada | `<x de 13>` |
| Nombre del WAV (con la frecuencia si el grabador no escribe `auxi`) | `<..._434000000HZ.wav>` |

## 4. Verificación del trunking P25 (opcional)

Si hay una señal o grabación de un canal de control P25: comprobar que la radio muestra sitio/sistema y marca denegación/cola/roaming (ver [Funciones 5.1b](FUNCIONES.md)).

| Qué | Observado |
|---|---|
| «Control ch. sys … site …» | `<sí/no>` |
| BUSY / QUEUED ante deny/queue | `<sí/no>` |
| ROAM al cambiar de sistema | `<sí/no>` |
| Fase 2 (TDMA) seguida en RX | `<sí/no>` |

## 5. Modos digitales y analógicos

| Modo | Lo medido |
|---|---|
| FM estrecha (voz) | `<…>` |
| DMR | `<…>` |
| D-STAR | `<…>` |
| C4FM (YSF) | `<…>` |
| P25 fase 1 / 2 | `<…>` |
| NXDN 4800 / 9600 | `<…>` |
| M17 | `<…>` |
| TETRA (RX) | `<…>` |
| APRS FSK 4800 (G3RUH) | `<…>` |

## 6. Pendiente

- `<lo que quede por medir>`
