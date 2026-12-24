<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# ESTADO del proyecto WAVE-X+ (DM-32UV)

> **Léeme el primero de cada sesión.** Aquí está lo que ya está **hecho y
> aprobado** por Manuel, lo que está **en curso** y lo **pendiente**. No
> rehagas ni rediseñes lo aprobado: si algo "no se ve como la vista previa",
> es un fallo de implementación concreto — arréglalo alineándolo al diseño ya
> aprobado, **sin proponer maquetas nuevas**. Mantén este archivo al día.

Versión actual en `main`: **2.1.12**. Idioma: español, respuestas breves.
El núcleo compila/ejecuta con `make sim` (UI en host) y `make test`.
No se crean repos ni tags/releases desde la sesión: eso lo hace Manuel.

---

## HECHO y APROBADO — no rehacer

- **Modo marítimo (sea-walkie) #101** — diseño de Manuel, aprobado.
  Home dedicado: **MARINE** arriba, **CH + número** grande (cian) con rol
  (Distress/Call/Safety…) y frecuencia en pequeño al lado, **S-meter nativo**
  del VFO en medio (15 segmentos, colores reales), **B watch** abajo
  (CH 16 / DSC 70 / EPIRB 406 / AIS, elegible con ✱ en la app Marine),
  insignia **MARITIME** (cian) en la barra de estado, ▲▼ cambia canal,
  **Back×2** sale soltando la guardia. Canales M1/M2/WX con layout normal.
  Código: `src/marvfo.inc`, caminos marítimos en `src/ui.c`.
  **No** lleva: pills A/VFO/SQ/FM genéricos, cabecera "MARITIME" grande,
  insignia de grupo/potencia, tira 15·16·17, ni tira verde "WATCH" — todo eso
  fueron invenciones de sesión descartadas.
- **Modo aeronáutico #104** — aprobado. Airband **AM** con su paso, guardia
  **121.5** en VFO B, insignia **AVIATION**, **Back×2** sale. VOR/ILS solo
  escucha. Código en `src/air.inc`.
- **Arreglo AFC en CW de RX #102** — hecho (registro 0x73).
- **Repetidores por descarga real** — sin muestras/demos en el firmware ni en
  el instalador web. La lista sale del export CSV del usuario en RepeaterBook
  (`tools/repeaters.html`, con relleno por locator) o de su blob; se quitó el
  `tools/repeaters.csv` de muestra (era la causa de ver repetidores lejanos).
- **Satélites "amateur" operativos** — el instalador web filtra la base real
  `sats_all.txt` (grupo 'a' + banda V/U), nombres cortos tipo OSCAR
  (RS-44, SO-50, ISS…), tope 23. `tools/flasher-template.html`.

## EN CURSO

- **Marítimo: alinear pantalla real al mockup #101** — hecho el arreglo de
  ocultar los pills genéricos en `home_pills` (modo marítimo). Rama
  `marine-home-pills`. Pendiente: PR + merge + que Manuel reflashee y confirme.
- **App de satélites del DM-32** — nombre corto (designador OSCAR), cuenta
  atrás d/h/m/s, tres columnas, elevación máx en grados. (La fuente `f_small`
  solo tiene ASCII 32–126; no hay símbolo "°": se usa " deg".)

## PENDIENTE

- Aeronáutica: revisar si su home también deja ver los pills genéricos; si es
  así, aplicar el mismo arreglo (una línea, para que coincida con su mockup
  aprobado). No rediseñar.
- iGate: Manuel ha de recrear el tag `v5.5.11` sobre el nuevo `main` (el
  número de versión ya está en 5.5.11).

---

### Cómo evitar el "pitorreo" (re-hacer lo ya aprobado)
Entre sesiones se pierde el detalle de lo implementado y aprobado. Por eso:
1. Lee este ESTADO.md **antes** de proponer o tocar nada de UI.
2. Si Manuel dice "no se ve como la vista previa", **no** propongas maquetas
   nuevas: compara la pantalla real (`make sim` + render) con el diseño
   aprobado aquí y corrige solo la diferencia.
3. Actualiza este archivo cuando algo pase de EN CURSO a HECHO y APROBADO.
