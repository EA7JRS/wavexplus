# Contact QR / ICE Card, 8.33 kHz Airband, FM Filters & Multi-Language UI — WAVE-X+ 2.0.11

## 1. Contact QR (`MECARD:`) & ICE Emergency Card
- **Reusable QR Engine (`src/qr.h`, `src/qr.c`):** ISO/IEC 18004 Versions 1–6 (byte mode, ECC-L, up to 134 bytes), full 8-mask penalty evaluation, integer-scaled scanline rendering with ≥ 2-module quiet zone, and **0 B static RAM**.
- **Isolated Storage (`src/card.h`, `src/card.c`):** dedicated 4 KB SPI flash sector `FLASH_CARD` (`0xFBC000u`) with `WXC1` magic and **CRC-32** validation. `saved_t` and existing codeplugs remain untouched.
- **`MECARD:` Formatting:** proper escaping of reserved characters (`:`, `;`, `,`, `\`) and prioritized field packing (`Name + Callsign`, `TEL`, `EMAIL`, `ADR/QTH`) within the 134-byte ceiling.
- **ICE Card (*In Case of Emergency*):** defaults to a high-contrast readable card (Emergency Contact, Phone, Blood Type, Medical Note, Owner). `OK` toggles readable view ↔ scannable QR; `P1/P2` switches tabs. With `ICE on lock` enabled, opens in **read-only** mode while the keypad is locked.

## 2. 8.33 kHz Airband AM & FM Wide / Narrow Filter Tuning
- **Full Civil Airband:** `AIR_HI` extended to `137.000 MHz` (`108.000 – 136.975 MHz`) across automatic AM demodulation, the `BANDS` selector, and VFO scanning.
- **Exact `8.33k` Step:** selectable in `Settings > Channel > Step` (`25000 / 3 Hz`: `.000`, `.008333`, `.016667`, `.025`…), with **0 Hz cumulative drift** during manual tuning and scanning.
- **Refined FM Filters (`src/rf.c`):** Wide 25 kHz (`0x4028`) for clean full-deviation audio; Narrow 12.5 kHz (`0x2048` / `0x3008`) for tighter adjacent-channel rejection; `FM narrower` (`6.25 kHz`) retained for congested bands.

## 3. 7-Language UI + UTF-8 Latin-1 Rendering
- **Live Switching (`Settings > Display & sound > Language`):** `English`, `Español`, `Català`, `Português`, `Français`, `Italiano`, and `Deutsch` (`src/lang.h`, `src/lang.c`).
- **Persistence:** 1 byte `XP_LANG` in dedicated `FLASH_XPLUS` (`LPS6` magic with automatic migration from `LPS5`).
- **Diacritic & Accent Support (`src/gfx.c`):** 2-byte UTF-8 decoder with procedural diacritic compositor (`á é í ó ú à è ò â ê ô ã õ ñ ç ü ä ö ß ·`) over existing bitmap fonts, plus clean ASCII fallback via `-DWAVEX_ASCII_ONLY`.
