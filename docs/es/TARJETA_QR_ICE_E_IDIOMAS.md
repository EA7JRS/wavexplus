# Tarjeta QR / ICE, Banda Aérea 8,33 kHz, Filtros FM e Idiomas — WAVE-X+ 2.0.11

## 1. Tarjeta de Contacto QR (`MECARD:`) y Tarjeta ICE
- **Motor QR (`src/qr.h`, `src/qr.c`):** codificador ISO/IEC 18004 Versiones 1–6 (modo byte, ECC-L, hasta 134 bytes) con evaluación de las 8 máscaras estándar, renderizado con escala entera, zona tranquila ≥ 2 módulos y **0 B de RAM estática**.
- **Persistencia aislada (`src/card.h`, `src/card.c`):** sector SPI flash dedicado `FLASH_CARD` (`0xFBC000u`, 4 KB) con magia `WXC1` y **CRC-32**. No altera `saved_t` ni el codeplug.
- **Formato `MECARD:`:** escapado correcto de caracteres reservados (`:`, `;`, `,`, `\`) y priorización de campos (`Nombre + Indicativo`, `TEL`, `EMAIL`, `ADR/QTH`) dentro del límite de 134 bytes.
- **Tarjeta ICE (*In Case of Emergency*):** muestra por defecto los datos críticos en texto de alto contraste (Contacto de emergencia, Teléfono, Grupo sanguíneo, Nota médica, Titular). `OK` alterna entre vista legible y QR escaneable; `P1/P2` cambia entre pestañas. Con `ICE on lock` habilitado, abre en **solo lectura** incluso con el teclado bloqueado.

## 2. Banda Aérea AM 8,33 kHz y Filtros FM Wide / Narrow
- **Cobertura aérea completa:** `AIR_HI` ampliado a `137.000 MHz` (`108.000 – 136.975 MHz`) en detección automática AM, selector `BANDS` y escaneo VFO.
- **Salto exacto `8.33k`:** disponible en `Settings > Channel > Step` (`25000 / 3 Hz`: `.000`, `.008333`, `.016667`, `.025`…), con **0 Hz de deriva** en sintonía y escaneo.
- **Filtros FM optimizados (`src/rf.c`):** Wide 25 kHz (`0x4028`) para audio limpio a desviación completa; Narrow 12,5 kHz (`0x2048` / `0x3008`) para mejor rechazo de canal adyacente; `FM narrower` (`6,25 kHz`) conservado para entornos saturados.

## 3. Interfaz en 7 Idiomas + Renderizado UTF-8 Latin-1
- **Selección en caliente (`Settings > Display & sound > Language`):** `English`, `Español`, `Català`, `Português`, `Français`, `Italiano` y `Deutsch` (`src/lang.h`, `src/lang.c`).
- **Almacenamiento:** 1 byte `XP_LANG` en el sector dedicado `FLASH_XPLUS` (firma `LPS6`, migración automática desde `LPS5`).
- **Soporte de tildes y diacríticos (`src/gfx.c`):** decodificador UTF-8 de 2 bytes con compositor procedural (`á é í ó ú à è ò â ê ô ã õ ñ ç ü ä ö ß ·`) sobre las fuentes existentes, o modo ASCII limpio compilando con `-DWAVEX_ASCII_ONLY`.
