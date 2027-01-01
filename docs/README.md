# WAVE-X+ documentation · Documentación

<img src="../assets/wavexplus-logo-small.jpg" width="320" alt="WAVE-X+">

*Firmware WAVE-X+ 2.1.41 (derived from WaveX) for the Baofeng DM-32. Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

Try it in the browser · Pruébalo en el navegador: https://ea7jrs.github.io/wavexplus/try/ (the firmware's own UI and radio code in WebAssembly · la interfaz y la lógica de radio del firmware en WebAssembly).

## For users · Para usuarios

| | English | Español |
|---|---|---|
| User manual · Manual de usuario | [USER_MANUAL.md](en/USER_MANUAL.md) | [MANUAL_USUARIO.md](es/MANUAL_USUARIO.md) |
| APRS guide · Guía de APRS | [APRS_GUIDE.md](en/APRS_GUIDE.md) | [GUIA_APRS.md](es/GUIA_APRS.md) |
| Functions in detail · Funciones en detalle | [FUNCTIONS.md](en/FUNCTIONS.md) | [FUNCIONES.md](es/FUNCIONES.md) |
| Specifications · Especificaciones | [SPECIFICATIONS.md](en/SPECIFICATIONS.md) | [ESPECIFICACIONES.md](es/ESPECIFICACIONES.md) |
| TX/RX frequencies and modes · Frecuencias y modos | [TXRX_FREQUENCIES_MODES_DM32.md](en/TXRX_FREQUENCIES_MODES_DM32.md) | [TABLA_TXRX_MODOS_DM32.md](es/TABLA_TXRX_MODOS_DM32.md) |
| With the APRS LoRa+ trackers · Con los trackers APRS LoRa+ | [INTEROPERABILITY_APRS_LORA_PLUS.md](en/INTEROPERABILITY_APRS_LORA_PLUS.md) | [INTEROPERABILIDAD_APRS_LORA_PLUS.md](es/INTEROPERABILIDAD_APRS_LORA_PLUS.md) |
| QR / ICE card, air band, languages · Tarjeta QR / ICE, banda aérea, idiomas | [QR_ICE_CARD_AND_LANGUAGES.md](en/QR_ICE_CARD_AND_LANGUAGES.md) | [TARJETA_QR_ICE_E_IDIOMAS.md](es/TARJETA_QR_ICE_E_IDIOMAS.md) |
| Checking the signature · Verificar la firma | [DIGITAL_SIGNATURE_VERIFICATION.md](en/DIGITAL_SIGNATURE_VERIFICATION.md) | [VERIFICACION_FIRMA_DIGITAL.md](es/VERIFICACION_FIRMA_DIGITAL.md) |
| Release notes · Notas de la versión | [RELEASE_NOTES.md](RELEASE_NOTES.md) | [RELEASE_NOTES.md](RELEASE_NOTES.md) |

## Measurements and studies · Medidas y estudios

| | English | Español |
|---|---|---|
| Transmit tests with I/Q recordings (2026-12-26) · Pruebas de emisión con grabaciones I/Q | [IQ_TESTS_2026-12-26.md](en/IQ_TESTS_2026-12-26.md) | [PRUEBAS_IQ_2026-12-26.md](es/PRUEBAS_IQ_2026-12-26.md) |
| Receive sensitivity against other firmware (estimate and method) · Sensibilidad frente a otros firmwares | [SENSITIVITY.md](en/SENSITIVITY.md) | [SENSIBILIDAD.md](es/SENSIBILIDAD.md) |
| Study to free flash and RAM · Estudio para liberar flash y RAM | [MEMORY_STUDY.md](en/MEMORY_STUDY.md) | [ESTUDIO_MEMORIA.md](es/ESTUDIO_MEMORIA.md) |

## Other folders · Otras carpetas

- [`img/`](img/): the manuals' screenshots, made from the firmware in the simulator with `sh tools/make_shots.sh` (recipes in `tools/shots.txt`; made-up stations and calls) · capturas de los manuales, hechas en el simulador.
- [`compliance/`](compliance/): CE / FCC certificates and IARU band plans · certificados y planes de banda.
- [`dev/`](dev/): development state ([ESTADO.md](dev/ESTADO.md)), the radio test checklist ([TEST_CHECKLIST.md](dev/TEST_CHECKLIST.md)) and the chips & drivers reference ([HARDWARE.md](dev/HARDWARE.md) · [EN](dev/HARDWARE_EN.md)) · estado del desarrollo, lista de pruebas en la radio y referencia de chips y drivers.
- [`spec/`](spec/): modem and trunking reference notes cited by the source ([modem-hrc7000.md](spec/modem-hrc7000.md), [dmr-trunking.md](spec/dmr-trunking.md)), summarised from RadioFoundry (MIT) · referencias del módem y el *trunking* que cita el código.
- [`upstream/`](upstream/): WaveX 1.5's own guide and feature list, as their author wrote them · la guía y la lista de funciones de WaveX 1.5.

[![PayPal](https://img.shields.io/badge/PayPal-donate%20·%20donar-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs)
