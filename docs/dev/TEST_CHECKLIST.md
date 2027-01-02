<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Manuel - EA7JRS -->

# WAVE-X+ DM-32 — checklist de verificación en radio

Lista por funciones para confirmar en la **radio real** (no en el simulador).
Versión del firmware: **2.1.53**.

**Leyenda:** `- [x]` verificado en la radio y funcionando · `- [ ]` por verificar
(compila y pasa los tests de PC, pero sin confirmar en radio).

> Casi todo el firmware está **compilado y con tests en verde en PC**, pero la
> nota de la release avisa: *nada nuevo probado aún en una radio*. Marca cada
> casilla según lo vayas probando. Lo ya confirmado en tu radio (sesión del
> 2026-12-22/23) va pre-marcado.

---

## Chequeo de recepción con el cable — probado en la radio (2027-01-01)

DM-32UV de sección B con la 2.1.43, *Cable = Debug log* y `tools/traza.py` (EA7JRS; método y cifras en [Sensibilidad §3.4](../es/SENSIBILIDAD.md#34-chequeo-general-con-el-cable-sin-instrumentos)):

- [x] **Debug log, traza**: una línea `fm ...` y una `sinad ...` por segundo; las notas separan los tramos y el resumen sale al acabar (cierra el pendiente de la 2.1.39).
- [x] **Silenciador en 4**: cerrado el 100 % sin antena y con antena en 145,500, 433,500 y 144,800, con 25 a 32 dB de ruido local en 2 m; `quiet` sigue al ruido en menos de un minuto.
- [x] **GPS**: posición 3D, 19 satélites, HDOP 0,6, antena OK (por las frases del módulo).
- [ ] **S-meter de la sección B**: marca −153 / −160 dBm sin antena, unos 25 a 32 dB por debajo de lo posible. Medir con generador (pasos de 10 dB de −120 a −60 dBm, 145,500 y 433,500) y corregir `RSSI_B_DB`. Referencia del fabricante: −122 dBm para 12 dB SINAD, luego suelo hacia −128 dBm; sin el descuento de 36 dB esta radio da −117 / −124 ([Sensibilidad §3.5](../es/SENSIBILIDAD.md#35-lo-que-dice-el-fabricante-como-criterio)).
- [ ] **Sensibilidad en FM contra la cifra del fabricante**: −122 dBm para 12 dB SINAD en 145,500 y 433,500 (generador con tono de 1 kHz, línea `sinad`).
- [ ] **Sensibilidad en FM contra ETSI** (EN 300 086 / EN 301 178, [Sensibilidad §3.7](../es/SENSIBILIDAD.md#37-el-criterio-sinad-de-las-normas-etsi-de-analógico)): `psof` de 20 dB a −107 dBm o menos, con ±1,5 kHz (estrecho) y ±3 kHz (ancho), en 145,500, 156,800 (canal 16) y 433,500.
- [ ] **Frecuencia**: dentro de ±2 ppm (ETSI TS 102 361-1; ±291 Hz en 145,500 y ±867 Hz en 433,500) sin *Freq trim*; anotar el ajuste que la deja a cero.
- [ ] **DMR contra la norma** ([Sensibilidad §3.6](../es/SENSIBILIDAD.md#36-lo-que-pide-la-norma-de-dmr-etsi-ts-102-361)): desviación de la 4FSK y rampa de la ráfaga con una grabación I/Q; *TX limit* de 5 min en un canal DMR (pasa de los 180 s); si la radio contesta `NACK_Rsp` a una función que no tiene.
- [ ] **APRS en 144,800 con la traza**: sin tráfico en la prueba; repetir con una radio que emita balizas y contar `APRS AX.25 +1`.
- [ ] **Repetidor**: nivel y `noise` con señal fuerte, colas, líneas `TX`, y el audio con el *RX DSP* quitado (la prueba de la 2.1.40).
- [ ] **Baliza APRS propia en el registro**: comprobar si deja línea `TX` (parada de 2 s sin explicar en 144,800).

---

## Novedades de la 2.1.53 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [x] **Voz digital en el segmento digital de 2 m** (Región 1): un canal DMR o C4FM en 144,8125, 144,8625 o 144,950 emite (antes «Band plan: Data segment (APRS 144.800)»); el hotspot también. · *verificado, EA7JRS, 2027-01-02*
- [x] **Voice Alert**: con *APRS > Setup > Voice Alert* encendido, PTT en FM en 144,800 emite (otra radio con 136,5 Hz de subtono lo oye si el canal lo lleva); con Voice Alert apagado, sigue «Band plan: …». · *verificado, EA7JRS, 2027-01-02*
- [ ] **Siguen fuera**: voz digital en 144,800 (APRS) y en 144,9625 (guarda), y FM de voz en 144,8125–144,950, con su aviso «Band plan: …».

## Comprobado en la radio el 2027-01-02 (2.1.52, con una RT-880G al lado como receptor)

- [x] **Baliza APRS emitida en AX.25, FX.25 e IL2P**: la RT-880G (0.0.6) la decodifica en los tres y la pone en su lista (`EA7JRS-7 ax25 clean`, `fx25 clean` / `fec`, `il2p fec`). Las radios juntas, con el receptor saturado (+4 a +17 dBm): una ráfaga de seis, sin decodificar. Repetir separadas para contar.
- [x] **MDC-1200 emitido**: la RT-880G enseña la identificación al pulsar.
- [x] **CW con tono de 800 Hz en 2 m**: la RT-880G lo oye limpio en CW y en USB, y el paso fino lo sintoniza.
- [x] **La baliza, por KISS**: el TNC KISS de la RT-880G la saca entera por el cable (75 bytes: posición, altitud y el comentario `WaveX PLUS`).

## Novedades de la 2.1.52 — por verificar en la radio

- [x] **Buscador de tonos**: con un repetidor con CTCSS y alguien hablando, lo encuentra igual que antes; en una frecuencia de DMR o P25 no da ningún tono. · *verificado, EA7JRS, 2027-01-02*

## Novedades de la 2.1.51 — por verificar en la radio

- [x] **121,5 MHz, tono de socorro**: en homing de 121,5, con voz en la frecuencia (o cualquier emisora de AM cercana) no sale *! DISTRESS TONE !*. La prueba positiva, solo con una grabación por el altavoz o en las autopruebas permitidas. · *verificado, EA7JRS, 2027-01-02*
- [ ] **SELCALL, recibir**: tres llamadas seguidas desde otro equipo: cada una sale sola y completa. Cambiar de norma con Arriba / Abajo y volver a recibir.
- [ ] **SELCALL, CCITT y EURO**: enviar y recibir con otro equipo que las tenga.

## Novedades de la 2.1.50 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [x] **AIR, nombre de canal**: en modo aviación con paso 8,33, subir un paso desde 132,000: la pantalla dice 132,005, 132,010, 132,015, 132,030… (antes 132,008, 132,016). · *verificado, EA7JRS, 2027-01-02*
- [x] **AIR, nombre tecleado**: teclear `132010` en la pantalla principal: sintoniza 132,00833 (un canal de 8,33 de la zona se oye limpio) y el paso pasa a 8,33; `132000` pone paso de 25 kHz. · *verificado, EA7JRS, 2027-01-02*
- [x] **AIR, uso de la frecuencia**: 121,500 *Emergency*, 121,750 *Aerodrome surface*, 123,450 *Air to air*, 131,725 *ACARS data*, 108,10 *ILS localizer*, 113,20 *VOR*; una torre o un control, *ATC voice*. · *verificado, EA7JRS, 2027-01-02*
- [x] **AIR, 243,000**: *Military guard* de la lista sintoniza 243,000 en AM, con la cabecera *Military emergency* y 121,5 en el lado B; el ruido de fondo se oye en AM (no FM). · *verificado, EA7JRS, 2027-01-02*
- [ ] **Portadora desplazada** (pendiente del estudio del COIT): en España muchos canales de 25 kHz usan portadoras desplazadas (hasta ±7,5 kHz). Comprobar en un control de área si con el filtro *Auto* (3,0 kHz en 25 kHz) se oye bien o hace falta otro.

## Novedades de la 2.1.49 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [ ] **Icono ALLSTAR**: está en la pantalla de apps (primera página, tras AIR en orden alfabético); OK abre AllStarLink y **Back** vuelve a la pantalla de apps.
- [ ] **Tools**: AllStarLink ya no sale en *Tools*; el marcador DTMF y SELCALL siguen bajo «Send».
- [ ] **Resto de iconos**: siguen todos, una posición más allá desde APRS; la página 3 tiene ahora TOOLS, WIRES-X y ZONES.

## Novedades de la 2.1.48 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [ ] **AllStarLink, pantalla**: el icono **ALLSTAR** abre (en la 2.1.48 estaba en *Tools*); tecleas un nodo, Arriba / Abajo cambian la orden y abajo se ve el texto DTMF (`*3` + nodo, `*2`, `*1`, `*70`, `*81`, `*71`).
- [ ] **AllStarLink, emisión**: en un canal de FM, OK emite la orden (otra radio con decodificador DTMF la muestra igual); en un canal digital avisa *DTMF needs an FM channel* y no emite.
- [ ] **AllStarLink, últimos nodos**: tras enviar a dos nodos, P1 / P2 los recorren; siguen ahí después de apagar y encender.
- [ ] **AllStarLink, códigos**: `#`, cambiar la cifra de *Connect* a 6: la orden pasa a `*6` + nodo; `*` vuelve a la estándar; se conserva al apagar.
- [ ] **Ajustes conservados**: tras instalar, los ajustes propios (memorias de CW, favoritos marinos, memorias TETRA…) siguen como estaban (el registro guardado crece de 413 a 448 bytes).
- [ ] **AllStarLink, con un nodo real** (si hay uno al alcance): `*81` y el nodo dice la hora; conectar y desconectar un nodo.

## Novedades de la 2.1.47 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [ ] **MDC-1200, nombres**: en la pantalla de decodificadores, el ID de otra radio sale con *PTT start* al pulsar y *PTT end* al soltar (como antes).
- [ ] **MDC-1200, otras operaciones**: si hay una radio que las envíe (emergencia, radio check, call alert), cada una sale con su nombre; una desconocida sale como *op XX/YY*.

## Novedades de la 2.1.46 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [ ] **MDC-1200, recepción**: con otra radio que envíe su ID MDC al pulsar y al soltar (otra DM-32 con WAVE-X+ vale), 20 pulsaciones seguidas: las 40 ráfagas salen en pantalla con su ID, *PTT start* y *PTT end*, cada una una sola vez.
- [ ] **MDC-1200, señal floja**: lo mismo con la otra radio lejos o con atenuador, hasta donde la voz aún se entiende: se leen casi todas.
- [ ] **MDC-1200, sin falsos**: 15 minutos en un canal con voz y sin MDC: no aparece ningún ID.
- [ ] **DTMF y Morse igual que antes**: el cambio solo toca MDC.

---

## Novedades de la 2.1.45 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [ ] **DMR, límite de emisión**: con *TX limit* en 5 min, en un canal DMR corta a los 3 min (aviso 10 s antes); en un canal FM sigue cortando a los 5 min. Con *Off* no corta en ninguno.
- [ ] **DMR, «función no disponible»**: otra radio (o el hotspot) pide a nuestro ID algo que WAVE-X+ no tiene: la radio emite una trama corta de respuesta y la otra deja de reintentar. Una llamada privada, una alerta y una comprobación de radio siguen contestándose como antes.
- [ ] **DMR, sin respuestas de más**: en un grupo activo (BrandMeister) durante 15 min la radio no emite sola; con *DMR replies = Off* no contesta nada.

---

## Novedades de la 2.1.44 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [ ] **Debug log, GPS**: con *Cable = Debug log* y `py tools\traza.py COM15`, una línea `gps ...` cada 5 s; bajo cielo abierto pasa de `fix no` a `fix 3D`, `used` y `snr` coinciden con la pantalla de satélites, y con *GPS = Off* `nmea` deja de subir.
- [ ] **Debug log, lo demás igual**: la traza del receptor y el SINAD siguen saliendo como en la 2.1.43.

---

## Novedades de la 2.1.43 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [ ] **Texto con las UV-32, mensaje largo**: un texto de 26 a 50 caracteres llega entero a la otra radio (antes no llegaba).
- [ ] **Texto con las UV-32, mensaje corto**: uno de hasta 25 caracteres llega y se confirma como antes.
- [ ] **Radio check**: el margen de pila («Stack») sube unos 8 KB respecto a la 2.1.42.
- [ ] **Hotspot con Pi-Star / MMDVMHost**: el modo hotspot enlaza y pasa DMR como antes (en el PC: 6 millones de rondas de tramas MMDVM dañadas sin fallo; `make fuzz`).
- [ ] **Modos digitales con señal mala**: M17, NXDN, YSF, D-STAR y P25 con señal débil o cortada: la radio no se cuelga ni se reinicia (en el PC: llamadas dañadas sin fallo de memoria; en P25 puede sonar un instante de ruido).

---

## Novedades de la 2.1.42 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [ ] **Bandas de telefonía móvil cerradas**: con *Wide receive* activado, teclear 850.000 y 880.000 da «Cellular band: no receive»; subiendo con el VFO desde 823.9 MHz salta a 849.0125 (y de 868.9 a 894.0125); 860.000 (entre las dos) se recibe normal.
- [ ] **Resto de la recepción igual**: 145.500, 433.500, banda aérea y 1296 MHz abren y miden como antes.
- [ ] **Emisión**: en Región 1 sigue emitiendo solo en 144-146 y 430-440 MHz; con *TX range > Wide*, como antes.

---

## Novedades de la 2.1.41 — por verificar en la radio

Pasa los tests de PC, el fuzzing y los sanitizadores; sin confirmar en la radio (EA7JRS):

- [ ] **Repetidores lejanos**: con la lista de la web cargada y GPS, un repetidor a más de 2100 km (de otro continente) enseña su distancia real, no «2097 km».
- [ ] **Tonos CTCSS / DCS**: *Tone finder* sigue acertando el tono y el código de una emisora conocida (el detector cambió por dentro, mismo resultado).
- [ ] **Tono lateral de CW y DSP de FM**: suenan igual que en la 2.1.40.
- [ ] **GPS**: fix, velocidad y rumbo normales andando y en coche.

---

## Novedades de la 2.1.40 — por verificar en la radio

Compilada en el PC; sin confirmar en la radio (EA7JRS). Solo afecta a las radios de **sección B** (FD6818B):

- [ ] **FM, audio con el DSP apagado (sección B)**: en VHF y en UHF, con una señal cualquiera y el DSP de FM apagado, ahora se oye por el altavoz (antes solo sonaba con el DSP). Comprobar que no queda flojo (si lo está, subir `audio_rx_gain` al máximo) ni satura/distorsiona (si lo hace, bajarlo un par de pasos).
- [ ] **FM con DSP encendido (sección B)**: sigue sonando bien, sin cambios respecto a antes.
- [ ] **Sección A sin tocar**: en una radio de sección A la FM suena igual que antes.

---

## Novedades de la 2.1.39 — por verificar en la radio

Pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [ ] **CW, velocidad**: con otra emisora o un generador a 5, 9, 11 y 20 palabras por minuto, la cifra de la pantalla cuadra (una arriba o abajo, algo más por encima de 20) y el texto sale entero desde la segunda palabra. Probar 25 y luego 11: antes salía 33.
- [ ] **Tools > DSP now**: *CW pitch* y *CW filter* dicen lo puesto en Ajustes (probar 800 Hz y 500 Hz).
- [ ] **FM comercial, EON**: en una emisora con otras redes salen sus nombres al cabo de un rato; con *RDS traffic* en *Switch*, salta al aviso y vuelve.
- [ ] **Debug log, traza**: con *Cable = Debug log* y `py tools\traza.py COM3`, una línea por segundo; dice `fm`, `am`, `ssb` o `cw` según el modo, y `gain` baja al acercar una portadora en AM. *Tools > Radio check* enseña `gl` y `gain` sin cortar la línea.

---

## Novedades de la 2.1.38 — por verificar en la radio

Núcleo probado (49 comprobaciones) y el simulador enlaza; sin confirmar en la radio (EA7JRS):

- [ ] **SELCALL, enviar** (*Tools > SELCALL*): elige un estándar (CCIR / EEA / ZVEI1 / ZVEI2 / EIA con Up/Down), teclea dígitos y OK los emite en FM; otro equipo con ese mismo estándar los recibe. **Verificar en el aire que las frecuencias 0-9 casan** con un equipo comercial de 5 tonos.
- [ ] **SELCALL, recibir**: con la app abierta en una frecuencia FM, una secuencia de 5 tonos entrante aparece en «Last received». Comprobar el tono de repetición con dígitos iguales seguidos (p. ej. 1122).
- [ ] **SELCALL, A-F y repetición**: si usas un equipo que emplee las letras o el tono de repetición, confirmar que las asignaciones coinciden (varían entre fabricantes; ajustar las tablas de `selcall.c` si hace falta).

---

## Novedades de la 2.1.37 — por verificar en la radio

Compila y pasa los tests de PC (codificador SSDV probado con round-trip contra el decodificador del firmware); sin confirmar en la radio (EA7JRS):

- [ ] **Instalador, imagen propia por SSDV** (*Image to send (SSDV)*): elegir una imagen, tamaño (múltiplo de 16) y calidad, escribirla en la radio; aviso si pasa de **112 paquetes**. Luego en la app SSDV `#` la emite y el **tracker / la app APRS LoRa+ la reciben** (imagen propia, no solo una recibida). Si no la decodifican, invertir la polaridad en `ssdvtx_chunk`.
- [ ] **Chats (MESSAGES > Chats)**: abre los textos DMR como conversaciones (una por persona o grupo de conversación, nombres de la base de IDs); *+ New message* elige destino tecleando el número; al enviar, la burbuja pasa por **Sending / Sent / Not sent**.

---

## Novedades de la 2.1.36 — por verificar en la radio

Compila y pasa los tests de PC; sin confirmar en la radio (EA7JRS):

- [ ] **P25 trunking, denegación / cola**: siguiendo un canal de control P25, cuando el sitio deniega o encola, la pantalla muestra **BUSY** / **QUEUED** junto al canal de control.
- [ ] **P25 trunking, roaming**: al pasar el canal de control a otro sistema, se marca **ROAM** en ámbar (el primer sistema enganchado es el de origen).
- [ ] **Satélites, tipo de transpondedor**: al elegir un lineal (RS-44, FO-29…) arranca en **INV** solo, sin pulsar 1, y al mover el trim la subida va al revés que la bajada.
- [ ] **SSDV, enviar** (`#`): con una imagen en flash (recibida o cargada por el instalador), `#` la emite y el **tracker / la app APRS LoRa+ la reciben**. Si no la decodifican, probar invirtiendo la polaridad de los símbolos (cambio de una línea en `ssdvtx_chunk`).
- [ ] **SSTV, foto cargada**: con una foto puesta por el instalador (*Picture to send*), en SSTV `*` llega a **«Loaded picture»** y se emite; el splash de bienvenida no cambia.

---

## Recepción APRS y ficha de estación — probado en la radio (2026-12-28)

Confirmado en la DM-32 real recibiendo APRS en 144.800 MHz con fix de GPS (EA7JRS, 2026-12-28):

- [x] **Recepción y decodificado APRS**: una baliza recibida entra en la lista de estaciones y abre su ficha (cierra el pendiente «Recepción APRS» de la 2.1.27). Ejemplo: `EA1IQF-9`, símbolo *Van*, comentario `/Bolboreta.`
- [x] **Ficha de estación**: muestra indicativo, tipo/símbolo, **distancia y rumbo** desde la posición propia (p. ej. `761.5 km  2 N`), comentario, última vez y nº de veces (`Last 11:33 x1`), con las acciones *OK: msg · #: GO TO · \*: al grupo*.
- [x] **Ruta en la ficha (línea *Heard*)**: dice **`direct`** si la trama llegó directa, o **el digipeater** por el que entró si llegó repetida (campo `via`). Verificado con una estación directa (`EA1IQF-9`, `direct AX.25`) y con estaciones digipeteadas.
- [x] **GPS con fix**: icono verde en la barra; la distancia y el rumbo salen desde la posición del equipo.

> La cadena completa de digis (`DIGI1*,WIDE2-1`) y «cómo llegó» (quién emitió, qué digis repitieron, desde quién se oyó) están en la vista **2:pkt** de la ficha.

---

## 0. Novedades de la 2.1.29
- [x] **APRS en FM estrecha**: con *Width* en estrecho, la baliza manual desde la app (P2) sale con 1,65 a 2,0 kHz de pico, limpia (W3 1,97, W7 1,65 kHz), 6 de 6 tramas: firmware `2.1.28-W3` / `W7` (EA7JRS, 2026-12-26) · *2.1.29*
- [x] **APRS en FM ancha**: ~2,85 kHz de pico, 6 de 6 tramas: firmware `2.1.28-W3` (EA7JRS, 2026-12-26) · *2.1.29*
- [x] **Silenciador en estrecho**: la app APRS no deja entrar ruido con el squelch del VFO y sigue recibiendo balizas de otras estaciones: firmware `2.1.28-W7` (EA7JRS, 2026-12-26) · *2.1.29*
- [ ] **Una baliza automática desde el VFO en FM estrecho** sale igual que la manual · *2.1.29*

## 0b. Novedades de la 2.1.28
- [x] **Flash rápida**: arranca y *Codec test* dice `FAST`; arranque y menús más fluidos: firmware `2.1.27-F4B` instalado y probado (EA7JRS, 2026-12-26) · *2.1.28*
- [x] **Flash lenta con SK2**: encender con SK2 pulsado deja `slow: SK2 held`; DMR y M17 salen igual: firmware `2.1.27-F4D` (EA7JRS, 2026-12-26) · *2.1.28*
- [x] **CW limpio**: grabado con el SDR, sin bandas del tono local por encima del ruido de la radio: firmware `2.1.27-F4E` (EA7JRS, 2026-12-26) · *2.1.28*
- [x] **APRS 1200 a ~3 kHz**: grabado con el SDR, picos 2,8-2,9 kHz, 6 de 6 tramas decodificadas: firmware `2.1.27-F4L` (EA7JRS, 2026-12-26) · *2.1.28*
- [ ] **Reinstalar desde el instalador** con la flash rápida activa: la radio arranca después sin quitar la batería · *2.1.28*
- [ ] **FM con micrófono** suena como antes (los arreglos de CW y APRS tocan registros de modulación) · *2.1.28*

## 0c. Novedades de la 2.1.27
- [x] **Ajustes de APRS en *Settings > APRS***: el grupo abre la lista completa; cambiar una fila y *Back* vuelve a *Settings* con el VFO donde estaba: firmware `2.1.25-S2` instalado y probado («los 7 puntos ok», EA7JRS, 2026-12-26) · *2.1.27*
- [x] **Tecla `9` en la app APRS**: sale el aviso «APRS setup is in Settings > APRS»: firmware `2.1.25-S2` instalado y probado («los 7 puntos ok», EA7JRS, 2026-12-26) · *2.1.27*
- [x] **TX visible en APRS**: al enviar una baliza, LED rojo y «TX APRS 144.8000» en el inicio: firmware `2.1.25-S2` instalado y probado («los 7 puntos ok», EA7JRS, 2026-12-26) · *2.1.27*
- [x] **Baliza CW / zorro / ARTS**: arrancado con `*` y OK, al salir de la app Morse dice «... stopped» y no emite más; tras apagar y encender sigue parado: firmware `2.1.25-S2` instalado y probado («los 7 puntos ok», EA7JRS, 2026-12-26) · *2.1.27*
- [x] ***Radio check***: se ven enteras las tres últimas líneas (Codec, Settings, Auto TX): firmware `2.1.25-S2` instalado y probado («los 7 puntos ok», EA7JRS, 2026-12-26) · *2.1.27*
- [ ] **Auto TX con una emisión que no sea APRS**: tras una emisión que la radio haga sola (señales de la emergencia EAI, baliza CW con la app Morse abierta, PTT desde el PC), *Radio check* la nombra en naranja con su frecuencia · *2.1.27*
- [x] **Recepción APRS**: con una baliza recibida en 144.800 la estación aparece en la lista y su ficha (verificado el 2026-12-28, ver la sección de arriba) · *2.1.27*
- [ ] **Instalador, satélites**: al escribir los satélites no sale `AMSAT: Failed to fetch` · *2.1.27*

## 0d. Novedades de la 2.1.26
- [ ] ***CW filter* con otras notas**: con *CW pitch* en 400 o en 900 Hz, *CW filter* de 100 Hz suena tan estrecho como con 700 Hz (antes, más estrecho con notas graves y más ancho con agudas) · *2.1.26*

## 0e. Novedades de la 2.1.25
- [ ] **IL2P+CRC entre dos equipos**: con *FEC* en *IL2P+CRC*, la baliza del DM-32 la lee un tracker APRS LoRa+ (FSK 4800) o Dire Wolf (AFSK 1200), y el DM-32 lee las de un tracker con firmware anterior · *2.1.25*

## 0f. Novedades de la 2.1.24
- [ ] **APRS 1200 con señal floja**: en 144,800 con estaciones lejanas o con el silenciador abierto, entran las mismas tramas o más que con la 2.1.23, y ninguna con texto o indicativo raro · *2.1.24*
- [ ] **APRS FSK 4800**: se reciben igual que antes las tramas de un tracker APRS LoRa+ (AX.25, FX.25 e IL2P) · *2.1.24*

## 0g. Novedades de la 2.1.23
- [x] **Baliza CW / zorro / ARTS**: elegir el modo en *CW keyer > Down* no emite nada; `*` pregunta *Start ...?* y OK lo arranca; la barra de estado muestra BCN / FOX / ARTS; `*` lo para; cambiar de modo lo para; tras apagar y encender sigue en marcha con su aviso; `#` envía una vez: firmware `2.1.23-T1` instalado y probado («ok pasa», EA7JRS, 2026-12-26) · *2.1.23*
- [ ] **Tras actualizar**, un modo que estaba activo aparece parado («Not started») · *2.1.23*

## 0h. Novedades de la 2.1.22
- [x] **APRS 1200 con audio flojo, hemisferio en minúsculas, GPS en crudo y arreglo de FSK 4800** (PR #176): firmware `2.1.22-T1` instalado y probado (EA7JRS, 2026-12-26) · *2.1.22*
- [x] **P25 fase 2 enganchado al trunking** (PR #182): firmware `2.1.21-P2` instalado y probado, lo demás sigue igual (EA7JRS, 2026-12-26) · *2.1.22*
- [ ] **P25 fase 2 con una señal real**: en un sistema troncal con canales TDMA, *DV > P25 trunking* sigue una llamada de fase 2 y se oye; grupo y llamante en pantalla · *2.1.22*

## 0i. Novedades de la 2.1.21
- [x] **Símbolos APRS en la flash de datos (fase 3)**: sin el paquete, aviso al abrir APRS y listas sin símbolo; tras *Connect to WAVE-X+*, símbolos en lista, mapa, tarjeta y *Your symbol*; About sin logo (EA7JRS, 2026-12-25: «esta fase también ha pasado») · *2.1.21*

## 0j. Novedades de la 2.1.20
- [x] **Gráficos (fase 2)**: textos e iconos iguales en todas las pantallas (EA7JRS, 2026-12-25: «ha pasado») · *2.1.20*
- [ ] **Satélites (PR #179)**: el instalador escribe los marcados con sus frecuencias; en un pase de la ISS, *ISS APRS* > OK > P2 y ver el indicativo propio «via RS0ISS» · *2.1.20*

## 0k. Novedades de la 2.1.19
- [x] **RAM fría (fase 1)**: búferes del bucle principal en la memoria del módem; *Tools > Radio check* dice «Cold ok» (EA7JRS, 2026-12-25: «la fase 1 pasa») · *2.1.19*

## 0l. Novedades de la 2.1.18
- [x] **Fase 0 de flash y RAM** (codificador IMBE fuera, SCOPE y APRS de 300 bd quitados): probada en la radio (EA7JRS, 2026-12-25: «fase 0 pasa») · *2.1.18*

## 0m. Novedades de la 2.1.17
- [ ] **Balizas automáticas** (intervalo fijo y Smart) con la app APRS abierta y con el VFO en otra frecuencia: salen a su hora · *2.1.17*
- [ ] **Tarjeta centrada de estación oída** en el VFO: OK abre la ficha, Back cierra, otra tecla cierra y actúa · *2.1.17*
- [ ] **Squelch al abrir la app APRS**: ¿entra ruido? Comparar con el VFO en 144.800 y *Width = Wide* · *2.1.17*

## 0n. Novedades de la 2.1.16
- [ ] **Instalador de VOR** (`vor.html`): descarga, filtro por países y km, y envío a la radio · *2.1.16*
- [ ] ***AIR > OK > Near VOR***: los cercanos en orden, distancia y rumbo creíbles; OK sintoniza · *2.1.16*
- [ ] **Tarjeta**: nombre, distancia y rumbo al confirmarse el ident · *2.1.16*
- [ ] **Baliza con una tecla** (*Settings > Keys > P2 hold = APRS beacon*): sale en 144.800 y la radio vuelve a su frecuencia · *2.1.16*
- [ ] ***Back* desde las listas de AIR y Marine**: sin restos en pantalla · *2.1.16*

## 0o. Novedades de la 2.1.15
- [x] **Ident de un VOR** leído y confirmado con señal débil bajo ruido (EA7JRS, 2026-12-25) · *2.1.15*
- [x] **Cambiar de VOR** borra el ident anterior · *2.1.15*
- [x] **Salir a 118 MHz o más**: vuelve la tarjeta y la guardia de 121.500 · *2.1.15*
- [x] **CW con *CW pitch* de 650 o 750 Hz**: el decodificador lee · *2.1.15*

## 0p. Novedades de la 2.1.14 (por verificar en radio)

Conformidad APRS con `aprs-core` (sin cambios de pantalla; se verifica con tramas reales, no a ojo):
- [ ] **Localizador correcto en 180° E** (una estación en el antimeridiano da el locator bien) · *2.1.14*
- [ ] **APRS / IL2P / manipulador al día con `aprs-core`** (recepción y decodificado como el tracker/iGate; mismos vectores) · *2.1.14*
- [ ] **PHGR**: la tasa se lee solo con su barra (comentario PHGR bien interpretado) · *2.1.14*
- [ ] **Mensaje con `{` en el texto** no se confunde con el número de secuencia · *2.1.14*
- [ ] **Mensaje repetido** se reconoce por número **y** texto (no se cuela un duplicado con otro texto) · *2.1.14*
- [ ] **SmartBeaconing**: el giro a baja velocidad baliza sin saltos (sin redondeo a mph enteras) · *2.1.14*

## 0q. Novedades de la 2.1.13 (por verificar en radio)
- [ ] **App MARINE entra directa al walkie** (sin submenú); pantalla como la maqueta (CH grande, B WATCH, S-meter nativo) · *2.1.13*
- [ ] **App AIR entra directa a la cabina**; pantalla como la maqueta (AM+rol, freq grande, VFO B GUARD 121.500) · *2.1.13*
- [ ] **Marino ✱ cicla la guardia** (CH 16 / DSC 70 / EPIRB 406 / AIS / tri); **AIR ✱ cambia el paso 8,33 / 25 kHz** (ya no alterna VFO B) · *2.1.13*
- [ ] **P1/P2 abren/cierran el squelch** en marino y AIR, con aviso en pantalla (P1 hasta 0 = abierto) · *2.1.13*
- [ ] **Salir de marino/aero/sat deja VFO B limpio** (vuelve a como estaba; no queda la guardia/escucha/enlace) y sin restos de pantalla · *2.1.13*
- [x] **Ident VOR/ILS**: en NAV (108–118 MHz) la identificación Morse (1020 Hz) sale del ruido y se muestra en la cabina · *2.1.13*
- [ ] **145.800 coge el desplazamiento automático** (−600 kHz) con *Auto offset* en Región 1 · *2.1.13*
- [ ] **Instalador: repetidores desde el KML de RepeaterBook** (con coordenadas); salen tus repetidores cercanos ordenados por distancia · *2.1.13*
- [ ] **Instalador: satélites «amateur» operativos** con nombres cortos (RS-44, SO-50, ISS…) · *2.1.13*

## 1. Arranque y sistema
- [x] Arranca, pantalla, teclas (incl. SK1, SK2, PTT)
- [ ] GPS (fix, satélites), batería, reloj y zonas horarias (con horario de verano)
- [ ] **GPS estable con la pantalla activa** (sin pérdida de fix al redibujar; el anillo vacía el FIFO) · *2.1.12*
- [ ] Temas (incl. Outdoor y Auto día/noche), patrones de LED (con parpadeo en reposo)
- [ ] **Tema Auto día/noche cambia al orto/ocaso real** (≤20 s), no desfasado en pantallas cargadas · *2.1.12*
- [ ] Idioma (EN/ES/CA/PT/FR/IT/DE) y pantalla de bienvenida
- [ ] Ajustes que sobreviven al apagado (sector propio; migración `xplus` hasta `LPSI`)
- [ ] Bloqueo de teclado (una tecla mantenida bloquea/desbloquea)
- [ ] Radio check: sección RF, señal/SNR, flash, codeplug, calibración, versión

## 2. FM
- [ ] Recepción FM en ambas secciones (A clásica, B nueva); medidor de señal
- [ ] Silenciador (apertura por ruido; P1/P2 ajustan y se guardan)
- [ ] Transmisión FM con calibración de fábrica: Low ~1 W, Mid ~5 W, High máx.
- [ ] CTCSS (51 tonos) y DCS (104 códigos, N/I) en TX y RX; cola DCS
- [ ] Offsets (±600k, 1.6M, 3M, 5M, 7.6M, 12M, personalizado) y ARS automático
- [ ] Ráfaga 1750 Hz (SK1 transmitiendo), roger beep (Off/On/Long/Low/Melody)
- [ ] Límite de transmisión (TOT) y bloqueo por canal ocupado (Busy lock)
- [ ] Escaneo, escucha dual (dual watch)
- [ ] Banda aérea siempre AM (solo recepción)

## 3. Voz digital (RX y TX)
- [ ] DMR Tier II: RX y TX, grupos, llamadas privadas, ID del llamante, CC, timeslot
- [ ] DMR texto: lectura y ACK (ETSI/Motorola/WaveX); DMR replies, formato de texto
- [ ] P25 Fase 1: recepción (y transmisión); el scan pasa cifrado, voz cifrada muteada
- [ ] NXDN 4800 / 9600: recepción
- [ ] YSF/C4FM: recepción (desviación ancha + preámbulo)
- [ ] M17 y D-STAR: recepción y transmisión
- [ ] dPMR: recepción (ID llamante/llamado)
- [ ] Códec de voz (AMBE) del firmware de fábrica Baofeng (lo añade el instalador)

## 4. DMR avanzado
- [ ] Roaming (Off/On/Keep TG, Roam below, Roam after, Roam now = SK2)
- [ ] Reflectors: comandos D-STAR / M17 / P25 / NXDN / YSF / DMR gateway
- [ ] Encryption rechazado en bandas de aficionado de la Región 1 (si se conoce la región)

## 5. SSB y AM (recepción)
- [ ] Recepción SSB (USB/LSB; **SK2** recorre DSB/USB/LSB)
- [ ] **SSB offset** (1500/1200/1000/800/500/0 Hz; 0 = portadora en el dial) · *nuevo 2.1.8*
- [ ] SSB step (10/100/1000 Hz); filtros SSB/AM (1.7/2.5/3.0 kHz)
- [ ] Recepción AM (banda aérea)

## 6. CW (modo A1A)
- [x] **Modo CW**: portadora keyada (A1A), recepción 700 Hz bajo el dial
- [x] **Palas P1/P2** (o SK1/SK2) manipulan en el segmento CW del plan de banda
- [x] **Llave externa / PTT del accesorio** (External key = Straight) manipula CW · *2.1.10*
- [x] **Sidetone en CW practice** (altavoz interno)
- [ ] **Sidetone durante la emisión real** (oír la nota al manipular) · *pendiente 2.1.12*
- [ ] Keyer de memorias CW (4 memorias, 1-4 envían, {CALL}/{LOC}/{VBAT}) · *2.1.7*
- [ ] CW weight (2.5–4.5), CW auto space (ACS) · *2.1.7*
- [ ] SPOT y ZIN (zero-beat) como acciones de tecla · *2.1.7*
- [ ] CW pitch (300–1000 Hz) y CW filter (50–500 Hz) · *2.1.7*
- [ ] **CW offset** (ajuste del tono RX al pitch; el decodificador sigue al pitch) · *2.1.7*
- [ ] Baliza CW, zorro (fox) y ARTS
- [ ] CW sidetone (Off/Low/Mid/High), CW break-in, CW practice

## 7. APRS
- [ ] Decodificación (posición, distancia, indicativo), balizas propias (My beacon)
- [ ] Group watch: dentro/fuera de alcance, radar, ping/poll, man down, emergencia
- [ ] Mapa APRS; QSY; temas APRS+
- [ ] APRS por satélite (145.825, ARISS), Japón 1200, Corea del Sur
- [ ] **Baliza APRS 1200: el micro va silenciado** (no cuela audio de la sala en la emisión) · *2.1.12*
- [ ] Packet sound

## 8. Satélites
- [ ] Lista ordenada por próximo paso; aviso si los datos orbitales son viejos
- [ ] Paso: orto/ocaso a 2 s, pico a 30 s, azimuts, duración
- [ ] Páginas: sky (cielo), pointing (puntería estilo APRS LoRa+)
- [ ] Doppler en ambos enlaces; ajuste fino; tono 74.4 Hz (arma SO-50)
- [ ] Carga de TLE: en vivo desde CelesTrak **o** desde fichero local · *nuevo 2.1.8 (instalador)*

## 9. Pager / radiomensajería
- [ ] POCSAG (Pager): DAPNET 439.9875 y frecuencia propia
- [ ] FLEX 1600 bps (P2000), filtro por capcode, Pager mode y Page alert

## 10. SSTV
- [ ] Transmisión: Robot 36/72, Martin M1/M2, Scottie S1/S2 (VIS, indicativo en barra y Morse)
- [ ] Recepción: arranca por el código VIS; mantiene FM mientras está abierta

## 11. Herramientas de señal
- [ ] Hunt (6 señales más fuertes, atenuador)
- [ ] VOR (más cercanos, sintonía, ident, radial desde GPS)
- [ ] Tone finder (CTCSS/DCS del audio)
- [ ] Freq counter (experimental)
- [ ] DTMF dialer (envío por aire, 10 memorias, EchoLink)
- [ ] **SELCALL 5-tone** (*Tools > SELCALL*): estándares CCIR/EEA/ZVEI1/ZVEI2/EIA; envío en FM y decodificación en vivo; verificar en el aire que las frecuencias 0-9 casan con un equipo comercial, y las A-F / tono de repetición
- [ ] **AllStarLink** (icono **ALLSTAR**): órdenes DTMF a un nodo (`*3` / `*2` / `*1` + nodo, `*70`, `*81`, `*71`); últimos 8 nodos con P1 / P2; códigos con `#`; contra un nodo real cuando haya uno al alcance.

## 12. Meteorología
- [ ] Weather: alertas SAME (hasta 4 condados), página de alertas
- [ ] Canales NOAA con S-meter; vigilancia 1050 Hz
- [ ] Meteorología APRS

## 13. Audio
- [ ] Mic TX (FM y digital por separado), FM RX gain, RX AGC y RX gain digital
- [ ] Roger (Off/On/Long/Low/Melody) y nivel
- [ ] RX DSP (Clean, Notch, NR, NR2), DSP AGC, Blanker
- [ ] Soft mute (FD6818), scrambler (inversión de voz)
- [ ] **Aviso "Mic TX" solo en voz digital** (ya no salta en CW) · *2.1.9*
- [ ] Medidor de micro al transmitir en digital

## 14. Accesorios (conector K1)
- [x] **TX con el PTT del microauricular** (jack 3,5 mm = Mic/PTT)
- [x] **RX por el altavoz del microauricular** (FM)
- [x] **Manipulación CW con el PTT del accesorio** (External key = Straight)
- [ ] Nota de CW por el altavoz del micro durante la emisión · *pendiente 2.1.12*
- [ ] Lectura en vivo PIN_PTT y ADC 0-7 en Radio check (diagnóstico de cableado)

## 15. Teclas de la barra superior / navegación
- [ ] Insignias de modo (**AIR**, **MARINE**, etc.) sin recortes · *2.1.8*
- [ ] SK1 recorre modos; SK2 roam/lado; Settings > Keys (acciones por tecla)
- [ ] Marina (Marine CH) y aeronáutica (Air) abren directas al modo · *2.1.7*

## 16. Repetidores y canales
- [ ] App de repetidores: lista indicativo + distancia; OK sintoniza en el VFO · *2.1.7*
- [ ] Zonas y canales del codeplug; zona WaveX; memorias (Save VFO)
- [ ] Carga de repetidores desde la web (más cercanos por GPS)

## 17. Transmisión y seguridad
- [ ] High power Full / 5 W; nunca 406.0–406.1 MHz; rango de fábrica a 470 MHz
- [ ] Plan de banda IARU por región (Auto desde GPS o fijado)
- [ ] Ciclo de trabajo 50 % en 6 min para emisiones automáticas
- [ ] **Tono/CW autogenerado (baliza CW, fox, ARTS, EAI/SOS) sale en FM en un canal digital** (se oye, no va por el vocoder) · *2.1.12*
- [ ] Freq trim en pasos de 0.1 ppm

## 18. Instalador / web / codeplug
- [ ] Instalador web (Chrome/Edge): flashear, firmas, OTA
- [ ] Códec de voz desde un firmware Baofeng propio
- [ ] Bases de datos (DMR IDs, repetidores, satélites) por país/cercanía
- [ ] Editor de zonas/canales en la web (import CHIRP/CSV)

---

### Notas
- El grupo **CW y accesorios** (sección 6 y 14) es lo trabajado y confirmado en la
  sesión del 2026-12-22/23; el resto del firmware está compilado y con tests en PC.
- Lo único **pendiente conocido**: el *sidetone durante la emisión real de CW*
  (monitor por el altavoz al manipular), reservado para la 2.1.11.
- Para medir niveles del jack de accesorios: *Tools > Radio check* muestra el
  escáner de ADC (0-7) y el estado de la línea PIN_PTT en vivo.
