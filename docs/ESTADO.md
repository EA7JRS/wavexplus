<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# ESTADO del proyecto WAVE-X+ (DM-32UV)

> **Léeme el primero de cada sesión.** Aquí está lo **hecho y aprobado**, lo
> **en curso** y lo **pendiente**. No rediseñes ni propongas maquetas nuevas
> de lo ya aprobado. Si Manuel dice "no se ve como la vista previa", es un
> fallo de implementación: compara la pantalla real (`make sim` + render del
> framebuffer) con el **diseño aprobado fijado abajo** y corrige solo la
> diferencia. Mantén este archivo al día.

Versión en `main`: **2.1.12**. Idioma: español, respuestas breves.
Núcleo: `make sim` (UI en host) y `make test`. No se crean repos ni tags/
releases desde la sesión: eso lo hace Manuel.

---

## DISEÑOS APROBADOS (fijados) — copiar EXACTO, no reinventar

### Modo marítimo (sea-walkie) — `docs/aprsplus/img/marine_home_approved.jpg`
Pantalla dedicada **centrada**:
- Barra de estado: ⚓ **MARITIME** (cian).
- Fila superior de la tarjeta: **"INT · VFO A"** (izquierda, atenuado) y la
  potencia **"1 W"** (derecha).
- **"CH 16"** grande, cian, **centrado** (mantiene el "CH").
- Rol **"Distress / calling"** centrado.
- **"156.8000  MHz"** centrado, atenuado.
- Panel aparte **"B · WATCH"**: punto verde + **"guarding 156.525"** y el
  objetivo **"DSC 70"** en ámbar a la derecha.
- **S-meter nativo** (mismos 15 segmentos y colores) con escala
  `1 3 5 7 9 +20 +40 +60`, **debajo** del panel B·WATCH.
- Pie: **"▲▼ channel  ✱ watch  PTT tx  BACK×2 exit"**.
- Salir: Back pregunta "Leave maritime mode? … Press BACK again to exit".

### Modo AIR (aeronáutico) — `docs/aprsplus/img/air_home_approved.jpg`
Pantalla dedicada:
- Barra de estado: **AVIATION** (cian).
- **"AM COM tower"** (modo + rol) arriba, atenuado.
- Frecuencia grande **"118.000"** cian + "MHz".
- **"25k  ✱:Auto filter"** (paso + atajo), atenuado.
- **S-meter nativo** con escala `1 3 5 7 9 +20 +40 +60`.
- Panel **"VFO B GUARD"** (verde) + **"121.500"** cian + "Emergency AM watched
  in turn".
- Pie: **"UP/DOWN step 8.33/25k  BACK: exit"**.
- Salir: "Leave aviation mode? Press BACK again to exit".

---

## HECHO y APROBADO — no rehacer

- **Lógica del modo marítimo #101** (marvfo.inc): canales por grupo INT/USA/CAN
  en VFO A, guardia en VFO B (CH 16 / DSC 70 / EPIRB 406 / AIS / tri-watch),
  favoritos y scan, ▲▼ cambia canal, Back×2 sale soltando la guardia,
  insignia MARITIME. **La lógica está aprobada.**
- **Lógica del modo aeronáutico #104** (air.inc): airband AM con su paso,
  guardia 121.5 en VFO B, insignia AVIATION, Back×2, VOR/ILS solo escucha.
- **Arreglo AFC en CW de RX #102** (registro 0x73).
- **Repetidores por descarga real** (sin muestras/demos): lista del export CSV
  de RepeaterBook o del blob del usuario; se quitó `tools/repeaters.csv`.
- **Satélites "amateur" operativos** en el instalador web: filtra la base real
  `sats_all.txt` (grupo 'a' + V/U), nombres cortos OSCAR, tope 23.
- **docs/ESTADO.md** (este archivo).

## EN CURSO — alinear la pantalla real al diseño aprobado

- **Marítimo**: la PANTALLA real aún **no** es la maqueta aprobada. Hecho solo
  el paso parcial de ocultar los pills genéricos (PR #153). **Falta** montar el
  layout centrado completo: fila "INT · VFO A / 1 W", "CH 16" grande centrado,
  rol, frecuencia, panel **B · WATCH** (punto verde + "guarding 156.525" +
  "DSC 70"), S-meter nativo debajo, y el pie. Ver la imagen fijada arriba.
  Reutilizar el S-meter nativo (refactor sugerido: `home_meter_at(y)` a partir
  de `home_meter`). home_* del home genérico están ANTES de `marvfo.inc`:
  declarar accesores adelantados.
- **AIR**: la pantalla real tampoco es aún la maqueta aprobada; aplicar el
  mismo criterio con la imagen fijada arriba (AM COM tower, 118.000 grande,
  25k ✱:Auto filter, S-meter, panel VFO B GUARD 121.500, pie).

## PENDIENTE

- **Pantalla de satélites** (sat_ui.inc): nombre corto (designador OSCAR,
  RS-44/SO-50/ISS), cuenta atrás d/h/m/s, **tres columnas** (nombre ·
  cuenta atrás · elevación máx), símbolo **«°»**. La fuente `f_small` solo
  tiene ASCII 32–126 (sin 0xB0): o se añade el glifo en `tools/gen_fonts.py`
  o se dibuja un anillo pequeño.
- iGate: Manuel ha de recrear el tag `v5.5.11` sobre el nuevo `main` (el
  número de versión ya está en 5.5.11).

---

### Cómo evitar el "pitorreo"
1. Lee este ESTADO.md **antes** de proponer o tocar nada de UI.
2. "No se ve como la vista previa" → **no** propongas maquetas nuevas:
   compara el render real con la imagen aprobada fijada aquí y corrige la
   diferencia.
3. Actualiza este archivo cuando algo pase de EN CURSO a HECHO y APROBADO.
