<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# ESTADO del proyecto WAVE-X+ (DM-32UV)

> **Léeme el primero de cada sesión.** Aquí está lo **hecho y aprobado**, lo
> **en curso** y lo **pendiente**. No rediseñes ni propongas maquetas nuevas
> de lo ya aprobado. Si Manuel dice "no se ve como la vista previa", es un
> fallo de implementación: compara la pantalla real (`make sim` + render del
> framebuffer) con el **diseño aprobado fijado abajo** y corrige solo la
> diferencia. Mantén este archivo al día.

Versión en `main`: **2.1.29** (APRS al ancho del VFO, PR #198, fusionado el 2026-12-26 tras probarlo Manuel en la radio con grabaciones I/Q: «si fusiona»; antes, la 2.1.28: flash rápida #193 con la fase 4a #187, CW limpio #195 y APRS 1200 #196). Varias sesiones trabajan a la vez: actualizar siempre la copia local antes de empezar.
**Documentación reorganizada (2026-12-26, Manuel):** `docs/es/` y `docs/en/` (manuales, guías, funciones, especificaciones, pruebas I/Q, sensibilidad, estudio de memoria), `docs/RELEASE_NOTES.md`, `docs/img/` (capturas: `sh tools/make_shots.sh`, recetas en `tools/shots.txt`), `docs/dev/` (este archivo y `TEST_CHECKLIST.md`), `docs/upstream/` (guía y funciones de WaveX 1.5, sin capturas). La release usa ahora `--notes-file docs/RELEASE_NOTES.md`.
**TETRA, recepción (Manuel, 2026-12-26: «empieza por la fase 1 y mantén el cifrado, los radioaficionados tenemos redes locales como hamnet y emcom»).** Base: M17Forge v26.12.27 (`core/tetra`, GPL-3.0-or-later; ACELP de mbelib-neo GPL-2+, Reed-Muller de tetra-kit GPL-3, TEA de TETRA_crypto Apache-2.0), probado allí en una radio de sección A. Fases: 1 toma ancha a 32 kHz; 2 núcleo portado con pruebas de PC y las tablas ETSI por el instalador; 3 pantalla (maqueta antes); 4 mejoras nuestras (decisión blanda, canales, memorias). **Fase 1 (rama `tetra/f1-toma-ancha`, firmware de prueba `2.1.29-T1`; sin probar en la radio):** `c7_wide` (c7000.c, divisor 0x1C 0x600 → 0x180), `rf_wide_tap` (rf.c, sección A: 0x43 = 0x7E68, 0x47 = 0x6140; B rechazada), tap 16 en radio.c que solo cuenta; *Radio check* > 9 abre *Wide tap 32k*: frecuencia, estado, muestras por segundo (32 000), medias perdidas, nivel, pico e índice HF (d²/v² ×100: < 30 banda estrecha, 100+ ancha). Margen de pila 16 632. **Lo que tiene que decir la radio:** 32 000 muestras/s sin medias perdidas, HF alto con una señal digital ancha (DMR, TETRA) y FM y DMR iguales al volver.
**TETRA fase 2 (rama `tetra/f2-nucleo`, sobre la fase 1; Manuel: «si pasa» a la fase 1, sin cifras aún).** 2a: `src/tetra` = `core/tetra` de M17Forge (45691ca) sin `tetra_netkey`; sus 7 pruebas en `tests/tetra` dentro de `make test`; `make tetrafile` + `tests/tetra/tetra_file.c` para grabaciones locales (la de Manuel, discriminador de 54 s, mp3 sin licencia conocida, no se sube: red MCC 228 / MNC 8889, portadora 426,700, llamada 100601 de 100701, ~93 % de bloques con 1000 cuentas/kHz e invertida). 2b: la página de *Radio check* > 9 pasa a *TETRA test*: el receptor corre sobre la toma de 32 kHz (estado en el anillo de `fsk4.c`, `fsk4_borrow`; escala 1200 cuentas/kHz y el ecualizador de 16 coeficientes que M17Forge midió en una DM-32 de sección A; `*` `#` mueven la escala un 5 %), muestra bloqueo, calidad, MCC / MNC / CC / LA, portadora principal, cifrado del aire, llamada y quién, bloques buenos / malos y la carga de procesador; voz por `voice_out` si hay tablas ETSI (aún no: 2c, el instalador). Programa +51 KB (-O2), margen de pila 16 240. **Normas que mandó Manuel** (en `/mnt/user-data/uploads`, no al repositorio): EN 300 392-2 V2.3.2 (interfaz aire V+D), EN 300 394-1 V3.2.0 (conformidad de radio: terminal −112 dBm estática, −103 dBm dinámica), TS 100 396-6 V2.1.1 (seguridad de DMO: TB6 con SCK, CN mod 4000 y el SSI de origen, TVP de 29 bits que sube cada ranura; base para el cifrado de DMO que M17Forge no tiene, fase 4), TR 101 976 (TAPS, fuera de alcance), EN 300 396-2 V1.4.1 (DMO, radio) y EN 300 396-4 V1.2.1 (repetidor DMO tipo 1). Enlaces: UIT-T E.218 (MCC de TETRA por país: para mostrar el país de la red, fase 3) y la lista de normas de la TCCA (tcca.info, «ETSI standard»). **Pendiente de probar la T2 en la radio** (una captura de Manuel del 2026-12-26 con red MCC 123 / MNC 4567, asignación de canal cifrada modo 2 y la sincronía de cifrado ranura/trama/multitrama/hipertrama 2/8/40/5337 era de un decodificador de PC privado, no de la radio). **Clave SCK (Manuel, 2026-12-26: «clave sck aun no hay que generarla»):** no hay ninguna; la fase 4 incluirá que el receptor use la clave para descifrar (TB6 con CN y SSI, TVP por ranura; TS 100 396-6). **Generador de SCK (Manuel, 2026-12-26: «creamos un generador de sck»):** `tools/tetra_sck.html`, página independiente y sin conexión (como `vor.html` / `repeaters.html`): genera la SCK con `crypto.getRandomValues` (10 bytes = 80 bits), la muestra en 20 dígitos hex agrupados, con Copiar / Descargar .txt / Imprimir y avisos de seguridad; nada sale del navegador. La abre el instalador (botón «SCK generator») y la CI la copia a `dist/`. Comprobado en node (20 hex, 10 bytes, 100 000 claves únicas) y la página valida; sin QR por ahora (mi codificador QR propio aún no cuadra módulo a módulo con la referencia de Python; el QR se añade cuando esté verificado).
**TETRA fase 3 (rama `tetra/f3-pantalla`, sobre la 2; Manuel: «si fase 3» y «1 y 2» a la maqueta y a incluir Memories + Search).** App nueva **TETRA** (`src/tetra_ui.inc`, `A_TETRA`, icono IC_P25; solo sección A, aviso «Not on this radio» en la B). Se abre y arranca el receptor sobre la toma de 32 kHz (`radio_wide_test`); el VFO ha de estar en una portadora TETRA (390–430 MHz). Pantallas: **Main** (red MCC/MNC/LA/CC + portadora, barra de calidad, aire claro/cifrado, llamada y quién, nota de voz pendiente de ETSI), **menu** (OK), **Groups** (marcar con OK, añadir por número con #, oír todas/marcadas con \*), **Encryption key** (20 hex, dígitos con 0-9 y Up/Down para A-F, cifrado con #, guarda con `radio_tetra_key`), **Search** (OK rebusca, teclear MHz y # para ir) y **Memories** (8 frecuencias, store/recall/clear; de momento no se guardan al apagar). Accesos en `radio.c` (`radio_tetra_group/mark/filter/private/key/search/tune`), vista en `radio_wtap`; inyección de prueba `tetrademo` + `tetradbg` en el simulador. `tests/tetra_app_test.sh` (10). Margen de pila 16 164. **Sin probar en la radio.** Falta 2c (tablas ETSI para la voz) y 4 (que el receptor use la clave para descifrar; TS 100 396-6). Pendiente: persistir memorias y la SCK en los ajustes; mostrar el país por MCC (E.218).
**TETRA fase 2c: voz, las tablas de ETSI en el instalador (rama `tetra/f2c-tablas-etsi`, sobre la 3; Manuel: «si adelante»).** Las tablas de voz ACELP son de ETSI (EN 300 395-2) y no se pueden distribuir; el firmware ya reserva el hueco (`src/tetra/tetra_tables.c`, offset 776520 del `.bin`, 8976 bytes = cabecera 16 + cuerpo 8960, vacío a 0xFF). El instalador (`tools/flasher-template.html`) tiene ahora un selector de fichero para el `.zip` de ETSI (`en_30039502v010303p0.zip`): lee los `.TAB` con `DecompressionStream`, parsea los `static Word16`, empaqueta el bloque con CRC-32, comprueba el SHA-256 contra los dos conocidos (V1.3.1 / V1.3.3; si no, avisa pero deja seguir) y lo mete en la imagen antes de flashear (`ttRoom` / `ttMerge`); nada sale del navegador. Portado de `tetratables` de M17Forge (GPL-3.0). **Verificado**: mis funciones pasan los vectores de prueba de M17Forge (parse / blockFrom / room / merge, bloque de 8976), el lector de zip con zips DEFLATE y STORED de tablas falsas, y sobre el firmware real el parche cae en el offset correcto sin tocar nada más. **Validado con el `.zip` real de ETSI (2026-12-27, EN 300 395-2 V1.3.3 que mandó Manuel, no se sube):** su SHA-256 `06fa7611…` = el `TT_KNOWN` V1.3.3 (el instalador lo acepta), y mi `ttParse` sobre los `CLSP_334.TAB` / `ENER_QUA.TAB` reales produce el cuerpo de 8960 B byte a byte idéntico al del generador de M17Forge (`54a5d26f…`); la voz TETRA funcionará al instalar con ese zip. El firmware no cambia (lo de la 3); `radio.c` ya activa la voz con `tetra_rx_voice(tetra_tables_room())`, y la pantalla Main dice «Voice on» cuando están. Instalador de prueba `2.1.29-T4`.
**Simulador web (2026-12-26, Manuel: «y actualizar el simulador»):** `wasm/build.sh` no compilaba desde la 2.0.3 (lista de fuentes vieja, `getenv` de `sim_hw.c`); ahora usa la lista de `make sim`, `getenv` vacío en `wasm/inc/stdlib.h`, `sim_txshot` vacío en `wasm/web.c`. La CI lo compila (clang y lld) y lo publica en Pages en `try/` con `local-demo/index.html`. Comprobado en node (arranque, inicio y rejilla de apps); sin probar en un navegador.
**Repaso de depuración (2027-01-01, Manuel: «demos un repaso para depurar y mejorar wavexplus»).** Avisos estrictos de clang sobre los 136 fuentes: 33, ninguno un error (sombreado). Analizador estático de clang: ~40 candidatos en código propio, todos falsos positivos revisados a mano. **Fuzzing nuevo** (`tests/fuzz_rx.c`, `tests/fuzz_rx.sh`, `make fuzz`; gcc con ASan + UBSan, mutación de ejemplos buenos): 12 lectores (aprs, ais, dsc, same, ssdv, il2p, fx25, dprs, nmea, b406+rds, ax25rx = receptor de bits con FX.25 / IL2P, aprs-live = `aprs.c` con estado: estaciones, mensajes, acuses, consultas, digipeater, grupo, KISS, AIS). Más de 10 millones de entradas: ninguna corrupción de memoria; **4 desbordamientos de entero con signo**, arreglados: `aprs_fmt.c` `nmea()` (velocidad de `$GPRMC` por 1852 en 32 bits: daba una velocidad falsa desde 1160 nudos; arreglado también en aprs-core con su vector) y `gps.c` `num()` / `scale()` / km/h (ruido en la línea serie del GPS). Sin cubrir aún por el fuzzing: el códeplug y los ajustes leídos de la flash, `pcread`, `t3`, M17 / D-STAR / YSF / P25 / NXDN / DMR a nivel de trama, y los decodificadores a nivel de audio (POCSAG, FLEX, SAME, DSC, 406).
**Repaso, segunda pasada (2027-01-01, Manuel: «sigue con la segunda pasada»).** (1) **La flash dañada** (`tests/fuzz_flash.py`, en `make fuzz`; usa el simulador de `tests/asan_ui.py`, que ahora se puede importar): los ajustes guardados a cualquier valor (`SIM_POKE` admite ya todos los bytes: `v0`-`v23`, `x0`-`x254`, memorias), el área de canales con cuentas, zonas, miembros y registros que apuntan fuera, y las bases de datos (IDs, grupos, satélites, repetidores, VOR, imágenes) con la marca bien y la cabecera mintiendo, sobre ruido, ceros o flash borrada; encima, todas las apps, los ajustes, recepción, emisión y teclas al azar. ~260 recorridos: el códeplug y los ajustes aguantan todo. Salió **la distancia a los repetidores** (`radio.c` `isq`): la raíz entera solo valía hasta 2097 km, todo repetidor más lejano salía a 2097 km y sin orden; y con posiciones dañadas la suma desbordaba (acotada). `group_row` (`extras.inc`) no lee ya una fila que el grupo no tiene (solo se llegaba abriendo el editor de canales por número desde el simulador). (2) **Toda la batería bajo ASan + UBSan** (un `gcc` envoltorio en el `PATH`; incluye M17, D-STAR, YSF, P25, NXDN, TETRA y DMR con ruido): `tonefind.c`, los integradores del CIC desbordaban con signo a propósito (ahora sin signo: el firmware no lleva `-fwrapv`); `voice.c` y `adsp.c`, un desplazamiento a la izquierda de un negativo cada uno (ahora una multiplicación); `tests/rds_test.c` leía 3 bytes pasado el final de un texto (la prueba, no el firmware). Queda sin tocar `src/imbe/` (el IMBE de referencia de Pavel Yazev, de terceros: aritmética que desborda con signo en ~20 sitios; funciona con gcc, solo pruebas). Sin cubrir aún: `pcread` / el puerto del PC, `t3`, y daños a nivel de trama en los modos digitales (hoy solo ruido sobre señales buenas).
**Repaso, tercera pasada (2027-01-01; Manuel: «que incorpora nuevo que nos pueda ser util para mejorar g4klx/MMDVM», «si»).** Repasado g4klx/MMDVM hasta el 2026-12-30: sus arreglos son de su propio código y aquí no se dan (`fsk4.c` espera la trama entera en su anillo, no lee el último símbolo de una muestra vieja; `hotspot.c` ya descarta longitudes menores de 3; `dstar_header_encode` pone a cero los bits de relleno); dPMR (nuevo allí) ya estuvo aquí y se quitó; M17 y AX.25 quitados de MMDVM en agosto de 2025 (nota en los manuales, fila M17 de *Reflectors*). Tomado el método: **`tests/fuzz_dig.c`** (`tests/fuzz_dig.sh`, en `make fuzz`), cuatro programas con ASan + UBSan: `fuzz_hotspot` (`hotspot.c` entero con las tramas MMDVM de un host con bytes cambiados, cortadas, con la longitud falsa o perdida, y ráfagas oídas al azar hacia arriba) y `fuzz_air` / `fuzz_dstar` / `fuzz_p25` (los transmisores y el canal de `dig_air_test.c`, `dstar_air_test.c` y `p25_air_test.c` —este con un gancho `ldu_hook`— con los símbolos cambiados tras generarlos: cualquiera, al revés, un nivel fijo, perdidos, repetidos, desordenados). 6 millones de rondas del hotspot y 160 llamadas dañadas por modo 4FSK, 240 de D-STAR y 160 de P25, cuatro semillas: nada. Sin cubrir aún: DMR a nivel de ráfaga (va por el HR_C7000), `pcread` / el puerto del PC, `t3`, TETRA con tramas dañadas.
**Chequeo de recepción en la radio (2027-01-01, sección B, 2.1.43; Manuel: «para un chekeo general y ajustes calibracion de receptores, smeter, aprs», «incluye el gps», «paso a paso»).** Con *Cable = Debug log* y `tools/traza.py`: silenciador en 4 bien (cerrado con 25-32 dB de ruido local en 2 m; `quiet` sigue al ruido), GPS bien, audio estable. **Hallazgo**: el nivel de la sección B marca −153 / −160 dBm sin antena (imposible: el suelo ronda −128): `RSSI_B_DB` (36) parece excesivo y distinto por banda; no se toca hasta medir con una señal de nivel conocido (Manuel no tiene generador ahora). 2.1.44: línea `gps` cada 5 s en el registro (`gps_trace` en `radio.c`) y su resumen en `traza.py` (mismo archivo en RT-880G, su PR 146), y el umbral de canal vacío de la DM-32 (43). Pendiente: S-meter con generador, APRS con una radio que emita, repetidor y audio con *RX DSP* quitado, y si la baliza APRS propia deja línea `TX`. Método y cifras: `docs/es/SENSIBILIDAD.md` §3.4. Manuel adjuntó el manual de Baofeng (DM32UV_EN_V1.0, 2025-02): sus especificaciones quedan como criterio en §3.5 (−122 dBm a 12 dB SINAD, −120 dBm digital, ±2,5 ppm, selectividad 65 / 60 dB); de ahí, suelo ≈ −128 dBm, y el `0x67` de esta radio sin `RSSI_B_DB` da −117 / −124: el descuento de 36 dB (1.1.1, una lectura de otra radio con antena) sobra en buena parte. Sin cambiar hasta medir. Norma ETSI TS 102 361-1 / -2 / -3 (adjuntada por Manuel) en §3.6: no fija sensibilidad (remite a EN 300 113); sí ±2 ppm, 4FSK ±1 944 / ±648 Hz, rampa de 1,5 ms, T_TO ≤ 180 s, texto UTF-16BE en UDP 5016. Criterio SINAD de ETSI en §3.7 (EN 300 086 y EN 301 178 leídas: 20 dB psofométrico a +6 dBµV fem = −107 dBm; el medidor `sinad` ya da `psof`). Hallazgos por revisar: *TX limit* ofrece 5 min (más de 180 s en DMR) y no se ve respuesta `NACK_Rsp` (función no disponible, obligatoria).
**2.1.45 (2027-01-01; Manuel: «si» a la propuesta): DMR según ETSI TS 102 361-2.** `src/dmr_rules.h` (puro, con `tests/dmr_rules_test.c`, 38 comprobaciones): `dmr_tot_limit` (180 s como mucho en el camino DMR de `radio.c` y en el aviso de `ui.c`; *Off* sigue siendo sin límite) y `dmr_fns_nack` (CSBK con FID 0 a nuestro ID y opcode sin respuesta → `NACK_Rsp`, motivo 0x21; calla con grupos, respuestas, opcodes de estación base y de Tier III, preámbulos, sin origen). Se envía con `owe()`, así que *DMR replies = Off* la apaga. Sin probar en la radio.
**2.1.46 (2027-01-01; Manuel subió seis grabaciones, «ejemplos de mdc-1200», y dijo «si» a la propuesta): MDC-1200.** Con las grabaciones (en `/tmp`, sin licencia conocida: no van al repositorio) el decodificador leía 3 de 6. Hallazgo: el preámbulo (0x55 en diferencial = un tono fijo) no da cambios de tono, y con un solo reloj de bits la sincronía se leía mal según el instante de llegada (de 0 a 31 % de ráfagas limpias perdidas). Arreglo en `src/analog.c`: tres relojes a un tercio de bit (`mdc_rx_t m_rx[3]`), libres hasta la sincronía, con seguimiento solo dentro de la trama y vuelta a su tercio al acabar (`m_free`); duplicados en 200 ms fuera; y la muestra entera a `mdc_sample` (antes `>> 2`: la grabación del Saber, pico 20, no se leía). `tests/mdc_test.c` (13 comprobaciones; falla 5 con el decodificador de la 2.1.45). Probado y descartado: Viterbi del código 1/2 (0 a 3 puntos, 1 KB de RAM). Sin leer siguen `MDC1200_audio.wav` y la simulada de Audacity (tampoco las lee un decodificador aparte) y la primera ráfaga, muy dañada, de la de Taiwán. Pendiente de decidir: nombrar en pantalla las operaciones que hoy salen como «other» (contrastar los códigos antes; la del Saber es op 30 arg 01).

**2.1.47 (2027-01-01; Manuel: «si» a nombrar las operaciones de MDC).** `src/mdc_names.h` (puro, `mdc_name(op, arg, out)`; probado en `tests/mdc_test.c`): 00 Emergency, 20 Emerg. ack, 01 PTT start / end (bit 7 del argumento), 11 Monitor, 22 Status req, 2B/0C Enable, 2B/00 Disable, 35 Call alert, 63 Radio check, 30 Check ack, 46 Status nn, 47 Message nn; el resto «op XX/YY». Fuentes: notas de `mdc1200.h` del firmware libre de la UV-K5, páginas de MDC de AllStarLink y de PortaPack Mayhem (coinciden en 01, 63/85, 35/89, 2B); la emergencia se nombra solo por la operación porque las fuentes no coinciden en el argumento (81 o 00). Solo muestra: la radio no obedece ni contesta. De las llamadas de dos palabras (call alert, selectiva) se ve la primera. Sin probar en la radio.

**2.1.48 (2027-01-01; Manuel: «poder interactuar con allstarlink», «si» a la propuesta): AllStarLink desde el teclado.** `src/asl.h` (puro; `tests/asl_test.c`, 22 comprobaciones): `asl_cmd` compone la orden DTMF (`*3` / `*2` / `*1` + nodo, `*70`, `*81`, `*71`; órdenes del manual de AllStarLink, «Standard commands») y `asl_recent_*` lleva los 8 últimos nodos. Pantalla en `src/extras.inc` (`asl_draw` / `asl_key`, `A_ASL`, `T_ASL` en Tools > Send); la emisión DTMF del marcador pasa a `dtmf_air` y la comparten los dos. Guardado en el registro propio: `XP_ASL` = 413, 35 bytes (8 nodos u32 + 3 cifras; cifra guardada + 1, 0 = la estándar); el registro crece de 413 a 448 bytes, magia «LPSK», el «LPSJ» se hereda (`tests/xplus_test.c`). `tool_g0` corregido: SELCALL caía en «System». No hay lista de nodos en el firmware (miles, cambian a diario). Los nodos en línea más cercanos a Manuel (lista que pegó, 2027-01-01) están a cientos de km de Cádiz: sin nodo propio no lo puede probar contra uno real. Sin probar en la radio.

**2.1.49 (2027-01-01; Manuel, con la 2.1.48 instalada: «la app no esta en la pantalla principal»).** AllStarLink sale de *Tools* y pasa a icono propio **ALLSTAR** en la pantalla de apps: última entrada de `apps[]` (los bits de la máscara de la web no se mueven), `asl_open` desde `open_app`, Back con `app_leave`. `T_ASL` quitado; `tool_g0` = { 0, 5, 10, 11, 13 }. Páginas de iconos en orden alfabético: 1 AIR, ALLSTAR, APRS, BANDS, CHANNELS, COMPASS, CONTACTS, DUAL, DV; 2 FM … SAT; 3 TOOLS, WIRES-X, ZONES. Comprobado en el simulador. Sin probar en la radio.

**2.1.50 (2027-01-01; Manuel: «si» a los tres puntos sacados del estudio del COIT sobre entornos aeronáuticos).** `src/air_names.h` (puro; `tests/air_names_test.c`, 25 comprobaciones): `air_chan_name` (frecuencia → nombre de canal de 8,33 de EUROCONTROL: bloque b de 25 kHz = nombre b; 8,33 en b, b+8,333, b+16,667 = nombres b+5, b+10, b+15; el nombre de b depende del paso), `air_name_to_hz` (nombre tecleado → frecuencia y tipo 25 / 8,33; lo que no es nombre se queda como se tecleó), `air_role` (tabla del Anexo 10, Vol. V, tal como la da el estudio; ILS en décimas impares de 108–111,975; ACARS de EUROCONTROL 131,525 / 131,725 / 131,825 —el estudio de 2009 da 131,55, que es la mundial—; 243 y 225–400 militares). `air.inc`: cabecera con el uso, frecuencia con el nombre, entrada *Military guard* 243,000 al final de la lista, `air_in_mode` admite 225–400 MHz, `air_typed` (el paso sigue al nombre tecleado en modo aviación). `ui.c` `entry_done`: el nombre tecleado se convierte siempre (también fuera de modo aviación). Pendiente del estudio: portadora desplazada en España (hasta ±7,5 kHz) frente al filtro de AM; frecuencias de HF aeronáuticas para la RT-880G. Sin probar en la radio.

**2.1.52 (2027-01-02; Manuel: «corrige Fallo menor sin corregir»).** `ctcss_window` (tonefind.c): el tono ha de tener más de 3 veces lo que suman los demás bins (sin el segundo tono de un par de buscapersonas), y con menos de un 10 % de la energía, tres ventanas seguidas. Las 40 grabaciones: P25, Tetrapol, DFM17, packet, CW, DTMF y voz de AM ya no dan tono; POCSAG (199,5) y «Baofeng GMSK» (123,0, con un 16 %) sí.

**Pruebas en la radio (2027-01-02, 2.1.52, con la RT-880G 0.0.6 al lado como receptor; Manuel: «y en dm32uv?»).** La DM-32 emite y la RT-880G lee: baliza APRS en AX.25, FX.25 e IL2P (los tres, decodificados y en su lista), MDC-1200 (la identificación) y CW con tono de 800 Hz. La baliza sale también por el TNC KISS de la RT-880G. Con las radios juntas el receptor satura (+4 a +17 dBm) y una ráfaga de seis no se decodificó: sin conclusión, repetir separadas. **Tanda de la DM-32 (mismo día; Manuel: «1 a 6 y 7 y 8 correctos»):** nombres de canal de AIR (paso de 8,33, canal tecleado, uso de la frecuencia y 243,000), tono de socorro sin falsas alarmas, buscador de tonos, Voice Alert y voz digital en el segmento digital de 2 m, correctos. **Sin probar:** SELCALL (recibir tres seguidas, CCITT y EURO), que necesita otro equipo con llamada selectiva ([lista](TEST_CHECKLIST.md)).

**2.1.53 (2027-01-02; Manuel: «No se puede transmitir en modo digital en los canales de vhf dentro del segmento comprendido entre 144.8125 y 145»).** `bandplan.c`, Región 1: el segmento 144,794–144,9625 (MGM, comunicaciones digitales) solo admitía `BP_DATA`; el VHF Handbook 10.03 pone en su columna de uso los canales «DV Internet voice gateway» 144,8125–144,8625 (Viena 2013, nota h). Se parte en 144,794–144,80625 (datos, el canal de APRS) y 144,80625–144,9625 (datos y voz digital, también sin operador: hotspot). 144,9625–144,975 sigue como guarda; la FM de voz sigue fuera del segmento. `tests/bandplan_test.c` (+7). La lista de wireslink.wordpress.com (canales WIRES-X 1–5 en 144,8125–144,8625, según la IARU R1) coincide. La RT-880G lleva una copia de `bandplan.c` en `core/wavexplus`: llevar el mismo cambio. Sin probar en la radio. **Voice Alert** (mismo día; Manuel: «No puede transmitir FM con Voice alert activado en las frecuencias de APRS como por ejemplo en 144.800»): `bandplan_voice_alert` (puro, en `bandplan.h`; +7 comprobaciones) deja pasar la FM de voz del operador en la frecuencia de APRS de la radio, 144,800 y 144,390 con Voice Alert encendido; en `radio_ptt` antes de `plan_ok`. La voz no lleva sola el subtono de Voice Alert (la baliza sí): sale con el del canal o el VFO; llevarlo solo es un cambio aparte (habría que ponerlo y quitarlo en el PTT).

**2.1.51 (2027-01-02; Manuel: «si» a los dos fallos sacados de sus grabaciones).** `elt_block` (analog.c): además de lo de antes, el 70 % de los pasos de bloque a bloque bajan poco (`slide`), o el 50 % con ritmo fijo (`elt_rhythm` ≥ 60: autocorrelación de 10 a 28 bloques), y durante 50 bloques (`elt_run`). Medido: 0 falsas de 21 grabaciones; con ruido a 3 dB la ve el 73 % del tiempo, a 0 dB no. `selcall.c`: `finish` deja `done` y la cifra siguiente empieza otra; un tono cuenta con dos ventanas seguidas; suelo de nivel (`peak / 8`); `SELCALL_MINLEN` 3; coseno interpolado (antes, al paso de 31 Hz); CCITT y EURO (frecuencia 0 = la norma no lo tiene). `radio_selcall` rehace el receptor al cambiar de norma con la app abierta. Las grabaciones no van al repositorio.
Núcleo: `make sim` (UI en host) y `make test`. No se crean repos ni tags/
releases desde la sesión: eso lo hace Manuel.

---

## DISEÑOS APROBADOS (fijados) — copiar EXACTO, no reinventar

### Modo marítimo (sea-walkie) — `docs/img/marine_home_approved.jpg`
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

### Modo AIR (aeronáutico) — `docs/img/air_home_approved.jpg`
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

- **Lista de VOR (2.1.16), aprobada por Manuel; pendiente de probar en la radio.**
  `tools/vor.html` (junto al instalador web): OurAirports (dominio público) por
  países y distancia, con España entera del AIP de
  ENAIRE (ENR 4.1, tabla `AIP` de 87 VOR, la misma que `tools/navaids/aip_es.txt` de la
  RT-880G: se cambia allí primero; desde el 2026-12-28, antes 15 correcciones). Orden del cable `v`,
  zona `FLASH_VOR` (0xFF5000, 40 KB, 1152 registros de 32 bytes, `src/vordb.c`).
  En la radio: AIR > OK > *Near VOR* (los 100 más cercanos) y, al confirmarse el
  ident, la tarjeta pone nombre, distancia y rumbo, o «not in the list». El
  orden se guarda en `port_sect`: nada de RAM propia. No es para navegar.
- **Instalador, satélites: «satellites: AMSAT: Failed to fetch» (rama
  `fix/satelites-orbitas`; registro de instalación de Manuel, 2026-12-26).** SO-131
  (número provisional 101101) venía marcado de serie y no tiene órbita ni en la
  base APRS LoRa+ (CelesTrak) ni en el boletín de AMSAT de hoy, así que cada
  descarga iba a buscarla a amsat.org, que una página web no puede leer (no
  envía cabecera CORS): fallaba siempre. Ahora SO-131 no viene marcado, y el
  boletín de AMSAT se lee de una copia diaria (`db-blobs.yml` la baja y la deja
  en la rama `webdb`, `nasabare.txt`; `build.yml` la copia a `db/`). Solo
  instalador y flujos: el firmware no cambia. La copia existe cuando
  `db-blobs.yml` corra en `main` (a diario, o a mano). `tools/test_sats.mjs`: 17.
- **Baliza CW, zorro y ARTS: elegir no arranca (2.1.23, PR #184, en `main`;
  vista previa aprobada por Manuel el 2026-12-26; probado por él en la radio
  con `2.1.23-T1`: «ok pasa»).** En
  una grabación I/Q de Manuel salió «MO MO MO DE EA7JRS»: el zorro estaba activo
  sin que él lo hubiera querido (en la fila *Mode*, OK / P1 / P2 cambian el modo
  y arrancaba al instante, cada minuto de fábrica, sin nada en la pantalla de
  inicio). Ahora `CWB_MODE` solo es el modo elegido y `CWB_RUN` (`saved.x[42]`
  bit 7) dice si está en marcha: `*` pregunta «Start ...?» (`cwb_ask`) y OK lo
  arranca; `*` lo para; cambiar de modo lo para; se conserva al apagar. La barra
  de estado muestra BCN / FOX / ARTS en naranja (`cwb_running`, `status_bar`).
  `#` sigue enviando una vez. Quien lo tuviera activo lo encuentra parado.
- **Transmisión directa por `SIG_CENTER`: medida el 2026-12-26 con la grabación
  I/Q de Manuel (firmware `2.1.21-TX1`, 434,000 MHz, RSPdx-R2 a 125 kS/s).** El
  procesador modula la portadora escribiendo el nivel de continua del punto del
  VCO (`SIG_CENTER` b23:16): 30,56 Hz por paso, lineal dentro de 12 Hz en ±96
  pasos, mantiene la continua, flanco de 24 µs (límite de la medida), retardo
  de 4 µs. El punto de la referencia (b31:24) no hace nada. Símbolos de 4
  niveles: a 6000 por segundo, 5990 símbolos y 0 decisiones erróneas (error
  123 Hz eficaces sobre 1956 Hz entre niveles); a 4800, 0 erróneas (54 Hz).
  Margen ±128 pasos = ±3,9 kHz. Sin medir: VHF, pulsos suavizados (falta la
  definición exacta de H-CPM), rampa de potencia y espectro de una ráfaga; el
  micrófono estaba abierto (unos 80 Hz de ruido). Siguen las otras barreras de
  P25 fase 2 en emisión: ráfagas alineadas con la red y una red donde probar.
- **Fase 4a del estudio de flash y RAM: el códec AMBE ejecutado donde está en la
  flash, solo medir (rama `opt/fase4a-codec-flash`, firmware de prueba
  `2.1.27-F4A`; Manuel, 2026-12-26: «si fase 4»; sin probar en la radio).**
  Análisis del códec del fichero de Baofeng (01.048, desensamblado en el PC):
  - De sus 83 456 bytes, desde las siete entradas que llama `codec.c` se alcanzan
    71,5 KB de código (156 funciones); 11,6 KB son código de Baofeng que WAVE-X+
    nunca llama (entre otros, el que toca RAM de Baofeng en 0x33C9C y 0x4A798).
  - Todo es relativo a sí mismo salvo tres palabras con direcciones propias
    (`RELOCS`); de ellas solo una (0x2E8C, la dirección de una función que se
    guarda en el estado y se llama con `jsr`) está en lo que se usa. No hay
    `jmp`, `jsri` ni tablas de saltos, y ninguna instrucción escribe en el
    propio código. Las tablas (RAM del módem, 0x18000EB0) solo se leen, hasta
    donde llega el análisis estático.
  - Baofeng lo ejecuta desde RAM (0x16CDC): no se sabe si por velocidad. Es lo
    que hay que medir.
  Hecho: el instalador escribe el hueco con el código ya reubicado para su
  dirección de flash (0x030E8080; `CodecCore` en `flasher-template.html`,
  `tools/test_codecslot.mjs`, 10 comprobaciones); la cabecera lo dice en la
  dirección de ejecución, y un firmware anterior, que copia a RAM y suma
  (ventana − dirección de ejecución), obtiene los mismos bytes de siempre
  (comprobado con el códec real). `codec.c`: `base` (RAM o flash),
  `codec_inplace`, `codec_use_flash` (la voz desde la flash hasta apagar) y
  `codec_measure`. *Radio check* > OK abre **Codec test**: milisegundos por
  trama (media y peor) de decodificar y codificar desde RAM y desde flash, si
  dan el mismo sonido y los mismos bits, y si el código y las tablas siguen
  como se escribieron; `#` pasa la voz a la flash. La ventana de RAM sigue
  reservada: nada cambia si no se pulsa `#`.
  **Lo que tiene que decir la radio:** los tiempos (una trama son 20 ms), «Same
  sound and bits», y una llamada DMR escuchada y emitida con la voz desde la
  flash. Si sale bien, **fase 4b**: quitar la ventana (81,5 KB de RAM), con el
  hueco nuevo obligatorio. Posible después: quitar del hueco los 11,6 KB que no
  se usan y dejar las tablas en la flash (12 KB de RAM del módem).
  **Medido por Manuel en la radio (2026-12-26, `2.1.27-F4A`, dos veces, igual):**
  desde RAM decodificar 3,8 / 4,2 ms (media / peor) y codificar 13,2 / 13,7;
  desde flash 12,9 / 14,0 y 74,3 / 75,3. Mismo sonido y mismos bits, código y
  tablas como se escribieron. O sea: el códec funciona donde está, pero
  codificar tarda 75 ms por cada trama de 20: **la fase 4b no se puede hacer
  con la flash como se lee hoy**.
- **Fase 4a-2: la flash de programa leída de cuatro en cuatro bits (PR #193,
  en la 2.1.28; rama `opt/fase4a2-flash-rapida`, sobre la de la 4a; firmware de prueba
  `2.1.27-F4B`; Manuel, 2026-12-26: «Si»; sin probar en la radio).** El cargador
  de Baofeng entrega la radio con la flash de programa leída de bit en bit y el
  reloj dividido por 4, y WaveX nunca lo cambió (los registros estaban en
  `hw.h` sin usar). M17Forge lo documenta para esta radio
  (`docs/spec/hardware-dm32.md` 1.1 y 1.3, `gotchas.md` 2.7): cuatro bits y
  divisor 2 traen el código que no está en la caché unas 6 veces más rápido
  (11,5 KB seguidos: 2,9 ms → 0,48 ms). Los 5,6× del códec son fallos de caché
  (sin caché serían unos 50×): **la caché ya la deja encendida el cargador**, o
  eso se deduce; la pantalla nueva lo dice.
  Hecho: `src/xip.c` / `xip.h`. Todo lo que toca el controlador corre desde RAM
  (`.ramfunc`, 280 bytes), con las interrupciones cortadas y sin llamar a nada.
  Al arrancar (`xip_boot`, tras `disp_init`): suma la flash (los primeros 64 KB
  del programa y una palabra cada 4 KB del megabyte entero), cambia el modo,
  apaga y vacía la caché, la suma dos veces más y compara; si no sale lo mismo
  vuelve al modo lento. **La caché se deja siempre como la dejó el cargador**
  (encendida o no): solo cambia cómo se lee la flash, así que las esperas
  contadas de la pantalla y de los puertos serie no cambian. Se queda lenta si
  se mantiene **SK2** al encender, si el arranque anterior acabó en un fallo o
  no duró 10 s, o si la comprobación falla. Antes de cada reinicio vuelve al
  modo lento (`xip_safe`): el reinicio del enlace con el PC (`port.c`), un
  fallo (`trap_c`) y el apagado (`power_off`); el cargador y la ROM solo saben
  leer la flash despacio y la radio se quedaría apagada hasta quitarle la
  alimentación. **No cubierto:** un cuelgue que acabe en el reinicio del
  vigilante (no se sabe si ese reinicio conserva el divisor; se sale apagando y
  encendiendo). `tests/xip_test.sh` (7 comprobaciones en `make test` y una más, que las cinco funciones están en RAM, con el firmware compilado): nadie
  más escribe esos registros, cada escritura está en una función de RAM, las
  de RAM solo se llaman entre sí, y los tres reinicios pasan antes por
  `xip_safe`. *Codec test*: línea **Flash** (FAST o por qué está lenta), los
  registros como los dejó el cargador (`q` modo, `d` divisor, `c` y `r` la
  caché) y `*` para cambiar de modo y volver a medir con OK.
  De paso, la tabla de vectores (alineada a 1 KB) pasa a ser lo primero de la
  RAM (`.vectors` en `link.ld`): era lo primero de `.bss` y delante quedaba
  hasta 1 KB sin usar según el tamaño de `.data`. Con ello la fase cuesta 148
  bytes de RAM (margen de pila 16 724) y 1,2 KB de flash.
  **Lo que tiene que decir la radio:** que arranca y dice FAST; los tiempos del
  códec desde flash en los dos modos (previsión, si la ganancia es la de
  M17Forge: decodificar ~5 ms, codificar ~23 ms, o sea que **codificar desde
  flash seguiría sin llegar** y la 4b quedaría en decodificar desde flash o en
  nada); lo que dejó el cargador; y que todo lo demás sigue igual (FM, DMR,
  APRS, GPS, teclas, enlace con el PC, apagar, reinicio desde el instalador).
  Si va bien, la flash rápida vale por sí sola para todo el firmware.
  **Medido por Manuel en la radio (2026-12-26, `2.1.27-F4B`):** arranca y dice
  FAST; el cargador deja `q0 d4 c05 r0300002D` (modo lento, divisor 4 y la
  caché encendida con la misma configuración que pone M17Forge). Códec desde
  flash, media / peor: en rápido decodificar 4,3 / 4,6 ms y codificar 20,0 /
  20,4; en lento (`*`) 12,9 / 14,0 y 74,9 / 76,0. Desde RAM, 3,8 / 4,2 y 13,2 /
  13,6 en los dos modos. Lo que cuesta no estar en la caché baja de 9,1 a 0,5
  ms al decodificar y de 61,6 a 6,8 al codificar (más que los 6× previstos).
  **Conclusión:** la flash rápida funciona; decodificar desde flash vale;
  codificar desde flash ocupa la trama entera (20 ms de 20) y no vale. La fase
  4b entera (quitar la ventana) sigue sin poder hacerse así. Falta el uso
  normal de Manuel con la flash rápida antes de fusionarla.
- **Pendiente del estudio de flash y RAM (Manuel, 2026-12-25: «recuerda la fase que
  queda pendiente»): la fase 4**, el códec AMBE ejecutado desde la flash (81,5 KB
  de RAM; hipótesis). Propuesta: 4a, solo medir (firmware de prueba que lo ejecuta
  desde la flash con la ventana de RAM aún reservada); 4b, liberar la RAM, obliga a
  reinstalar con el fichero de Baofeng. Sin empezar: va después de P25 fase 2.
  Las fases 0 a 3 están hechas y probadas en la radio.
- **APRS 1200 al ancho del VFO (PR #198, en la 2.1.29; rama `fix/aprs-ancho-vfo`; firmware de prueba `2.1.28-W1`; Manuel, 2026-12-26: «si»;
  sin probar en la radio).** La baliza y las tramas APRS se emitían siempre en FM ancho (`rf_tx_on(aprs_freq, 1, …)`,
  desde WaveX) y la app APRS pasaba la recepción a ancho: con el squelch ajustado en estrecho entraba ruido, y en
  144,800 (IARU R1, canal de 12,5 kHz) la RSGB pide estrecho y 2,5 kHz de pico. Ahora emisión y recepción siguen
  *Settings > Width* (`vfo_wide`), y el nivel del AFSK va por el ancho de la emisión (`rf_tx_is_wide`): ancho 35
  (picos 2,85 kHz, medido), estrecho `AFSK_AMP_N`: W1 (20:58) 26 / 30 / 34 → picos 1,09 / 1,27 / 1,45 kHz (la mitad que en ancho),
  6 de 6 tramas; W2 (21:05) 48 / 56 / 64 → 2,02 / 2,17 / 2,21 kHz: el limitador en estrecho
  deja ~2,2 kHz (3.er armónico −68 dBc con 48, −59 con 64); 8 de 8 tramas. **Estrecho: nivel 48, 2,0 kHz de pico**
  (2,5 kHz no se alcanza sin recortar). W3 (21:13 estrecho, 21:14 ancho): 1,97 / 2,85 kHz, limpio, 6 de 6 en cada
  uno. Mejora pedida por Manuel: en estrecho, la palabra de desviación del FD6818 (0x40) subida mientras suenan los
  tonos (`rf_tx_dev_pct`, `AFSK_PCT_N` 125 de partida), con el nivel 48 bajo el limitador; W4 (21:28): 115 / 125 / 135 % → 3,5 / 5,0 / 7,0 kHz, limpio (el
  registro va detrás del limitador, pero no es lineal y es muy sensible). W5 (21:41): 103 / 106 / 109 % → 2,24 / 2,53 / 2,82 kHz, limpio, 8 de 8. W6 (21:48), 106 % fijo:
  2,12 kHz (12 de 12): el mismo ajuste no repite. **Descartado** (Manuel, «si así»): sin tocar el registro, **estrecho
  nivel 48, ~2,0 kHz de pico**; ancho 35, ~2,85 kHz. W7 (22:03), estrecho: 1,65 kHz, limpio (3.er armónico −64 a
  −67 dBc), 6 de 6, banda 4,8 kHz: con el mismo nivel el estrecho varía de una prueba a otra (W3 1,97 kHz), sin causa
  hallada aún; sin ruido con el silenciador y recibiendo balizas (Manuel). Fusionado: «si fusiona».
  `aprs_core_test`: estrecho a su nivel y decodificado. Ojo: la recepción en estrecho puede leer peor estaciones
  que emitan muy anchas; mirar el contador AX.25.
- **CW: la portadora limpia (PR #195, en la 2.1.28; Manuel, 2026-12-26, con grabaciones I/Q).** El tono local
  (pitch 750 y luego 500) salía en la emisión como bandas a ±pitch y ±3·pitch a 15-22 dB de la portadora, aunque el
  audio de emisión del FD6818 estaba silenciado: suena por la reproducción del HR_C7000, que llega al modulador
  (RadioFoundry, `modem-hrc7000.md` 8.4). `c7_fm_quiet` (c7000.c), desde `rf_tx_on` en CW: desviación del HR_C7000 a
  0 y su PTT a 0 (F4D: −35 dBc) y además las amplitudes de modulación de `RF_MOD_BIAS` b15:8 y b7:0 a 0, sin tocar
  la polarización b25:16 (F4E: −40 a −51 dBc, al nivel del ruido de la radio); `rf_tx_off` lo devuelve todo. De paso
  Manuel ajustó *Freq trim* a −0,2 ppm (portadora a −3 Hz en 144,025). Las bandas a −259 y +374 Hz (−35/−38 dBc)
  son de la radio y no cambian.
- **APRS 1200: la desviación por el camino de sonido (PR #196, en la 2.1.28; rama `fix/aprs-afsk-desviacion`; firmware de prueba
  `2.1.27-F4F`; Manuel, 2026-12-26: «si»; sin probar en la radio).** Medido por Manuel con el RSPdx-R2 y el GPSDO:
  las balizas AFSK salían con ±1,35 kHz (17:36) y ±0,8 kHz (18:51, desde la app con P2), lejos de los ~3 kHz de
  APRS, y cambiando de una a otra. El AFSK salía del generador de tonos del HR_C7000, cuyo campo de desviación
  está al máximo (0xFF) y no pasa de ~1,5 kHz (RadioFoundry, `modem-hrc7000.md` 8.3). Ahora los tonos son
  muestras de 8 kHz, fase continua, por el camino de reproducción (la FIFO de avisos), que en emisión FM llega al
  modulador: `voice.c` `voice_tx_begin/put/end` (sin el amplificador del altavoz), `c7000.c` `c7_afsk_route`
  (micrófono del códec silenciado y micrófono a la vía DMR, como `afsk_tx_route` de RadioFoundry; la entrada de
  audio del FD6818 sigue abierta, los tonos llegan por ella), `aprs.c` (generador; nivel `AFSK_AMP` 435, el que
  RadioFoundry midió en la DM-32 para 3,1 kHz de pico a 25 kHz). `aprs_core_test`: las muestras se decodifican
  otra vez con el demodulador de la radio en AX.25, FX.25 e IL2P, y la ruta del micrófono se deshace. El
  firmware de prueba (compilado con `-DAFSK_LEVEL_TEST`) cambia de nivel en cada envío y lo dice en un aviso.
  **Medido (F4F, 19:14, niveles 300 y 435):** las dos tramas decodifican, a ~4,5 kHz de pico las dos y sin
  recorte (3.er armónico a −40 dB): demasiada desviación. F4F otra vez (19:18, tres balizas, 300 / 435 / 600): las seis tramas a 4,53 kHz exactos: el camino limita
  ahí (el recorte queda oculto por el filtro de emisión). F4G (19:30): 80 → 4,43 kHz, 130 y 200 → 4,53 kHz: con 80 ya limita (el limitador de emisión FM del FD6818,
  el de la voz). F4H (19:43): 12 → 0,79 kHz, 24 → 1,63, 40 → 2,76: lineal, 69 Hz por paso; el limitador de FM del FD6818
  (el de la voz) deja 80 y más en 4,4-4,5 kHz (las grabaciones de 19:30 y 19:36 eran aún de la F4G). Nivel 44: F4J (19:55, mic gain 0) salió a 3,5 kHz de
  pico, limpio (3.er armónico −68 dBc), 6 de 6 tramas. Manuel: «3 o menos» → nivel 37: F4K (20:05) tonos
  2,5 kHz, picos 3,1-3,2 kHz, 6 de 6 tramas. **Nivel 35** (picos ~3,0 kHz; Manuel: «si»). (Un intento intermedio, escalar la palabra de desviación del FD6818, se deshizo: partía de una
  conclusión equivocada.)
  MDC-1200 sigue con el generador de tonos.
- **P25 fase 2 (TDMA): la recepción va en la 2.1.22 (PR #182); Manuel instaló y
  probó el firmware `2.1.21-P2` el 2026-12-26 (sin señal de fase 2: lo demás
  sigue igual). La transmisión, en experimento (rama `exp/p25p2-tx-probe`,
  firmware `2.1.21-TX1`: el procesador escribe los dos niveles de continua del
  modulador, `SIG_CENTER`; a la espera de la grabación I/Q de Manuel).** Decidido por Manuel el 2026-12-25 tras comparar otra vez con
  M17Forge: solo P25 fase 2, recepción y transmisión; TETRA no. Plan: (1)
  recepción en el PC, (2) recepción en la radio, (3) transmisión solo como
  experimento (el HR_C7000 emite 144 símbolos por slot, 4800 símbolos/s fijos;
  la fase 2 pide 6000 y H-CPM: no se conoce un modo que lo dé; primero, medir
  con una grabación I/Q de Manuel una ráfaga emitida por la vía de audio FM).
  **Hecho del paso 1:** `src/p25p2/` con el núcleo de RadioFoundry / M17Forge
  v26.12.24 (MIT, con su copyright y `LICENSE-MIT.txt`: ráfagas, ISCH, DUID,
  aleatorizador, RS(63), MAC, motor de recepción sin AES; `p25p2_port.h` les da
  lo que esperan de su árbol) y, propios, el entramador (`p25p2_frm.c`: busca
  el S-ISCH, corta ráfagas de 180 símbolos, pierde el enganche a los 6 límites
  sin ISCH legible) y el demodulador (`p25p2_dem.c`: discriminador a 8 kHz →
  48 kHz, suma de un símbolo leída en el mejor de 8 instantes, nivel y
  desplazamiento de portadora seguidos de la señal, ecualizador LMS de 9 tomas
  a medio símbolo que se ajusta solo con el enganche). `tests/p25p2_test.c`: las
  pruebas de M17Forge sobre esos archivos y, por nuestro demodulador, su señal
  H-DQPSK modelada con ruido, desplazamiento, niveles y copias de banda
  estrecha (1921 comprobaciones). Medido en el PC: sin errores hasta 18 dB de
  señal a ruido en 12,5 kHz, 29 bits corregidos en 136 tramas a 14 dB, se rompe
  hacia 10 dB; aguanta la banda cortada a 3,0 kHz y una caída lenta desde
  2,7 kHz; no una cortada a 2,7 kHz. **Enganchado al firmware (2026-12-26):**
  `p25.c` guarda los slots de cada identificador TDMA (`p25t.slots`,
  `p25t_type_slots`, `p25t_chan_hz`: la portadora es el número de canal entre
  los slots, el slot el resto) y las concesiones de dos slots entran en la cola
  con su slot; `radio.c` (`trunk_p2`, `trunk_p2_set`) sintoniza, abre
  `src/p25p2r.c` en ese slot con la semilla del canal de control (WACN, sistema,
  NAC) y le pasa la toma; vuelve al canal de control cuando la señalización dice
  que la llamada acabó, si va cifrada, o tras 1,2 s sin voz (2,5 s si nunca
  llegó). La voz va por `ambe_decode_e0` → `conceal_ambe` → `codec_decode` →
  `voice_out`, como NXDN; sin códec la concesión no se sigue («Phase 2: can't
  follow»). El grupo y el llamante se copian a `p25` y salen en la pantalla de
  P25 de siempre: la pantalla no cambia. Programa 750 460 → 759 232 bytes
  (+8,8 KB), RAM +1,4 KB, margen de pila 17 808 bytes. `tests/p25p2_test.c`
  (1985 comprobaciones) pasa también por `p25p2r.c` con el códec y el altavoz
  simulados. **Sin comprobar:** nada en la radio (no hay señal de fase 2: el
  RSPdx-R2 solo recibe); la banda real de la toma de 8 kHz; el sentido del
  discriminador (se supone el de P25 fase 1); la carga de procesador.
  **Siguiente:** firmware del experimento de modulación para la transmisión.
- **Los ajustes de APRS, en *Settings > APRS* (2.1.27, PR #190, con el #189 dentro;
  firmware de prueba `2.1.25-S2`; probado por Manuel en la radio el 2026-12-26:
  «los 7 puntos ok»; fusionado ese día por su orden: «si fusiona»).**
  Manuel, 2026-12-26: «muchos de los parámetros de ajustes de APRS han vuelto a
  trasladarse a la app, cuando deben de estar en el grupo APRS de ajustes» y «sí
  quiero así» a que *Settings > APRS* abra la lista completa y la tecla `9` de la
  app deje de abrirla. Cambia su decisión del 14 de diciembre (todo en la app).
  Dijo que ya se había hecho así hace poco: en este repositorio no hay rastro
  (ni en `main`, ni en ramas, ni en ningún PR); el grupo tenía 6 filas desde la
  2.0.x. `ui.c`: `GRP_APRS` (como `GRP_IDS`): el grupo abre la lista *APRS setup*
  de `aprs_ui.inc` (`aprs_set_want` / `aprs_in_set`) sin mover la radio a la
  frecuencia APRS, y *Back* vuelve a *Settings*. Las 6 filas de antes: Modem,
  APRS, APRS path y APRS heard ya eran filas de la lista; **KISS on** pasa a ser
  la última; **Text format** (es de DMR) va a *DMR & digital*. En la app, `9`
  dice dónde está ahora, y los avisos que mandaban a «9: Setup» nombran
  *Settings > APRS*. **No rehacer: es decisión de Manuel.**
- **Solo el APRS emite por su cuenta (2.1.27, PR #189, que entró con el #190;
  probado por Manuel en la radio con el `2.1.25-S2`; falta ver «Auto TX» con una
  emisión que no sea APRS: sigue sin saberse qué emitía sola).**
  Manuel, 2026-12-26: «siguen enviándose transmisiones no pedidas estando en VFO
  FM» (Morse o tonos y portadora muda, sin BCN / FOX / ARTS en la barra), «el
  APRS es primordial, otras balizas o transmisiones no», y eligió que la baliza
  CW, el zorro y ARTS «no sobrevivan al apagado». Además: «cuando APRS transmite
  no se ve ningún indicador de TX en el smeter o LED».
  - `cwb.inc`: «en marcha» ya no se guarda (`cwb_started`, en RAM; `x[42]` bit 7
    no se lee y se borra). Solo corre con la app Morse abierta: `cwb_tick` lo para
    al salir, por el camino que sea, y lo dice.
  - `radio.c` `auto_tx_show`: las tramas APRS (baliza, `radio_aprs_raw`) y KISS se
    emiten con el bucle principal parado, y nada las mostraba. Ahora LED rojo
    (`led_show_tx`, main.c) y pantalla (`ui_tx_mark`: barra de estado, e inicio
    con «TX APRS» y la frecuencia por la que sale; `rv.auto_tx`).
  - `radio_auto_tx_note` / `radio_auto_tx_last`: la última emisión sin PTT, con
    nombre, frecuencia y antigüedad, en la última línea de *Radio check* («Auto
    TX», verde si es APRS, naranja si no). La anotan: baliza y tramas APRS, APRS
    por DMR, KISS, baliza CW, zorro, ARTS, EAI (SOS, pitido, micro abierto), texto
    WaveX, datos D-STAR y PTT desde el PC. **Sirve para saber qué emitió** cuando
    Manuel vuelva a ver una emisión no pedida: lo visto (Morse o tonos y
    portadora muda sin aviso de baliza) encaja con las señales de una emergencia
    EAI (hombre caído, trabajador solo o un mensaje `EAI`), sin confirmar.
  - *Radio check*: sus dos últimas líneas (códec y ajustes) quedaban fuera de la
    pantalla desde que se añadieron líneas encima; ahora van a 20 y 16 píxeles
    por línea (antes 24 y 20) y caben, con la nueva.
  - Simulador: `beacon`, `autotx`, `SIM_TXSHOT`. `tests/cwb_test.sh`: 18 casos.
  - **Varias sesiones trabajan a la vez en este repositorio** (PR 186 y 188 son de
    otras): antes de empezar cada trabajo, `git fetch --prune` y partir de
    `origin/main`; el número de versión se pone al fusionar, no antes (el PR 188
    ya se llama 2.1.26).
- **Ancho del filtro de CW con todas las notas (2.1.26, rama
  `fix/cw-filtro-ancho`; en PR, sin probar en la radio).** `cw_k` de `adsp.c`
  regenerada por `tools/gen_cw_filters.py`: cada Q se calcula para que la
  cascada mida el ancho del menú a −3 dB (antes Q = 450 / ancho, exacto solo a
  700 Hz). `tests/adsp_test.c` mide las 90 combinaciones: 0,4 % como mucho.
  Visto al revisar la RT-880G (su PR 27).
- **IL2P emitido en el nivel 1, «max FEC» (2.1.25, rama `feat/il2p-fec-max`; en
  PR, sin probar en la radio).** Cambio común al ecosistema, primero en
  `aprs-core` (su PR 12): `il2p.c` e `il2p.h` son los de allí
  (`IL2P_TX_MAXFEC` 1: 16 bytes de control por bloque, como Dire Wolf de
  fábrica). La lectura ya admitía los dos niveles. `tests/aprs_test.c`, columna
  IL2P con ruido 0,7 y 0,8: de 25 y 1 a 38 y 13 de 40. Caben 249 bytes de carga
  (antes 269). Programa +16 bytes. Tracker (PR 34) e iGate (PR 11), igual.
- **Arreglo de bits de AX.25 solo donde el demodulador dudó (2.1.24, rama
  `fix/aprs-arreglo-bits-dudosos`, PR #183; sin probar en la radio).** Viene del
  demodulador de señal débil de la RT-880G (`afsk12`). `ax25.c`: `ax25_rx_bitq`
  (el tono con su calidad, 0 a 255), cada trama guarda sus `AX25_WEAK` (24) bits
  menos seguros y `fix_bits` solo prueba ahí: un tono dudoso (dos bits de datos
  contiguos) o dos. Sin calidad (`ax25_rx_bit`) sigue como antes. `afsk.c` pasa
  la distancia de cada tono al nivel de corte; `fsk48.c` pone `nofix` (en FSK el
  arreglo no recuperaba nada y dejaba pasar falsas). CD de WA8LMF con ruido (24
  pasadas): 14 141 buenas y 24 falsas → 15 166 y 1; limpio a 8 kHz: 985, 946,
  100, 102 (antes 980, 939, 100, 99). Sobre la 2.1.23: programa 761 380 bytes (+612), RAM +396,
  flash libre 134,6 KB, margen de pila 17 404 bytes. Con K = 16 no hubo
  ninguna falsa (14 838 buenas); con 32, 15 345 y 3.
- **APRS 1200 a cualquier nivel de audio, minúsculas y GPS en crudo (2.1.22, PR
  #176; instalado y probado en la radio por Manuel el 2026-12-26).** Viene de pasar el CD de WA8LMF por el código de
  la RT-880G. `afsk.c`: `leveled()` lleva el audio a un nivel fijo antes de los
  correladores (sigue el pico, hasta 64 veces). `aprs_fmt.c` y `tests/aprs.tsv`,
  copiados de `aprs-core`: hemisferio en minúsculas y velocidad, rumbo y altitud
  de `$GPRMC` / `$GPGGA` (71 casos). `fsk48.c`: dos desplazamientos de un valor
  negativo pasan a multiplicaciones. El PR se hizo sobre la 2.1.17 como «2.1.18»;
  rehecho sobre la 2.1.21 el 2026-12-25 (el APRS de 300 bd ya no existe).
- **Símbolos APRS en la flash de datos, fase 3 (2.1.21, PR #181; probada en la
  radio por Manuel el 2026-12-25: «esta fase también ha pasado»).** Decidido por Manuel el 2026-12-25: los
  símbolos van a la flash de datos, **sin símbolo de respaldo**; la pantalla de
  arranque se queda como está, dentro del programa; el logo de About se quita.
  Los 192 dibujos (`tools/aprs-symbols/aprs_syms.h`, ya no se compila en el
  firmware) van como paquete «WXSY» en `FLASH_SYMS` (0x750000–0x770000, 32
  sectores, usa 17): cabecera de 16 bytes con CRC-32, índice [3][94] y, desde el
  sector 1, 336 bytes por símbolo. `tools/symdb_pack.h` lo empaqueta (el mismo
  para `tools/syms_dump.c`, el simulador y las pruebas); `src/symdb.c` lo lee al
  dibujar (2 lecturas por símbolo, 2 bytes de RAM). El instalador web lo escribe
  al pulsar *Connect to WAVE-X+* si falta o es otro (`ensureSyms`, orden `y` de
  `port.c`, bit 4 de `N`, zona `PCR_SYMS`; cabecera en blanco primero y escrita
  al final). Sin paquete: listas y mapa sin símbolo y aviso «Symbols missing: web
  installer» al abrir APRS. Simulador: paquete puesto; `SIM_NOSYMS=1` lo quita.
  Programa 818 024 → 750 460 bytes; flash libre 79,3 → 145,3 KB. Pruebas:
  `tests/symdb_test.c` (17), `tools/test_syms.mjs` (15), `tests/symbols_test.sh`
  (7); 16 pantallas de APRS idénticas byte a byte a las de la 2.1.20.
- **Gráficos sin zonas vacías, fase 2 (2.1.20, PR #180; probada en la radio por
  Manuel el 2026-12-25: «ha pasado»).** Cada carácter de las seis
  fuentes guarda solo sus filas con tinta (`glyph_t` con `y0` y `rows`, 8 bytes;
  `gfx_glyph_row` da la fila o 0) y cada icono solo su rectángulo ocupado
  (`icon_t`, `gfx_icon_px`). Sin descompresor. `tools/gen_fonts.py` y
  `tools/gen_icons.py` generan ya ese formato. Programa 853 704 → 818 024 bytes;
  flash libre 44,5 → 79,3 KB. `tests/gfx_pack_test.c` comprueba que cada glifo
  e icono es el de la 2.1.19; 60 pantallas del simulador idénticas byte a byte
  antes y después. Queda del estudio: el códec AMBE desde la flash (fase 4,
  hipótesis) y la reagrupación de código (fase 5).
- **Satélites operables y APRS por satélite (PR #179, fusionado por Manuel el
  2026-12-25 tras publicar la 2.1.19: va en la 2.1.20; sin probar en la radio).** Pedido
  por Manuel el 2026-12-25: que no se descarguen satélites que la radio no puede
  trabajar. El instalador (`<script id="satcore">` de
  `tools/flasher-template.html`, `tools/test_sats.mjs`) ofrece una lista para
  marcar, hasta 10: voz FM en 2 m / 70 cm (ISS, SO-50, AO-91, AO-123, SO-131;
  sin marcar CAS-3H, RS95S, PO-101, IO-86) y APRS en 145.825 (ISS APRS; sin
  marcar SONATE-2 y NO-44), de la lista de satélites FM de AMSAT del 17-12-2026.
  Escribe frecuencias, tono y nota en cada registro; las órbitas salen de la
  base de APRS LoRa+ y, si falta alguna, de `nasabare.txt` de AMSAT o de un
  fichero TLE. Fuera: transpondedores lineales, SO-132 (subida en 29 MHz USB),
  ARICA-2 (GMSK 4k8) y los grupos de CelesTrak. En la radio: `known[]` en
  `sats.c` (frecuencias por número de catálogo, con Alpha-5); en un satélite APRS
  OK lo sigue y `radio_aprs_sat` pone su subida como frecuencia APRS (ruta
  ARISS), P2 envía la baliza; APRS se decodifica en 145.825 ± 5 kHz.
  `tests/sataprs_test.sh`. Sin confirmar: la bajada de SONATE-2 (JE9PEL da
  145.880) y que NO-44 acepte el alias ARISS.
- **RAM, fase 1 (2.1.19, PR #178; probada en la radio por Manuel el 2026-12-25:
  «la fase 1 pasa»).** `src/coldram.h`: `COLD_RAM`
  pone un búfer en la parte libre de la SRAM compartida con el módem
  (0x18004F90 a 0x18007EF0, región `MODEM` de `link.ld`, sección `.modem_bss`,
  puesta a cero en `reset_c` como hace RadioFoundry en su crt0). Solo para
  búferes del bucle principal: nunca interrupciones, audio ni pila. Van ahí
  `port_sect`, `rec` y `back` de los ajustes y `sats` (11 272 bytes). El resto de
  la región (856 bytes) se pinta y *Tools > Radio check* dice «Cold ok» o
  «COLD RAM HIT». Margen de pila 7 900 → 19 172 bytes.
- **Flash y RAM, fase 0 (2.1.18, PR #177; probada en la radio por Manuel el
  2026-12-25: «fase 0 pasa»).** Estudio completo en el Claude Doc «WAVE-X+: estudio para liberar
  flash y RAM» (https://claude.ai/artifact/F7hAKFiEd1ZjUiDkbbVUTa). Hecho: el
  vocoder IMBE de terceros (`src/imbe`) se compila con una sección por función y
  `imbe_init` ya no prepara el codificador, que nadie llama (se codifica con
  `src/mbe/imbe_enc.c`): −20 KB de flash y −3,5 KB de RAM; `voice_codeword_bits`
  una sola vez (en `p25fec.c`); tonos CTCSS / DCS de `tonefind.c` también para
  `ui.c`; `link.ld` ordena `.bss` y `.data` por alineación; `-fno-jump-tables`
  fuera del camino de señal. `tests/imbe_dec_test.c` fija la voz decodificada.
  **Quitados a petición de Manuel (2026-12-25):** la app SCOPE (su barrido sigue
  en `radio.c` para HUNT; su sitio en `apps[]` se conserva, oculto) y el APRS de
  300 bd en HF (*Modem* queda en AFSK 1200 / FSK 4800 / Off; un 3 guardado vuelve
  a AFSK 1200). Resultado: programa 885 416 → 854 044 bytes, flash libre 13,4 →
  44,1 KB, margen de pila 24 → 7 900 bytes. **Siguientes fases del estudio (sin
  empezar):** búferes fríos en la memoria del módem (0x18004F90, 11,8 KB),
  fuentes e iconos en RLE, símbolos APRS y logos a la flash de datos, códec AMBE
  ejecutado desde la flash (hipótesis, +81 KB de RAM).
- **APRS con el squelch abierto (2.1.17, PR #175).** Con
  el squelch abierto en la frecuencia APRS (a 0 o abierto por el ruido) todo
  quedaba en «Channel busy» y no salía ninguna baliza, mensaje ni acuse (Manuel,
  2.1.15). Ahora el squelch abierto solo cuenta sus 3 primeros segundos
  (`aprs_ch_busy`, radio.c); un paquete que oye el módem sigue reteniendo.
  `tests/aprsbusy_test.sh`. **Sin resolver:** por qué se abre el squelch al
  entrar en la app APRS (no se reproduce en el PC; el nivel es el mismo `rv.sq`;
  cambia a *Wide*, filtro 0x43 = 0x4028, y a la ruta de audio del HR_C7000).
- **Tarjeta centrada de estación APRS oída (2.1.17, mismo PR; **vista previa aprobada por Manuel
  el 2026-12-25: «es así como debe de salir»**, no rediseñar).** `aprs_heard_card` sustituye a la tira de arriba: bajo
  la frecuencia, OK abre la ficha, Back cierra, otra tecla cierra y actúa.
  No llamar a `ui_redraw` desde `toast`: desborda la pila.
- **Baliza APRS con una tecla (2.1.16), pedida por Manuel; pendiente de probar en la
  radio.** *Settings > Keys*: «APRS beacon» en SK1, SK2 y las pulsaciones largas de
  SK1, SK2, P1 y P2 (`beacon_manual`; `tests/beaconkey_test.sh`). Sin GPS envía la
  última posición conocida, como P2 en la app APRS. En un canal DMR va a BrandMeister.
- **Ident Morse de VOR/ILS** (`analog.c` `an_cw_nav`, `radio.c` `pump`), rehecho
  tras el PR #170 (que no cabía en la pila). **Probado en la radio por Manuel
  (2026-12-25): identifica con señal débil bajo ruido.** Mismo decodificador en
  `aprs-core` (`src/cwdec.c`): un cambio en uno se lleva al otro.
  La causa de que no decodificara: con la guardia de 121.5 en VFO B (AIR abierta
  por la categoría NAV) la doble escucha apagaba el decodificador; y a ~7 WPM
  empezaba a 20 WPM y leía mal. Ahora decodifica con la guardia, que **espera
  mientras se está en 108-118 MHz**; tonos 970-1070 Hz en bloques de 20 ms, 6-14
  WPM; ident confirmado al oírlo 2 veces (3 si son 2 letras), caduca a los 60 s
  y se borra al cambiar de frecuencia. En el PC: de -3 a -9 dB de S/N (4 kHz).
  Tests `vorcw_test.c` y `vor_test.sh` (camino completo).
- **CW pitch terminado en 50** (2.1.15): faltaban sus tonos en la tabla `coef` de
  `analog.c` y no se decodificaba nada; `tests/cwpitch_test.c`. Probado en la
  radio (2026-12-25), igual que el cambio de VOR y la vuelta de la guardia.
- **RAM: el margen de pila es de unos 24 bytes.** Antes de fusionar, compilar con
  el toolchain C-SKY y pasar `tools/stack_depth.sh`; `make test` no lo mira.
- **Conformidad APRS con `aprs-core` (2.1.14).** El DM-32 está al día con el
  núcleo común: localizador en 180° E, APRS/IL2P/manipulador, PHGR, mensajes
  (`{` no es número; repetido por número + texto) y SmartBeaconing (giro sin
  redondear a mph). Mismos ficheros y vectores que `aprs-core`
  (`tests/aprs.tsv`). **Regla: la lógica APRS no diverge entre equipos; si se
  toca aquí, se toca en `aprs-core` y en el resto.**

- **Lógica del modo marítimo #101** (marvfo.inc): canales por grupo INT/USA/CAN
  en VFO A, guardia en VFO B (CH 16 / DSC 70 / EPIRB 406 / AIS / tri-watch),
  favoritos y scan, ▲▼ cambia canal, Back×2 sale soltando la guardia,
  insignia MARINE. **La lógica está aprobada.**
- **Lógica del modo aeronáutico #104** (air.inc): airband AM con su paso,
  guardia 121.5 en VFO B, insignia AIR, Back×2, VOR/ILS solo escucha.
- **Arreglo AFC en CW de RX #102** (registro 0x73).
- **Repetidores por descarga real** (sin muestras/demos): lista del export del
  usuario en RepeaterBook o de su blob; se quitó `tools/repeaters.csv`. El
  instalador web (`tools/repeaters.html`) lee CSV, CHIRP, Anytone, JSON y el
  **KML** (el del mapa, que fuera de Norteamérica es el que trae coordenadas;
  `kml()` → indicativo, lon/lat, freq de salida, tono de acceso, estado; la
  entrada por salto estándar R1 2 m −600 kHz / 70 cm −1.6 MHz). Probado con el
  KML real de Cádiz; test_repeaters 26/26. **Si se cambia el parser, mantener
  los tests.**
- **Satélites "amateur" operativos** en el instalador web: filtra la base real
  `sats_all.txt` (grupo 'a' + V/U), nombres cortos OSCAR, tope 23.
- **Pantalla del modo marítimo = maqueta aprobada** (PR #155): `mar_cockpit()`
  en marvfo.inc dibuja el home centrado igual que marine_home_approved.jpg
  (grupo+VFO+potencia, CH NN grande centrado, rol, frecuencia, panel B WATCH
  con punto verde + guarding + objetivo, S-meter nativo debajo, pie). Verificado
  con render.
- **Pantalla del modo AIR = maqueta aprobada** (PR #155): `air_cockpit()` en
  air.inc igual que air_home_approved.jpg (AM+rol, freq grande, paso+filtro,
  S-meter, panel VFO B GUARD 121.500, pie). Verificado con render.
- **La app Marine entra DIRECTA al walkie** (PR #160): `case A_MARINE` llama a
  `marvfo_open()`, NO al submenú. Diseño cerrado hace días: los decodificadores
  DSC / 406 corren de fondo con alarma propia, el AIS va en la lista APRS, y la
  **lista de canales (grupos INT/USA/CAN) + selección de guardia con ✱** se
  alcanza desde el walkie con **OK**. No volver a meter un submenú de grupos.
- **Salida limpia de marino/aero/sat** (PR #160): `radio_dual_clear()` restaura
  la VFO B que había antes de abrir la app (no deja la guardia/escucha/enlace);
  la salida redibuja completa (`home_draw`) y `view()` limpia los campos B de
  `rv` cuando no hay B.
- **Teclas del cockpit** (PR #160): AIR `*` = paso 8.33/25 kHz; marino `*` =
  cicla la guardia; P1/P2 = squelch con aviso (no hay pill de SQ en el cockpit).
- **VOR en AIR** (PR #159): decodificador centrado en 1020 Hz en NAV, refresco
  del ident en AM de aire, panel del ident en el cockpit. Shift automático de
  145.800 (antes excluido). El decodificado real de un VOR débil se prueba en el
  equipo.
- **Núcleo APRS revisado** (rama `fix/aprs-nucleo`, en PR, sin fusionar): `aprs_fmt`,
  `il2p` y `cwkeyer` son los mismos ficheros que en `EA7JRS/aprs-core`; un cambio
  aquí se lleva allí y al revés. Los vectores comunes son `tests/aprs.tsv`. Sin
  probar en la radio.
- **docs/dev/ESTADO.md** (este archivo).

> Nota de las insignias: la barra de estado sigue mostrando **"MARINE"/"AIR"**
> (cortas). Los nombres largos **MARITIME/AVIATION** de la maqueta no caben
> junto a los iconos GPS/señal/batería del bar (se cortaban a "MARITI"). Si
> Manuel los quiere completos, habría que quitar un icono del bar en cockpit.

## PENDIENTE
- **Radiosondas RS41 — pendiente de validar (Manuel, 2027-01-02).** GFSK de 4800 Bd en 400–406 MHz, FM: por la toma plana de 24 kHz, como `fsk48.c`. Decodificada en el PC con una grabación real (cabecera, máscara de 64 bytes, bloques con CRC-16: serie, trama, posición ECEF, velocidad). Pantalla propuesta: como la ficha de una baliza de 406 (modelo, subida o caída, rumbo y distancia, altitud, GO TO). Los globos de aficionado con Horus 4FSK (projecthorus/horusdemodlib; sondas recicladas con RS41ng) piden banda lateral: en la DM-32 no; su APRS ya se recibe. Descartados: RS92, DFM17, M20, Tetrapol (cifrado), «Baofeng GMSK» (propietario).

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

## DSC de MF/HF (100 bd, 1615/1785) en el módulo compartido (rama dsc-mfhf)
- `src/dsc.c`: el mismo demodulador y todo el ensamblado DSC (fase, words de 10 bits, ECC) sirven para dos perfiles FSK;
  solo cambian los dos tonos y la longitud de bit. `dsc_mode(hf)`: 0 = VHF canal 70 (1300/2100, 1200 bd, como siempre),
  1 = MF/HF (1615/1785, 170 Hz, 100 bd). Arrays al tamaño máximo (NWMAX 80); por defecto VHF (el DM-32 no cambia nada).
- **Validado con señal real**: g2 (grabación GMDSS de Manuel, DSC de MF/HF) decodifica una llamada real
  «Individual · Safety · estación costera 002191000». Prueba sintética a 100 bd en dsc_test (32/32). C-SKY margen 15524.
- **Para el [[rt880g]]**: el SI4732 recibe HF (DSC 4/6/8/12/16 MHz en rango SW; 2187,5 kHz y NAVTEX 518/490 al límite);
  se sincroniza con `core/sincronizar.sh` y se activa `dsc_mode(1)` al sintonizar en USB una frecuencia DSC. El DM-32 es
  VHF, así que no expone el modo HF (el código queda latente). Pendiente: autocentrado del par de tonos para tolerar el
  BFO (g1/g3 tienen el audio a 835 y 2130 Hz por el receptor con que se grabaron; con sintonía estándar es 1615/1785).
- **Corregido el 2027-01-02: los tonos estaban cambiados.** En M.493 el 1 (estado Y) es el tono bajo, también en MF/HF:
  1615 Hz = 1, 1785 Hz = 0. Iba al revés porque se validó con g2, que es justo la grabación invertida (LSB), y la prueba
  generaba la señal con el mismo error. Ahora salen g1, g3 y una cuarta con llamada y acuse (centradas a 1700 Hz); g2, solo
  al enderezarla. `./build/dsc_test fichero.raw...` lee grabaciones propias (s16le, mono, 8 kHz), que no van al repositorio.
- **NAVTEX**: mismo front-end (100 bd, 1615/1785); back-end SITOR-B a portar de `Navtex.kt` de la app. Siguiente paso.
## TETRA fase 4 — descifrado por red, país y memorias (rama tetra/f4-descifrado, firmware 2.1.29-T5)
- SCK por red guardada en xplus (región nueva LPSJ, XP_TETKEY: 4 redes × 15 B = MCC u16, MNC u16, alg u8, key[10];
  migración desde LPSI; xplus_test pasa). `radio_tetra_key_save/get`, auto-aplica la clave guardada cuando aparece
  una celda con ese MCC/MNC (`tetra_view_now`). El motor de descifrado (tetra_tea) es el de M17Forge, probado aguas arriba.
- País por MCC: tabla completa del Boletín de Explotación UIT-T E.212 1280 (15-XI-2023), 221 países, `src/tetra/mcc.inc`
  generada por `tools/gen_mcc.py` (el PDF de la UIT NO se sube al repo); búsqueda binaria en `radio_tetra_country`.
- Operadores de España (214): `radio_tetra_operator` con las redes que usan TETRA/emcom y las marcas principales
  (ADIF, CTTI, Gobierno Vasco, Defensa, Iberdrola, Endesa, Univ. Málaga, Gen. Valenciana, Puerto de Valencia; Movistar,
  Vodafone, Orange, Yoigo, Euskaltel, DIGI, R, Truphone). La pantalla muestra el operador si se conoce, si no el país.
- Memorias de frecuencia TETRA persistentes (XP_TETMEM, 8 × u32). `radio_tetra_mem/_set`.
- Sin probar en la radio con señal real. Si cambian las reglas de MNC/operadores, actualizar también aquí.

## TETRA fase 5 — roaming por ubicación (rama tetra/f5-ubicacion, sobre la fase 4, firmware 2.1.29-T6)
- `radio_tetra_here(&mcc)`: con el fix de GPS del radio (o la posición tecleada / de memoria, vía `aprs_has_pos`/
  `aprs_my_pos`) devuelve el MCC del país donde estás, eligiendo la caja envolvente más pequeña que contiene el punto
  (así un enclave gana al país que lo rodea). Tabla `src/tetra/mcc_box.inc` (220 países, cajas en centigrados int16),
  generada en PC por `tools/gen_mcc_box.py` a partir de pbakondy/mcc-mnc-list (MCC→ISO), sandstrom/country-bounding-boxes
  (ISO→caja) y mledoze/countries (estados pequeños por centroide+área). Los datos NO se suben al repo.
- Pantalla TETRA (Main): línea «Here: <país> <MCC> <operador>» con la ubicación, y el MCC de la celda decodificada en
  **verde** si coincide con tu país o **ámbar** si estás en roaming. Sin fix: «Here: no GPS fix».
- El «roaming» de M17Forge (medir celdas vecinas que anuncia la red, `tetra_follow`) es otra cosa y ya estaba; esto es
  añadido. Sin probar en la radio. +2,5 KB de flash; margen de pila sin cambios (16104).
## DSC/AIS clase M — hombre al agua (rama dsc-ais-mob-clase-m)
- EN 300 338-6 (DSC clase M, dispositivos MOB). Somos receptor, no baliza MOB: lo útil es reconocer sus señales.
- DSC: la naturaleza 110 «Man overboard» ya se nombraba (`dsc_nature_name`) y alarmaba (`dsc_alarm`); ahora la ventana
  de alerta de una alerta de socorro con esa naturaleza se titula «DSC MAN OVERBOARD» (antes siempre «DSC DISTRESS»),
  como el «AIS MAN OVERBOARD» del lado AIS.
- AIS: `ais_sart` ya marca MMSI 972 = MOB activo y navstat 15 = test. Arreglado: el texto de seguridad (Message 14)
  «MOB OFF» / «MOB CANCEL» (EN 300 338-6 §5.2.1.5) significa que la alerta terminó; antes, al no contener «TEST», se
  tomaba como activo y mantenía la alerta MOB. Ahora OFF/CANCEL → 0 (no activo), TEST → 2, ACTIVE → 1. 3 pruebas nuevas
  en ais_test (28/28). Sin estado por MMSI: una ráfaga activa posterior en la misma secuencia final podría re-alzarla.
