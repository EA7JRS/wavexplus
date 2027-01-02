# WAVE-X+ 2.1.53 · release notes · notas de la versión

*WAVE-X+ for the Baofeng DM-32, derived from WaveX. Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

Files · Ficheros: `wavexplus-dm32-2.1.53.bin`, `wavexplus-dm32-2.1.53-baofeng.bin` and the installer `wavexplus-dm32-2.1.53-installer.html` (open it in Chrome or Edge · ábrelo en Chrome o Edge), or https://ea7jrs.github.io/wavexplus/.

> Built and checked on the PC (tests and simulator); 2.1.29, 2.1.28, 2.1.27, 2.1.23, 2.1.22, 2.1.21, 2.1.20's fonts and icons, 2.1.19 and 2.1.18 were tried on a radio by EA7JRS; 2.1.32's APRS receive (an APRS beacon decoded at 350 km) and CW transmit and receive with the trackers, and 2.1.31's AM squelch fix (issue #212), were confirmed on a radio by EA7JRS and a tester; 2.1.32's weak-signal margin figures are from the PC, M17 EOT end and M17 packet receive, 2.1.30's TETRA, DSC man-overboard and MF/HF DSC, 2.1.26, 2.1.25, 2.1.24, 2.1.22's P25 Phase 2 receive (no signal to try it with), the satellites of 2.1.20 and what is new in 2.1.17 and 2.1.16 have not been tried on a radio yet. The ~0.5 W level is an estimate (not measured), and the AM filter Auto and the new DSP are experimental. · Compilado y comprobado en el PC (pruebas y simulador); la 2.1.29, la 2.1.28, la 2.1.27, la 2.1.23, la 2.1.22, la 2.1.21, las fuentes e iconos de la 2.1.20, la 2.1.19 y la 2.1.18 los probó EA7JRS en la radio; la recepción APRS (una baliza APRS decodificada a 350 km) y el CW (TX y RX) con los trackers de la 2.1.32, y el squelch de AM de la 2.1.31 (issue #212), se confirmaron en la radio (EA7JRS y un probador); las cifras de margen de señal débil de la 2.1.32 son del PC, el fin de llamada M17 por EOT y la recepción de paquetes M17 de la 2.1.31, lo nuevo de la 2.1.30 (TETRA, hombre al agua DSC y DSC de MF/HF), la 2.1.24, la 2.1.25, la 2.1.26, la recepción de P25 fase 2 de la 2.1.22 (no hay señal con la que probarla), los satélites de la 2.1.20 y lo nuevo de la 2.1.17 y la 2.1.16 aún no se han probado en una radio. El nivel de ~0,5 W es una estimación (sin medir), y el filtro de AM Auto y el DSP nuevo son experimentales.

## 2.1.53

**English**

Built and checked on the PC (tests; the firmware built with the radio's compiler); not tried on a radio yet.

- **Fix: digital voice on 144.8125–144.950 MHz (Region 1).** The radio refused DMR, C4FM, D-STAR… in the 2 m digital communications segment ("Band plan: Data segment (APRS 144.800)"): it took data only. The IARU Region 1 plan puts the digital voice gateway channels there (144.8125, 144.8250, 144.8375, 144.8500 and 144.8625), so digital voice now goes out across the segment, also from a hotspot (an unattended station). Not on the APRS channel (144.800) nor on 144.9625, which sits in the guard between segments; FM voice stays out. From 144.975 up (repeater inputs) it already could.
- **Fix: FM voice with Voice Alert on the APRS frequency.** With *APRS > Setup > Voice Alert* on, pressing PTT on 144.800 to talk gave "Band plan: Data segment (APRS 144.800)". Voice Alert is exactly that: a short FM voice call on the APRS frequency, with the Voice Alert sub-tone, to whoever is in simplex range. It now goes out, with Voice Alert on, on the radio's APRS frequency, on 144.800 and on 144.390 (Region 2); the operator's voice only, not what the radio sends by itself, and FM only. With Voice Alert off, as before. For the other station to open, the channel or VFO has to carry the Voice Alert sub-tone on transmit (136.5 Hz in Region 1, 100.0 Hz in Region 2).

**Español**

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **Corrección: voz digital en 144,8125–144,950 MHz (Región 1).** La radio no dejaba emitir en DMR, C4FM, D-STAR… en el segmento de comunicaciones digitales de 2 m («Band plan: Data segment (APRS 144.800)»): solo admitía datos. El plan de la IARU Región 1 pone ahí los canales de pasarela de voz digital (144,8125, 144,8250, 144,8375, 144,8500 y 144,8625), así que ahora la voz digital se emite en todo el segmento, también desde un hotspot (estación sin operador). No en el canal de APRS (144,800) ni en 144,9625, que queda en la guarda entre segmentos; la FM de voz sigue fuera. De 144,975 en adelante (entradas de repetidor) ya se podía.
- **Corrección: voz en FM con Voice Alert en la frecuencia de APRS.** Con *APRS > Setup > Voice Alert* encendido, pulsar el PTT en 144,800 para hablar daba «Band plan: Data segment (APRS 144.800)». Voice Alert es justo eso: una llamada corta de voz en FM en la frecuencia de APRS, con el subtono de Voice Alert, para quien está en alcance simplex. Ahora sale, con Voice Alert encendido, en la frecuencia de APRS de la radio, en 144,800 y en 144,390 (Región 2); solo la voz del operador, no lo que la radio emite sola, y solo FM. Con Voice Alert apagado, como antes. Para que la otra estación abra, el canal o el VFO ha de llevar el subtono de Voice Alert en emisión (136,5 Hz en la Región 1, 100,0 Hz en la Región 2).

## 2.1.52

**English**

Built and checked on the PC (tests and real recordings); not tried on a radio yet.

- **Tone finder: fewer false tones on digital signals.** *Tools > Tone* gave a CTCSS tone for P25, Tetrapol, radiosondes, packet, Morse or DTMF. A tone now has to stand alone below 255 Hz, and a weak one has to last three seconds. Checked with 40 real recordings: it still reads the real 173.8 Hz one; POCSAG and one proprietary GMSK signal can still give a tone.

**Español**

Comprobada en el PC (pruebas y grabaciones reales); sin probar aún en la radio.

- **Buscador de tonos: menos tonos falsos con señales digitales.** *Tools > Tone* daba un CTCSS con P25, Tetrapol, radiosondas, packet, Morse o DTMF. Ahora el tono ha de estar solo por debajo de 255 Hz, y uno débil ha de durar tres segundos. Comprobado con 40 grabaciones reales: la de 173,8 Hz se sigue leyendo; POCSAG y una señal GMSK propietaria aún pueden dar un tono.

## 2.1.51

**English**

Built and checked on the PC (tests and real recordings); not tried on a radio yet.

- **121.5 MHz distress tone: no more false alarms.** *! DISTRESS TONE !* (Distress beacons > homing) also came up with speech, Morse, 5-tone calls and packet. It now looks at the shape of the sweep (down little by little, back up at once) or, with noise, at its steady rhythm, for a whole second. Checked with 21 real recordings: only the beacon sets it off, and with noise it is still found down to 3 dB of signal to noise.
- **SELCALL: clean receive.** Each call is shown on its own (they used to pile up: 91672, 9167291672...), noise no longer adds digits, sequences under three digits are ignored, and Up / Down now also change the standard being received (the receiver stayed on the first one).
- **SELCALL: CCITT and EURO** standards. Checked with recordings of 9 1 6 7 2 in CCIR, EEA, EIA, CCITT and EURO; CCITT's 0, 3, 4, 5, 8 and repeat tones are not checked yet.
- **MF / HF DSC** (shared module, not used by the DM-32): the two tones were swapped.

**Español**

Comprobada en el PC (pruebas y grabaciones reales); sin probar aún en la radio.

- **Tono de socorro de 121,5 MHz: sin falsas alarmas.** *! DISTRESS TONE !* (Distress beacons > homing) salía también con voz, Morse, llamadas de 5 tonos y packet. Ahora mira la forma del barrido (baja poco a poco y vuelve arriba de golpe) o, con ruido, su ritmo constante, durante un segundo entero. Comprobado con 21 grabaciones reales: solo salta con la radiobaliza, y con ruido la sigue encontrando hasta 3 dB de señal a ruido.
- **SELCALL: recepción limpia.** Cada llamada sale sola (se acumulaban: 91672, 9167291672...), el ruido ya no añade cifras, las secuencias de menos de tres cifras no se muestran, y Arriba / Abajo cambian también la norma que se recibe (el receptor se quedaba en la primera).
- **SELCALL: normas CCITT y EURO.** Comprobado con grabaciones de 9 1 6 7 2 en CCIR, EEA, EIA, CCITT y EURO; los tonos 0, 3, 4, 5, 8 y de repetición de CCITT están sin comprobar.
- **DSC de MF/HF** (módulo compartido, la DM-32 no lo usa): los dos tonos estaban cambiados.

## 2.1.50

**English**

Built and checked on the PC (tests; the firmware built with the radio's compiler); not tried on a radio yet.

- **AIR: 8.33 kHz channel names.** On 8.33 kHz the tower and the charts give the channel name, not the frequency: 132.010 is on 132.00833. The AIR screen now shows the name (132.008 before), and a name typed on the home screen goes to its real frequency: 132.005 → 132.000, 132.010 → 132.00833, 132.015 → 132.01667. Before, 132.005 tuned 5 kHz off the carrier, outside the AM filter. In aviation mode the step follows the name, as in an aircraft's radio: a 25 kHz name (132.000) sets the 25 kHz step and filter; an 8.33 one, the 8.33 ones.
- **AIR: what the frequency is for.** The header says what the tuned frequency is used for, after ICAO Annex 10: *Emergency*, *Emergency guard band*, *Aerodrome surface*, *SAR auxiliary*, *Air to air*, *National voice*, *ATC voice*, *ACARS data*, *Data link (VDL)*, *ILS localizer* (odd tenths of 108–111.975) or *VOR*.
- **AIR: 243.000 MHz** (*Military guard*), the military emergency frequency and the beacons' second one, UHF AM, receive only. The 225–400 MHz military band counts as aviation mode, with 121.5 watched on side B.
- Source: COIT's study "Elementos técnicos para la gestión de frecuencias en espacios complejos: entornos aeronáuticos" (2009) and EUROCONTROL's 8.33 kHz guide.

**Español**

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **AIR: nombres de canal de 8,33 kHz.** En 8,33 kHz la torre y las cartas dan el nombre del canal, no la frecuencia: 132,010 está en 132,00833. La pantalla de AIR muestra ahora el nombre (antes 132,008), y un nombre tecleado en la pantalla principal va a su frecuencia real: 132,005 → 132,000, 132,010 → 132,00833, 132,015 → 132,01667. Antes, 132,005 sintonizaba 5 kHz fuera de la portadora, fuera del filtro de AM. En modo aviación el paso sigue al nombre, como en la radio de un avión: un nombre de 25 kHz (132,000) pone el paso y el filtro de 25 kHz; uno de 8,33, los de 8,33.
- **AIR: para qué sirve la frecuencia.** La cabecera dice el uso de lo sintonizado, según el Anexo 10 de la OACI: *Emergency*, *Emergency guard band*, *Aerodrome surface*, *SAR auxiliary*, *Air to air*, *National voice*, *ATC voice*, *ACARS data*, *Data link (VDL)*, *ILS localizer* (décimas impares de 108–111,975) o *VOR*.
- **AIR: 243,000 MHz** (*Military guard*), la frecuencia militar de emergencia y la segunda de las radiobalizas, en AM de UHF, solo escucha. La banda militar de 225–400 MHz cuenta como modo aviación, con la escucha de 121,5 en el lado B.
- Fuente: el estudio del COIT «Elementos técnicos para la gestión de frecuencias en espacios complejos: entornos aeronáuticos» (2009) y la guía de 8,33 kHz de EUROCONTROL.

## 2.1.49

**English**

Built and checked on the PC (tests; the firmware built with the radio's compiler); not tried on a radio yet.

- **AllStarLink with its own icon.** The 2.1.48 app sat inside *Tools*; it now has its **ALLSTAR** icon on the app screen (the second in alphabetical order) and is no longer in *Tools*. It works the same; **Back** returns to the app screen.

**Español**

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **AllStarLink con su propio icono.** La app de la 2.1.48 estaba dentro de *Tools*; ahora tiene su icono **ALLSTAR** en la pantalla de apps (la segunda por orden alfabético) y ya no está en *Tools*. Funciona igual; **Back** vuelve a la pantalla de apps.

## 2.1.48

**English**

Built and checked on the PC (tests; the firmware built with the radio's compiler); not tried on a radio yet.

- **AllStarLink from the keypad** (*Tools > AllStarLink*). An AllStarLink node is told what to do in DTMF on its own FM frequency; until now each command had to be typed or kept in the dialer. The new screen builds them: type the node number, **Up / Down** pick what to do and **OK** sends it.
  - Commands: *Connect* (`*3` + node), *Monitor* (`*2`, listen only), *Disconnect* (`*1`), *Status* (`*70`), *Say the time* (`*81`) and *Disconnect all* (`*71`).
  - **P1 / P2** walk the last 8 nodes used, which are kept.
  - **`#`** opens the codes: the digit after the star of connect, monitor and disconnect, for a node whose owner changed it.
  - It uses the dialer's *DTMF lead-in* and needs an FM channel on the node's frequency (and tone). The radio does not join the network by itself: a node within radio range is needed.
- In *Tools*, SELCALL showed under the "System" group; it is now with the dialer and AllStarLink under "Send".

**Español**

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **AllStarLink desde el teclado** (*Tools > AllStarLink*). Un nodo AllStarLink se maneja con DTMF en su propia frecuencia de FM; hasta ahora había que teclear o guardar cada orden en el marcador. La pantalla nueva las compone: tecleas el número de nodo, **Arriba / Abajo** eligen qué hacer y **OK** lo emite.
  - Órdenes: *Connect* (`*3` + nodo), *Monitor* (`*2`, solo escucha), *Disconnect* (`*1`), *Status* (`*70`), *Say the time* (`*81`) y *Disconnect all* (`*71`).
  - **P1 / P2** recorren los 8 últimos nodos usados, que se guardan.
  - **`#`** abre los códigos: la cifra tras el asterisco de conectar, escuchar y desconectar, por si el dueño del nodo la cambió.
  - Usa el mismo *DTMF lead-in* que el marcador y necesita un canal de FM con la frecuencia (y el subtono) del nodo. La radio no entra en la red por sí sola: hace falta un nodo al alcance por radio.
- En *Tools*, SELCALL salía bajo el grupo «System»; ahora está con el marcador y AllStarLink en «Send».

## 2.1.47

**English**

Built and checked on the PC (tests; the firmware built with the radio's compiler); not tried on a radio yet.

- **MDC-1200: each operation by its name.** The decoder screen showed *PTT start*, *PTT end* and *other* for everything else. It now names the known operations: *Emergency*, *Emerg. ack*, *Radio check*, *Check ack*, *Call alert*, *Monitor*, *Status req*, *Status nn*, *Message nn*, *Enable* and *Disable*. What is not in the table shows its two codes (*op 7E/A5*); nothing is hidden. Motorola does not publish the table: the codes are the ones other free decoders list (`src/mdc_names.h`). The radio only shows them; it obeys and answers none.

**Español**

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **MDC-1200: cada operación con su nombre.** La pantalla de decodificadores mostraba *PTT start*, *PTT end* y *other* para todo lo demás. Ahora nombra las operaciones conocidas: *Emergency*, *Emerg. ack*, *Radio check*, *Check ack*, *Call alert*, *Monitor*, *Status req*, *Status nn*, *Message nn*, *Enable* y *Disable*. Lo que no está en la tabla sale con sus dos códigos (*op 7E/A5*); no se esconde nada. Motorola no publica la tabla: los códigos son los que dan otros decodificadores libres (`src/mdc_names.h`). La radio solo los muestra; no obedece ni contesta a ninguno.

## 2.1.46

**English**

Built and checked on the PC (tests; the firmware built with the radio's compiler); not tried on a radio yet.

- **MDC-1200: clean bursts are no longer lost.** MDC's preamble is one steady tone and gives the bit clock nothing to lock on before the sync word: by the moment a burst arrived, the decoder lost it even with no noise (none to 31 % of bursts, 6 % over all). It now runs three bit clocks a third of a bit apart, each with its own decoder; a burst two of them read is reported once. Measured on the PC with the firmware's own bursts: no noise 94 % → 100 %; at 10 dB signal to noise 76 % → 91 %; at 8 dB 50 % → 70 %. No false decode in 4 hours of noise.
- **MDC-1200: bursts at a very low level.** The decoder took the audio divided by four and a very low burst was lost in the rounding; it now takes it whole.
- Checked too against six MDC-1200 recordings (not in the repository): the four that hold a whole burst are read; the other two are not read by an independent decoder either.

**Español**

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **MDC-1200: ya no se pierden ráfagas limpias.** El preámbulo de MDC es un tono fijo y no da al reloj de bits nada con qué engancharse antes de la sincronía: según el instante en que llegaba la ráfaga, el decodificador la perdía aunque no hubiera ruido (de ninguna al 31 % de las ráfagas, un 6 % de media). Ahora lleva tres relojes de bits separados un tercio de bit, cada uno con su decodificador; una ráfaga leída por dos se avisa una sola vez. Medido en el PC con ráfagas del propio firmware: sin ruido 94 % → 100 %; con 10 dB de señal/ruido 76 % → 91 %; con 8 dB 50 % → 70 %. Ningún falso en 4 horas de ruido.
- **MDC-1200: las ráfagas de nivel muy bajo.** El decodificador recibía el audio dividido entre cuatro y una ráfaga muy baja se perdía en el redondeo; ahora lo recibe entero.
- Comprobado además con seis grabaciones de MDC-1200 (no van en el repositorio): se leen las cuatro que llevan una ráfaga completa; las otras dos no las lee tampoco un decodificador independiente.

## 2.1.45

**English**

Built and checked on the PC (tests; the firmware built with the radio's compiler); not tried on a radio yet.

- **DMR: the transmit time-out, as the standard asks.** On a DMR channel a transmission stops at 3 minutes at most (ETSI TS 102 361-2: 0 to 180 s), even with TX limit at 5 min; Off is still no limit. On FM and the other modes, 5 min stands.
- **DMR: the radio answers "feature not supported".** When another radio asks it by its ID for something of the standard feature set that WAVE-X+ does not have, it no longer keeps quiet: it answers with `NACK_Rsp` (mandatory in the standard, 5.1.2). Only to requests sent to its own ID; never to groups, to other radios' answers or to what a repeater or a trunked system sends. DMR replies = Off turns it off too.

**Español**

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **DMR: el límite de emisión, como pide la norma.** En un canal DMR la emisión se corta a los 3 minutos como mucho (ETSI TS 102 361-2: de 0 a 180 s), aunque *TX limit* esté en 5 min; *Off* sigue sin límite. En FM y en los demás modos, 5 min sigue valiendo.
- **DMR: la radio contesta «función no disponible».** Cuando otra radio le pide por su ID algo del juego de funciones estándar que WAVE-X+ no tiene, ya no calla: contesta con `NACK_Rsp` (obligatorio en la norma, 5.1.2). Solo a peticiones dirigidas a su propio ID; nunca a grupos, a respuestas de otras radios ni a lo que envía un repetidor o un sistema de trunking. *DMR replies = Off* también la apaga.

## 2.1.44

**English**

Built and checked on the PC (tests; the firmware built with the radio's compiler); not tried on a radio yet.

- **Debug log: the GPS.** With Cable = Debug log, every 5 s: `gps fix 3D used 9 view 14 snr 38 hdop 0.9 age 0 nmea 1234 ant ok` (2D / 3D fix or none, satellites used and seen, mean signal of the ones used in dB-Hz — without a fix, of the 4 strongest —, HDOP, seconds since the last fix, sentences taken from the module and what the module says of its antenna). `tools/traza.py` sums it up per stretch: share of the time with a fix, satellites, signal, and says so if the module sends nothing or the signal is weak.
- **A general check of the receiver on the cable, step by step and without instruments** (noise floor, squelch, site noise, GPS), with the results of 2027-01-01 on a section B radio: [Sensitivity §3.4](en/SENSITIVITY.md#34-a-general-check-on-the-cable-without-instruments). Squelch and GPS fine; the level in dBm of section B reads low at the bottom and waits for a generator. The maker's specifications (-122 dBm at 12 dB SINAD, ±2.5 ppm...) are the yardstick in §3.5.
- **`tools/traza.py`**: an empty channel of the DM-32 no longer comes out as a weak signal.

**Español**

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **Registro de depuración: el GPS.** Con *Cable = Debug log*, cada 5 s: `gps fix 3D used 9 view 14 snr 38 hdop 0.9 age 0 nmea 1234 ant ok` (posición 2D / 3D o ninguna, satélites usados y vistos, señal media de los usados en dB-Hz —sin posición, la de los 4 más fuertes—, HDOP, segundos desde la última posición, frases recibidas del módulo y lo que el módulo dice de su antena). `tools/traza.py` lo resume por tramo: porcentaje del tiempo con posición, satélites, señal, y avisa si el módulo no manda nada o la señal es floja.
- **Chequeo general del receptor con el cable, paso a paso y sin instrumentos** (suelo de ruido, silenciador, ruido del sitio, GPS), con los resultados del 2027-01-01 en una radio de sección B: [Sensibilidad §3.4](es/SENSIBILIDAD.md#34-chequeo-general-con-el-cable-sin-instrumentos). El silenciador y el GPS, bien; el nivel en dBm de la sección B marca de menos por abajo y queda pendiente de medir con generador. Las especificaciones del fabricante (−122 dBm a 12 dB SINAD, ±2,5 ppm...) quedan como criterio en el §3.5.
- **`tools/traza.py`**: un canal vacío de la DM-32 ya no sale como «señal floja».

## 2.1.43

**English**

Built and checked on the PC (tests; the firmware built with the radio's compiler); not tried on a radio yet.

- **Text with the UV-32s: long messages arrive whole.** A text of more than 25 characters goes in two packets, and the end of the second went over the start of the first (its preamble and its sync) before anything was sent: it never arrived whole. Fixed; short texts go on the air as before, symbol for symbol.
- **8 KB more RAM.** That text's transmit queue now holds the bits (128 bytes) instead of the symbols (8 192 bytes). The stack margin goes from 8.9 to 16.9 KB.
- **More checks, same firmware.** The hotspot mode and the digital modes (M17, NXDN, YSF, D-STAR, P25) tried on the PC with damaged frames (`make fuzz`, `tests/fuzz_dig.c`): 6 million hotspot rounds and hundreds of damaged calls per mode, without one memory fault. The firmware does not change.
- **Manuals: M17 and MMDVM hotspots.** G4KLX's MMDVM modem firmware has had no M17 since August 2025: a repeater or hotspot updated with it does not pass M17 (note under *DV > Reflectors*).

**Español**

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **Texto con las UV-32: los mensajes largos llegan enteros.** Un texto de más de 25 caracteres va en dos paquetes, y el final del segundo pisaba el principio del primero (su preámbulo y su sincronía) antes de emitirse: no llegaba entero nunca. Arreglado; los textos cortos salen al aire igual que antes, símbolo a símbolo.
- **8 KB de RAM más.** La cola de emisión de ese texto guarda ahora los bits (128 bytes) en lugar de los símbolos (8 192 bytes). El margen de pila pasa de 8,9 a 16,9 KB.
- **Más comprobaciones, mismo firmware.** El modo hotspot y los modos digitales (M17, NXDN, YSF, D-STAR, P25) probados en el PC con tramas dañadas (`make fuzz`, `tests/fuzz_dig.c`): 6 millones de rondas del hotspot y cientos de llamadas dañadas por modo, sin un solo fallo de memoria. El firmware no cambia.
- **Manuales: M17 y los puntos de acceso MMDVM.** El firmware de módem MMDVM de G4KLX ya no lleva M17 desde agosto de 2025: un repetidor o punto de acceso actualizado con él no pasa M17 (nota en *DV > Reflectors*).

## 2.1.42

**English**

Built and checked on the PC (tests; the firmware builds in the CI); not tried on a radio yet.

- **Receive: the cellular telephone bands, closed.** From 824 to 849 and from 869 to 894 MHz (only within reach with *Wide receive*) the receiver stays off: no sound, no level on the meter or the scope, nothing to the decoders. The keypad and CAT refuse them ("Cellular band: no receive") and the VFO steps over them. It is what the FCC asks of a scanning receiver (47 CFR 15.121).
- **Transmit: the unlimited mode is gone.** The firmware had an install mode that let it transmit over the radio's whole range (136-174 and 400-470 MHz) whatever the region or the band; WAVE-X+'s installer did not offer it, but the mark was still in the image. It no longer exists: an image marked so transmits as any other, on the region's amateur bands (and what *TX range* says).

**Español**

Compilada y comprobada en el PC (pruebas; el firmware compila en la CI); sin probar aún en la radio.

- **Recepción: las bandas de telefonía móvil, cerradas.** De 824 a 849 y de 869 a 894 MHz (solo al alcance con *Wide receive*) el receptor queda apagado: sin sonido, sin nivel en el medidor ni en el analizador, nada para los decodificadores. El teclado y el CAT las rechazan («Cellular band: no receive») y el VFO salta por encima. Es lo que pide la FCC a un receptor de barrido (47 CFR 15.121).
- **Emisión: fuera el modo sin límite.** El firmware tenía un modo de instalación que dejaba emitir en todo el margen del aparato (136-174 y 400-470 MHz) sin mirar la región ni las bandas; el instalador de WAVE-X+ no lo ofrecía, pero la marca seguía en la imagen. Ya no existe: una imagen marcada así emite como cualquiera, en las bandas de aficionado de la región (y lo que diga *TX range*).

## 2.1.41

**English**

Built and checked on the PC (tests, fuzzing and sanitizers; the firmware builds in the CI); not tried on a radio yet.

- **Repeaters: the distance to the far ones.** Every repeater more than 2097 km away read "2097 km", in no order among them (the integer square root fell short). It now shows its distance.
- **APRS: the speed in a `$GPRMC`.** A speed over 1160 knots in a raw GPS packet gave a false figure (the sum did not fit in 32 bits). Fixed in the shared core (aprs-core) too, with its test case.
- **GPS: noise on the line.** An absurd number in a damaged NMEA sentence overflowed when read or turned into km/h; it is bounded now.
- **Firmer inside.** The tone finder (CTCSS / DCS) no longer leans on a signed overflow, nor two audio sums (sidetone and DSP) on shifting a negative number. The result is the same.
- **New tests: `make fuzz`.** What comes in from the air and the cable (APRS, AX.25 / FX.25 / IL2P, AIS, DSC, SAME, SSDV, D-PRS, NMEA, 406 MHz, RDS) damaged on purpose, and the flash damaged (settings at any value, channels and databases whose headers lie) with the whole interface walked over it, under the sanitizers: over 10 million inputs, no memory corruption.

**Español**

Compilada y comprobada en el PC (pruebas, fuzzing y sanitizadores; el firmware compila en la CI); sin probar aún en la radio.

- **Repetidores: la distancia a los lejanos.** Todo repetidor a más de 2097 km salía a «2097 km» y sin orden entre ellos (la raíz cuadrada entera se quedaba corta). Ahora sale su distancia.
- **APRS: la velocidad de un `$GPRMC`.** Una velocidad por encima de 1160 nudos en una trama de GPS en crudo daba una cifra falsa (la cuenta no cabía en 32 bits). Arreglado también en el núcleo común (aprs-core), con su caso de prueba.
- **GPS: ruido en la línea.** Un número absurdo en una sentencia NMEA dañada desbordaba al leerlo o al pasarlo a km/h; ahora se acota.
- **Más firme por dentro.** El detector de tonos (CTCSS / DCS) ya no depende de un desbordamiento con signo, y dos cuentas del audio (tono lateral y DSP) tampoco de desplazar un negativo. El resultado es el mismo.
- **Pruebas nuevas: `make fuzz`.** Lo que llega del aire y del cable (APRS, AX.25 / FX.25 / IL2P, AIS, DSC, SAME, SSDV, D-PRS, NMEA, 406 MHz, RDS) dañado a propósito, y la flash dañada (ajustes a cualquier valor, canales y bases de datos con cabeceras que mienten) con toda la interfaz recorrida encima, bajo los sanitizadores: más de 10 millones de entradas, ninguna corrupción de memoria.

## 2.1.40

**English**

Built on the PC; the section-B audio fix is pending confirmation on a radio.

- **FM: audio on section-B radios (FD6818B).** Analog FM played nothing through the speaker with the DSP off (only the DSP path was audible). Section B's start-up left the FD6818's analog RX voice volume (register 0x53, field `audio_rx_gain`) near silent, so only the digital path through the HR_C7000 was heard. FM now raises that volume. Section-A radios are untouched.

**Español**

Compilada en el PC; la corrección de audio de la sección B está pendiente de confirmar en una radio.

- **FM: audio en las radios de sección B (FD6818B).** La FM analógica no sacaba nada por el altavoz con el DSP apagado (solo se oía por el camino del DSP). El arranque de la sección B dejaba el volumen analógico de recepción del FD6818 (registro 0x53, campo `audio_rx_gain`) casi en silencio, así que solo sonaba el camino digital por el HR_C7000. La FM sube ahora ese volumen. Las radios de sección A quedan igual.

## 2.1.39

**English**

Built and checked on the PC (tests); not tried on a radio yet.

- **CW: the speed shown and the text at low speeds.** The Morse decoder took the dots for dashes when a station sent at under half the speed learned before: the screen gave three times the real WPM (5 read 15, 9 read 27, 11 read 33 after a faster station) and the text was `T TT TTT`. It now compares the last marks with each other and with the spaces, so it follows from 5 to 40 WPM and from one speed to another; the figure is rounded (11 read 10).
- **Tools > DSP now: *CW pitch* and *CW filter* as set.** Only the first three choices were right: 800 Hz read 300 Hz.
- **Broadcast FM: the other networks (EON) are shown.** A station sends the pieces of EON in turn, and two of the same running were asked for, which never came: no name, and *RDS traffic: Switch* had nowhere to go.
- **Debug log: the receiver trace says more, the same line as the RT-880G's.** The mode, the glitch reading, the gain in AM, SSB and CW, and a VOR's ident. *Radio check* shows glitch and gain too. New `tools/traza.py`: one or both radios at once, saved to a file, with notes and a summary.

**Español**

Compilado y comprobado en el PC (pruebas); sin probar aún en la radio.

- **CW: la velocidad que se enseña y el texto a baja velocidad.** El decodificador tomaba los puntos por rayas cuando una estación iba a menos de la mitad de la velocidad aprendida antes: la pantalla daba el triple (5 salía 15, 9 salía 27, 11 salía 33 tras una estación más rápida) y el texto era `T TT TTT`. Ahora compara los últimos signos entre sí y con los huecos: sigue de 5 a 40 palabras por minuto y los cambios de una a otra; la cifra va redondeada (11 salía 10).
- **Tools > DSP now: *CW pitch* y *CW filter*, los puestos.** Solo acertaba con las tres primeras opciones: 800 Hz salía como 300 Hz.
- **FM comercial: se ven las otras redes (EON).** Las emisoras mandan los trozos de EON por turno, y se pedían dos iguales seguidos, que no llegaban nunca: sin nombre, y *RDS traffic: Switch* no tenía adónde ir.
- **Debug log: la traza del receptor dice más, y es la misma línea que la de la RT-880G.** El modo, el *glitch*, la ganancia en AM, SSB y CW, y la identificación del VOR. *Radio check* también enseña *glitch* y ganancia. Nuevo `tools/traza.py`: una radio o las dos a la vez, guardado en un archivo, con notas y resumen.

## 2.1.38

**English**

Built and checked on the PC (core tested, 49 checks; simulator links); not tried on a radio yet.

- **SELCALL (5-tone sequential calling)**: a new *Tools > SELCALL* app. Pick a standard (CCIR, EEA, ZVEI1, ZVEI2, EIA), type digits, OK sends them on air (FM); incoming 5-tone sequences are decoded live and shown. The tones go out through the HR_C7000 (like the DTMF dialer) and come in through a software Goertzel bank on the flat audio. The 0-9 frequencies are the standard interop values; the repeat tone handles a digit sent twice in a row. The A-F and repeat assignments vary between radios and must be verified on air.
- Two FD6818/ST7789 ideas were investigated and **not** done, for good reasons (see `docs/dev/HARDWARE.md`): the LCD anti-tearing via the ST7789 TE line is not possible because the TE pin is not wired to a readable GPIO on the DM-32UV; and the FD6818 TX modulation/mic tuning is left untouched because deviation is a factory-calibrated, regulatory limit and TX goes through the HR_C7000's two-point modulation, not the FD6818 mic path.

**Español**

Compilado y comprobado en el PC (núcleo con 49 comprobaciones; el simulador enlaza); sin probar aún en la radio.

- **SELCALL (llamada selectiva de 5 tonos)**: app nueva en *Tools > SELCALL*. Eliges estándar (CCIR, EEA, ZVEI1, ZVEI2, EIA), tecleas dígitos y OK los envía por aire (FM); las secuencias de 5 tonos que llegan se decodifican en vivo y se muestran. Los tonos salen por el HR_C7000 (como el marcador DTMF) y entran por un banco Goertzel en software sobre el audio plano. Las frecuencias 0-9 son los valores de interoperabilidad estándar; el tono de repetición resuelve un dígito enviado dos veces seguidas. Las asignaciones A-F y de repetición varían entre equipos y hay que verificarlas en el aire.
- Dos ideas sobre el FD6818/ST7789 se investigaron y **no** se hicieron, con buenas razones (ver `docs/dev/HARDWARE.md`): el anti-tearing del LCD por la línea TE del ST7789 no es posible porque el pin TE no está cableado a un GPIO legible en la DM-32UV; y el ajuste de modulación/micro del FD6818 se deja intacto porque la desviación es un límite regulatorio calibrado en fábrica y la TX va por la modulación de dos puntos del HR_C7000, no por el micro del FD6818.

## 2.1.37

**English**

Built and checked on the PC (tests and simulator); not tried on a radio yet.

- **Load your own picture to send by SSDV, from the web installer**: a new *Image to send (SSDV)* section encodes a picture to SSDV packets **in the browser** and writes them to the radio; the SSDV app then sends it with `#` (so you can send your own image, not only one received). The encoder uses the same tables as the radio's decoder (quantisation, Huffman, Reed-Solomon, CRC-32), checked by a round-trip test that decodes the packets with the firmware's own decoder. Sizes are a multiple of 16, up to 112 packets. (The 2.1.36 SSTV *Picture to send* already loaded a picture for SSTV.)

**Español**

Compilado y comprobado en el PC (pruebas y simulador); sin probar aún en la radio.

- **Cargar tu propia imagen para enviar por SSDV, desde el instalador web**: una sección nueva *Image to send (SSDV)* codifica la imagen a paquetes SSDV **en el navegador** y los escribe en la radio; la app SSDV la envía luego con `#` (así puedes mandar una imagen propia, no solo una recibida). El codificador usa las mismas tablas que el decodificador de la radio (cuantización, Huffman, Reed-Solomon, CRC-32), comprobado con un test de ida y vuelta que decodifica los paquetes con el propio decodificador del firmware. Tamaños múltiplo de 16, hasta 112 paquetes. (La *Picture to send* de SSTV de la 2.1.36 ya cargaba una imagen para SSTV.)

## 2.1.36

**English**

Built and checked on the PC (tests and simulator); not tried on a radio yet.

- **P25 trunking — deny / queue and roaming**: following a P25 control channel, the screen now shows **BUSY** or **QUEUED** when the site denies or queues calls (OSP 0x27 / 0x21), and marks **ROAM** in amber when the control channel belongs to **another system** (the first one locked is "home"), the same idea as TETRA's roaming. The site and system identity (RFSS / network status) was already read.
- **Satellites — the uplink trim tracks the right way on linear birds**: the transponder kind (FM / inverting / non-inverting) is now set from the satellite's NORAD number (FO-29, AO-7, RS-44, CAS-4A/B, AO-73, JO-97, EO-88, TO-108 are inverting), so on a linear transponder the uplink moves opposite the downlink **without pressing 1 each time**. The split was computed right before; it only defaulted to FM. You can still change it with `1`.
- **SSDV — send the stored image**: in the SSDV app, **`#`** transmits the image kept in flash (the last one received, or one loaded with the web installer) on the same FSK physical layer as D-STAR (4800 Bd, ±1.2 kHz), exactly as the APRS LoRa+ tracker sends it, so the tracker and the Android app receive it.
- **SSTV — a picture to send, apart from the splash**: load a picture with the web installer ("Picture to send") into its own flash area, separate from the power-on splash (which stays the firmware's own brand). In the SSTV app, `*` now cycles to **"Loaded picture"** to send it.
- The version documents (specifications, functions, the TX/RX table, the QR/ICE card) were brought up to 2.1.x and are now checked by `version_test`, so they can't fall behind a release again.

**Español**

Compilado y comprobado en el PC (pruebas y simulador); sin probar aún en la radio.

- **Trunking P25 — denegación / cola y roaming**: siguiendo un canal de control P25, la pantalla muestra ahora **BUSY** o **QUEUED** cuando el sitio deniega o encola llamadas (OSP 0x27 / 0x21), y marca **ROAM** en ámbar cuando el canal de control es de **otro sistema** (el primero enganchado es el de origen), como el roaming de TETRA. La identidad de sitio y sistema (RFSS / network status) ya se leía.
- **Satélites — el trim de subida sigue bien en los lineales**: el tipo de transpondedor (FM / invertido / no invertido) se pone ahora según el número NORAD del satélite (FO-29, AO-7, RS-44, CAS-4A/B, AO-73, JO-97, EO-88, TO-108 son invertidos), así que en un transpondedor lineal la subida se mueve al revés que la bajada **sin pulsar 1 cada vez**. El split ya se calculaba bien; solo arrancaba en FM. Se sigue pudiendo cambiar con `1`.
- **SSDV — enviar la imagen guardada**: en la app SSDV, **`#`** emite la imagen que haya en flash (la última recibida, o una cargada con el instalador web) por la misma capa física FSK que D-STAR (4800 Bd, ±1,2 kHz), tal como la manda el tracker APRS LoRa+, de modo que el tracker y la app Android la reciben.
- **SSTV — una foto para enviar, aparte del splash**: carga una foto con el instalador web («Picture to send») en su propia zona de flash, separada de la pantalla de bienvenida (que sigue siendo la marca del firmware). En la app SSTV, `*` cicla ahora a **«Loaded picture»** para enviarla.
- Los documentos de versión (especificaciones, funciones, la tabla TX/RX, la tarjeta QR/ICE) se pusieron al día en 2.1.x y ahora los comprueba `version_test`, para que no vuelvan a quedarse atrás de una release.

## 2.1.35

**English**

Built and checked on the PC (tests and simulator); not tried on a radio yet.

- **IBP beacons (NCDXF / IARU) simplified**: instead of the app and the signal meter, tuning one of their frequencies (18.110, 21.150, 24.930 or 28.200 MHz; the radio does not go down to 14.100) makes the **lower card** say, from the GPS time, which of the 18 beacons is on the air: callsign, locator, distance, bearing, the seconds it has left and the next one. The same table and schedule as the APRS LoRa+ app and the **RT-880G** (its Operation card), where the idea comes from. The *IBP beacons* app, `ibp_meter` and its screen are gone (about 270 lines less).

**Español**

Compilado y comprobado en el PC (pruebas y simulador); sin probar aún en la radio.

- **Balizas IBP (NCDXF / IARU) simplificadas**: en vez del app y el medidor de señal, al sintonizar una de sus frecuencias (18.110, 21.150, 24.930 o 28.200 MHz; la radio no baja a 14.100) la **tarjeta de abajo** dice, con la hora del GPS, qué baliza de las 18 está emitiendo: indicativo, locator, distancia, rumbo, los segundos que le quedan y la siguiente. Misma tabla y horario que la app APRS LoRa+ y la **RT-880G** (su tarjeta de Operación), de donde viene la idea. Fuera el app *IBP beacons*, `ibp_meter` y su pantalla (unas 270 líneas menos).

## 2.1.34

**English**

Built and checked on the PC (tests and simulator); not tried on a radio yet. In the style of the Yaesu APRS menu (FT5D / FTM-400) and matching the RT-880G.

- **Voice Alert** (*APRS > Setup > Voice Alert*): the beacon carries the region's CTCSS and stations heard with that tone are rung (**VOICE ALERT**) — they are in simplex voice range. The sub-tone is by IARU region: 136.5 Hz in Region 1 (Europe, on 144.800 MHz), 100.0 Hz in Region 2 (America), a chosen tone in Region 3 (136.5 by default). The CTCSS on transmit (under the codec's AFSK) and reading the tone on receive (with the `tonefind` detector) are still to be checked on a radio.
- **Range ringer** (*APRS > Setup > Range ringer*, 0 off … 100 km): rings (**STATION IN RANGE**) when any station comes within the distance you set, once, and again when it re-enters. The group watch rings named call signs.
- **Heard card coloured by class**: the heard-station card takes the packet's class colour — a position green, an object or item amber, a weather station cyan — and keeps red for an emergency.
- Same APRS rules, formats and spelling as the tracker, the iGate, the Android app and the RT-880G.

**Español**

Compilado y comprobado en el PC (pruebas y simulador); sin probar aún en la radio. Al estilo del menú APRS de los Yaesu (FT5D / FTM-400) y en paridad con la RT-880G.

- **Voice Alert** (*APRS > Setup > Voice Alert*): la baliza sale con el subtono CTCSS de la región y la radio avisa (**VOICE ALERT**) de las estaciones oídas con ese tono: están en alcance simplex de voz. El subtono va por región IARU: 136,5 Hz en la Región 1 (Europa, en 144,800 MHz), 100,0 Hz en la Región 2 (América) y el que se elija en la Región 3 (136,5 por defecto). La CTCSS en TX (bajo el AFSK del códec) y la lectura del tono en RX (con el detector `tonefind`) quedan por comprobar en la radio.
- **Timbre de proximidad** (*APRS > Setup > Range ringer*, 0 off … 100 km): avisa (**STATION IN RANGE**) cuando cualquier estación entra en el radio elegido, una vez, y de nuevo al reentrar. La vigilancia de grupo avisa de los favoritos.
- **Tarjeta oída coloreada por clase**: la tarjeta de estación oída toma el color de la clase del paquete —posición verde, objeto o ítem ámbar, meteorología cian— y conserva el rojo de la emergencia.
- Mismas normas, formatos y grafía APRS que el tracker, el iGate, la app Android y la RT-880G.

## 2.1.33

**English**

Built and checked on the PC (tests and simulator); not tried on a radio yet.

- **IBP beacons (NCDXF / IARU)** in *Tools > Measure > IBP beacons*. With the GPS time the radio knows which of the 18 beacons is on each of the five frequencies (14.100, 18.110, 21.150, 24.930 and 28.200), with its distance and bearing, and listens in CW. From the signal level it says how many of the four dashes (100 W, 10 W, 1 W and 100 mW) came through, without decoding the Morse. Two ways: follow one beacon up the bands (`#`) or stay on one band and hear them go by. `*` opens the grid of what was heard (18 x 5). The same table and schedule as the APRS LoRa+ app and the RT-880G.

**Español**

Compilado y comprobado en el PC (pruebas y simulador); sin probar aún en la radio.

- **Balizas IBP (NCDXF / IARU)** en *Tools > Measure > IBP beacons*. Con la hora del GPS la radio sabe qué baliza de las 18 está en cada una de las cinco frecuencias, con su distancia y rumbo, y escucha en CW. Por el nivel de la señal dice cuántas de las cuatro rayas (100 W, 10 W, 1 W y 100 mW) se han oído, sin decodificar el Morse. Seguir una baliza (`#`) o quedarse en una banda; `*` abre la rejilla de lo oído (18 × 5).

## 2.1.32

**English**

Built and checked on the PC (tests and simulator); not tried on a radio yet.

- **Weak-signal APRS 1200: the RT-880G decoder.** AFSK 1200 receive now decodes with seven slicers at once (each cutting at a different level, for audio with unbalanced tones), per-bit confidence and bit-flipping, the same module as the RT-880G. Under added noise it reads many more frames where they were lost before (e.g. 58 → 164 of 200 at one noise level, 0 → 31 at a stronger one). Same APRS spelling and logic as the rest of the ecosystem (tracker, iGate, app).
- **Weak-signal APRS FSK 4800 (G3RUH).** The FSK 4800 receive of the APRS LoRa+ trackers moves from a single slicer to the same three-slicer, confidence-and-correction decoder from the RT-880G. It reads the tracker's frame as before and, with noise, more frames (e.g. at 9 dB Eb/N0, 4 → 14 of 50). FSK 4800 transmit is unchanged.

**Español**

Compilado y comprobado en el PC (pruebas y simulador); sin probar aún en la radio.

- **APRS 1200 con señal débil: el decodificador de la RT-880G.** La recepción AFSK 1200 decodifica ahora con siete decisores a la vez (cada uno corta a otra altura, para el audio con los tonos descompensados), confianza por bit y corrección de bits, el mismo módulo que la RT-880G. Con ruido añadido lee bastantes más tramas donde antes se perdían (p. ej., de 58 a 164 de 200 en un nivel de ruido, y de 0 a 31 en otro más fuerte). Misma grafía y lógica APRS que el resto del ecosistema (tracker, iGate, app).
- **APRS FSK 4800 (G3RUH) con señal débil.** La recepción FSK 4800 de los trackers APRS LoRa+ pasa del decisor único al mismo decodificador de tres decisores con confianza y corrección de la RT-880G. Lee la trama del tracker igual que antes y, con ruido, más tramas (p. ej., con Eb/N0 de 9 dB, de 4 a 14 de 50). La emisión FSK 4800 no cambia.

## 2.1.31

**English**

Built and checked on the PC (tests, simulator and I/Q recordings); not tried on a radio yet.

- **AM squelch closes after a reception** (fixes issue #212). In AM (airband and VFO) the squelch no longer stays open with static after a call, nor the S-meter stuck at S9+20: when the carrier drops the channel closes and the AGC returns to full gain, with no need to retune.
- **M17: end of call on the EOT burst.** M17 receive ends at once when the sender closes with the EOT pattern (555D) and leaves off the frame-number stop bit, as MMDVMHost does through a hotspot or reflector; before, the last syllable was drawn out into the noise until the timeout.
- **M17: packet-mode receive (SMS).** Besides voice, WAVE-X+ now receives M17 packets (75FF sync): text messages (SMS) arrive in the message inbox under the sender's callsign. Receive only for now.

**Español**

Compilado y comprobado en el PC (pruebas, simulador y grabaciones I/Q); sin probar aún en la radio.

- **El squelch de AM cierra al acabar la recepción** (corrige el issue #212). En AM (banda aérea y VFO) el silenciador ya no se queda abierto con estática tras una comunicación, ni el S-meter clavado en S9+20: al caer la portadora el canal cierra y el AGC vuelve a ganancia plena, sin resintonizar.
- **M17: fin de llamada por el burst EOT.** La recepción M17 termina al momento cuando el emisor cierra con el patrón EOT (555D) sin el bit de fin, como hace MMDVMHost por hotspot o reflector; antes arrastraba la última sílaba en el ruido hasta el tiempo de espera.
- **M17: recepción de modo paquete (SMS).** Además de la voz, WAVE-X+ recibe paquetes M17 (sincronismo 75FF): los mensajes de texto (SMS) entran en la bandeja de mensajes bajo el indicativo del emisor. De momento solo recepción.

## 2.1.30

**English**

Built and checked on the PC (tests, simulator and I/Q recordings); not tried on a radio yet except where noted.

- **TETRA receive** (phases 1-5). On the HR_C7000's 32 kHz wide tap (phase 1, tried on a radio): downlink core (network, calls, blocks), a TETRA app with network / country / operator, per-network decryption with the SCK (stored by MCC/MNC and applied automatically), country from the ITU-T E.212 bulletin, Spain's operators, frequency memories and **roaming by location** (the cell's MCC green when it matches your country, amber when roaming). Voice needs ETSI's tables (EN 300 395-2), loaded with the web installer; they are not shipped in the image.
- **DSC / AIS class M — man overboard** (EN 300 338-6). A DSC distress alert with nature "man overboard" (channel 70) is titled "DSC MAN OVERBOARD"; on the AIS that comes in over NMEA, the safety texts "MOB OFF" / "MOB CANCEL" end the alert.
- **MF / HF DSC** (1615 / 1785 Hz, 100 baud) in the shared module, with automatic frequency control (AFC), for an SSB / HF receiver in the ecosystem.

**Español**

Compilada y comprobada en el PC (pruebas, simulador y grabaciones I/Q); sin probar aún en la radio salvo donde se diga.

- **Recepción de TETRA** (fases 1-5). Sobre la toma ancha a 32 kHz del HR_C7000 (fase 1, probada en la radio): núcleo del enlace descendente (red, llamadas, bloques), app TETRA con red / país / operador, descifrado por red con la SCK (guardada por MCC/MNC y auto-aplicada), país por el Boletín UIT-T E.212, operadores de España, memorias de frecuencia y **roaming por ubicación** (el MCC de la celda en verde si coincide con tu país, ámbar en roaming). La voz necesita las tablas de ETSI (EN 300 395-2), cargadas con el instalador web; no se distribuyen en la imagen.
- **DSC / AIS Clase M — hombre al agua** (EN 300 338-6). Una alerta DSC de socorro con naturaleza «man overboard» (canal 70) se titula «DSC MAN OVERBOARD»; en el AIS que entra por NMEA, los textos «MOB OFF» / «MOB CANCEL» cierran la alerta.
- **DSC de MF/HF** (1615 / 1785 Hz, 100 bd) en el módulo compartido, con autocentrado (AFC), para un receptor SSB/HF del ecosistema.

## 2.1.29

**English**

Tried on a radio by EA7JRS with I/Q recordings (SDRplay RSPdx-R2 locked to a Leo Bodnar LBE-1420 GPSDO, test firmwares `2.1.28-W1` to `2.1.28-W7`, 26 December 2026).

- **APRS follows the VFO's width.** The APRS app and the beacons no longer force wide FM: they send and listen with *Settings > Width*. In narrow (12.5 kHz, the one for 144.800 in IARU Region 1) the AFSK beacon goes out at 1.65 to 2.0 kHz peak, clean and without spreading over the channel (5.6 kHz bandwidth); in wide, ~2.85 kHz. In narrow no noise comes in with the VFO's squelch either, and other stations' beacons are still received.

**Español**

Probada en la radio por EA7JRS con grabaciones I/Q (SDRplay RSPdx-R2 con GPSDO Leo Bodnar LBE-1420, firmwares de prueba `2.1.28-W1` a `2.1.28-W7`, 2026-12-26).

- **APRS sigue el ancho del VFO.** La app APRS y las balizas ya no fuerzan FM ancha: emiten y escuchan con *Settings > Width*. En estrecho (12,5 kHz, el de 144.800 en la Región 1 de la IARU) la baliza AFSK sale con 1,65 a 2,0 kHz de pico, limpia y sin ensanchar el canal (5,6 kHz de banda); en ancho, ~2,85 kHz. En estrecho tampoco entra ruido con el silenciador del VFO, y se siguen recibiendo las balizas de otras estaciones.

## 2.1.28

**English**

Tried on a radio by EA7JRS with I/Q recordings (SDRplay RSPdx-R2 locked to a Leo Bodnar LBE-1420 GPSDO, test firmwares `2.1.27-F4B` to `2.1.27-F4L`, 26 December 2026).

- **A quicker radio: the program flash is read four bits at a time.** The Baofeng loader leaves it in its slowest mode (one bit, clock divided by 4) and WaveX never changed it. Now, at power-on, the flash is checked to read the same both ways and goes to the fast mode: quicker start and smoother menus, and code that is not in the cache runs 3 to 9 times faster (the voice codec from flash: decode 12.9 → 4.3 ms, encode 74 → 20 ms a frame). Before any restart it goes back to the slow mode, the only one the loader reads. Powering on with **SK2** held keeps it slow; *Tools > Radio check > OK* (*Codec test*) shows the mode and `*` changes it.
- **CW: a clean carrier.** The sidetone got onto the transmission: bands at ±pitch and its harmonics only 15-22 dB under the carrier. Now, while sending CW, the modem puts nothing on the carrier (deviation, PTT and modulation amplitudes at zero) and those bands are down at the radio's own noise (−40 to −51 dBc); the sidetone is still heard.
- **APRS 1200 at its proper deviation.** The AFSK beacons went out at only 0.8 to 1.35 kHz deviation, changing from one to the next: the modem's tone generator gives no more. Now the tones are made as sound and go through the playback path to the modulator, with the microphone muted: about 2.3 kHz on the tones and peaks under 3 kHz, clean (third harmonic −67 dBc), and they decode with the radio's own demodulator in AX.25, FX.25 and IL2P.
- ***Tools > Radio check > OK* opens *Codec test***: it times the voice codec from RAM and from flash (for the next phase of the memory study) and shows the flash mode.

**Español**

Probada en la radio por EA7JRS con grabaciones I/Q (SDRplay RSPdx-R2 con GPSDO Leo Bodnar LBE-1420, firmwares de prueba `2.1.27-F4B` a `2.1.27-F4L`, 2026-12-26).

- **La radio va más ágil: la flash de programa se lee de cuatro en cuatro bits.** El cargador de Baofeng la deja en su modo más lento (un bit, reloj dividido por 4) y WaveX nunca lo cambiaba. Ahora, al encender, se comprueba que la flash da lo mismo de las dos maneras y se pasa al modo rápido: arranque y menús más fluidos, y el código que no está en la caché va de 3 a 9 veces más rápido (el códec de voz desde flash: decodificar 12,9 → 4,3 ms, codificar 74 → 20 ms por trama). Antes de cualquier reinicio vuelve al modo lento, el único que entiende el cargador. Encender con **SK2** pulsado la deja en lento; *Tools > Radio check > OK* (*Codec test*) dice cómo está y `*` la cambia.
- **CW: la portadora sale limpia.** El tono local se colaba en la emisión: bandas a ±pitch y sus armónicos a solo 15-22 dB de la portadora. Ahora, mientras se emite en CW, el módem no pone nada sobre la portadora (desviación, PTT y amplitudes de modulación a cero) y esas bandas quedan al nivel del ruido de la radio (−40 a −51 dBc); el tono local se sigue oyendo.
- **APRS 1200 con su desviación.** Las balizas AFSK salían con solo 0,8 a 1,35 kHz de desviación, y cambiando de una a otra: el generador de tonos del módem no da más. Ahora los tonos se generan como sonido y van por el camino de reproducción al modulador, con el micrófono silenciado: unos 2,3 kHz en los tonos y picos por debajo de 3 kHz, limpios (tercer armónico a −67 dBc), y se decodifican con el decodificador de la propia radio en AX.25, FX.25 e IL2P.
- ***Tools > Radio check > OK* abre *Codec test***: mide el códec de voz desde RAM y desde la flash (para la fase siguiente del estudio de memoria) y muestra el modo de la flash.

## 2.1.27

**English**

Tried on a radio by EA7JRS (firmware `2.1.25-S2`, 26 December 2026), but for the name a transmission that is not APRS leaves in *Auto TX*.

- **Only APRS sends by itself.** The CW beacon, the fox and ARTS no longer live through a power cycle: the radio always powers on with them stopped, and they send only with the Morse app open; leaving the app stops them, and says so. Starting with `*` and the question is as before.
- **APRS frames show as they go out.** The beacon, the acks and the digipeated frames went out with nothing lit. Now the LED goes red and the home screen shows **TX APRS** with the frequency it goes out on; on the other screens the status bar's signal icon turns red.
- ***Tools > Radio check* names what sent by itself.** Its last line, **Auto TX**, names the last transmission made without the PTT, where and how long ago: green if it was APRS, orange for anything else (CW beacon, fox, ARTS, the EAI emergency's signals, PTT or frames from the PC). And its last two lines (codec and settings), which had run off the bottom of the screen, fit again.
- **The APRS settings are in *Settings > APRS*.** The group opens the whole list (it had 6 rows, the rest were in the app). Back saves and returns to Settings, and the radio does not change frequency on the way in. *KISS on* is the list's last row; *Text format*, a DMR setting, moved to *DMR & digital*. In the APRS app, key `9` no longer opens the list: it says where it is.
- **Installer, satellites**: no more `satellites: AMSAT: Failed to fetch`. SO-131, with no orbit published, is not ticked to start, and AMSAT's bulletin is read from a daily copy.

**Español**

Probada en la radio por EA7JRS (firmware `2.1.25-S2`, 2026-12-26), salvo el nombre que deja en *Auto TX* una emisión que no sea APRS.

- **Solo el APRS emite por su cuenta.** La baliza CW, el zorro y ARTS ya no sobreviven al apagado: la radio se enciende siempre con ellos parados y solo emiten con la app Morse abierta; al salir de ella se paran y lo dicen. El arranque con `*` y confirmación sigue igual.
- **Las tramas APRS se ven al emitirse.** La baliza, los acuses y las tramas repetidas salían sin encender nada. Ahora el LED se pone en rojo y la pantalla de inicio muestra **TX APRS** con la frecuencia por la que sale; en las demás pantallas, el icono de señal de la barra de estado pasa a rojo.
- ***Tools > Radio check* dice qué emitió sola.** Su última línea, **Auto TX**, nombra la última emisión hecha sin el PTT, dónde y hace cuánto: en verde si fue APRS, en naranja cualquier otra (baliza CW, zorro, ARTS, señales de la emergencia EAI, PTT o tramas desde el PC). Y sus dos últimas líneas (códec y ajustes), que quedaban fuera de la pantalla, ya caben.
- **Los ajustes de APRS están en *Settings > APRS*.** El grupo abre la lista completa (antes solo tenía 6 filas y el resto estaba en la app). *Back* guarda y vuelve a *Settings*, y al entrar por ahí la radio no cambia de frecuencia. *KISS on* es la última fila de la lista; *Text format*, que es de DMR, pasa a *DMR & digital*. En la app APRS, la tecla `9` ya no abre la lista: dice dónde está.
- **Instalador, satélites**: ya no deja `satellites: AMSAT: Failed to fetch`. SO-131, que no tiene órbita publicada, no viene marcado, y el boletín de AMSAT se lee de una copia diaria.

## 2.1.26

**English**

Built and checked on the PC; not tried on a radio yet.

- ***CW filter* is the width it says at every *CW pitch*.** It was right only with the note at 700 Hz: at 300 Hz, *250 Hz* was 106 Hz wide, and at 1000 Hz, 320 Hz, because every note used the same Q (450 / width). Each Q is now solved so the two sections in cascade are the menu's width at -3 dB: the six widths are within 0.4 % at the fifteen notes. At 700 Hz it hardly changes (the 250 Hz one was 237 Hz). `src/adsp.c` (`cw_k`), generated by `tools/gen_cw_filters.py`; `tests/adsp_test.c` measures all 90.

**Español**

Compilada y comprobada en el PC; sin probar aún en la radio.

- ***CW filter* tiene el ancho que dice con cualquier *CW pitch*.** Solo era exacto con la nota en 700 Hz: con 300 Hz, *250 Hz* medía 106 Hz, y con 1000 Hz, 320 Hz, porque todas las notas usaban el mismo Q (450 / ancho). Ahora cada Q se calcula para que las dos secciones en cascada tengan a −3 dB el ancho del menú: los seis anchos, con un 0,4 % de error como mucho, en las quince notas. A 700 Hz casi no cambia (el de 250 Hz medía 237 Hz). `src/adsp.c` (`cw_k`), generada por `tools/gen_cw_filters.py`; `tests/adsp_test.c` mide las 90.

## 2.1.25

**English**

Built and checked on the PC; not tried on a radio yet.

- **IL2P goes out with its error correction at the maximum** (IL2P's FEC level 1, "max FEC", which is what Dire Wolf sends by default): 16 check bytes a block, which put 8 wrong bytes right, where level 0 sizes them to the block (2 to 8). 200 frames on 1200 baud AFSK with noise: where level 0 gets 80 through, level 1 gets 166 (read by the RT-880G's decoder; read by Dire Wolf with its best settings, 87 where it got 10; read by the DM-32 itself with a little less noise, 181 where it got 89). In this firmware's own noise test (`tests/aprs_test.c`, 40 frames): 38 where it got 25, 13 where it got 1. The price: 8 to 14 more bytes a frame, 0.09 s at 1200 baud. **Radios that have not been updated read it**: the header says the level, and every receiver of the ecosystem, and Dire Wolf, read both already. A frame of more than 249 bytes of text goes out as AX.25 (269 before).
- A change common to the ecosystem (`aprs-core`): the trackers, the iGate and the RT-880G send the same. *APRS > Setup > FEC* is unchanged: it is still *IL2P+CRC*.
- 16 bytes of flash. `src/il2p.c` (`IL2P_TX_MAXFEC`).

**Español**

Compilada y comprobada en el PC; sin probar aún en la radio.

- **IL2P se emite con su corrección de errores al máximo** (el nivel 1 de IL2P, «max FEC», que es el que Dire Wolf usa de fábrica): 16 bytes de control por bloque, que corrigen 8 bytes erróneos, donde el nivel 0 los ajusta al tamaño (de 2 a 8). 200 tramas en AFSK 1200 con ruido: donde el nivel 0 hace llegar 80, el nivel 1 hace llegar 166 (leyendo con el decodificador de la RT-880G; con Dire Wolf en su mejor ajuste, 87 donde eran 10; con el propio DM-32 y algo menos de ruido, 181 donde eran 89). En la prueba de ruido de este firmware (`tests/aprs_test.c`, 40 tramas): 38 donde eran 25, y 13 donde era 1. El precio: de 8 a 14 bytes más por trama, 0,09 s a 1200 baudios. **Lo leen las radios sin actualizar**: la cabecera dice el nivel, y todos los receptores del ecosistema, y Dire Wolf, leían ya los dos. Una trama de más de 249 bytes de texto sale como AX.25 (antes, 269).
- Es un cambio común al ecosistema (`aprs-core`): los trackers, el iGate y la RT-880G emiten igual. *APRS > Setup > FEC* no cambia: sigue siendo *IL2P+CRC*.
- 16 bytes de flash. `src/il2p.c` (`IL2P_TX_MAXFEC`).

## 2.1.24

**English**

Built and checked on the PC; not tried on a radio yet.

- **APRS 1200 with a weak signal: more frames and hardly a wrong one.** When a frame comes in with a bad CRC the radio tries to put one or two bits right. It used to try every bit of the frame, and one in a hundred of the frames mended that way was wrong: a frame with more errors than can be mended, whose CRC then matched by chance. Now the demodulator says which bits it was unsure of (how far each tone fell from the level it cuts at), and only those are tried: one unsure tone, or two. WA8LMF TNC Test CD at 8 kHz with noise added (24 runs of tracks 1 and 2): 14 141 good frames and 24 wrong ones before; **15 166 and 1** now. The CD as it is: 985, 946, 100 and 102 frames on its four tracks (980, 939, 100, 99 before; Dire Wolf 1.8 on the same files: 978, 927, 100, 99), every one checked against a second decoder.
- **APRS FSK 4800**: no bit mending any more. In FSK one bit wrong on the air is up to six in the frame; the mending recovered no frame at all in the tests and now and then let a wrong one through. FX.25 and IL2P correct as before.
- 0.6 KB of flash and 0.4 KB of RAM. `src/ax25.c` (`ax25_rx_bitq`, `fix_bits`), `src/afsk.c`, `src/fsk48.c`; 8 new checks in `tests/aprs_test.c`.

**Español**

Compilada y comprobada en el PC; sin probar aún en la radio.

- **APRS a 1200 con señal floja: más tramas y casi ninguna equivocada.** Cuando una trama llega con el CRC mal, la radio prueba a arreglar uno o dos bits. Probaba todos los bits de la trama, y de cada cien arregladas así una salía equivocada: una trama con más errores de los que se pueden arreglar, cuyo CRC cuadraba por azar. Ahora el demodulador dice de qué bits no estaba seguro (lo lejos que cayó cada tono del nivel donde corta) y solo se prueban esos: un tono dudoso, o dos. CD de pruebas de WA8LMF a 8 kHz con ruido añadido (24 pasadas de las pistas 1 y 2): antes 14 141 tramas buenas y 24 equivocadas; ahora **15 166 y 1**. El CD tal cual: 985, 946, 100 y 102 tramas en sus cuatro pistas (antes 980, 939, 100 y 99; Dire Wolf 1.8 con los mismos archivos: 978, 927, 100 y 99), todas contrastadas con un segundo decodificador.
- **APRS FSK a 4800**: ya no se arreglan bits. En FSK un bit mal en el aire son hasta seis en la trama; el arreglo no recuperó ninguna trama en las pruebas y alguna vez dejó pasar una equivocada. FX.25 e IL2P corrigen como antes.
- 0,6 KB de flash y 0,4 KB de RAM. `src/ax25.c` (`ax25_rx_bitq`, `fix_bits`), `src/afsk.c`, `src/fsk48.c`; 8 comprobaciones nuevas en `tests/aprs_test.c`.

## 2.1.23

**English**

- **The CW beacon, the fox and ARTS no longer start by being picked.** In *CW keyer > Down*, the *Mode* row only picks the mode. For the radio to start sending by itself, press `*` and answer *Start ...?* with OK; `*` again stops it, and so does changing the mode. Before, two presses of a side key on that row left the radio transmitting by itself every minute.
- **A standing notice while it sends by itself**: the status bar shows **BCN**, **FOX** or **ARTS** in orange, on every screen.
- **Whoever had one of those modes on will find it stopped** after updating: start it again with `*`. `#` still sends once.

**Español**

- **La baliza CW, el zorro y ARTS ya no arrancan solos al elegirlos.** En *CW keyer > Down*, la fila *Mode* solo elige el modo. Para que la radio empiece a emitir por su cuenta hay que pulsar `*` y confirmar con OK la pregunta *Start ...?*; `*` otra vez lo para, y cambiar de modo también. Antes bastaban dos pulsaciones de una tecla lateral en esa fila para dejar la radio emitiendo sola cada minuto.
- **Aviso fijo mientras emite sola**: la barra de estado muestra **BCN**, **FOX** o **ARTS** en naranja, en todas las pantallas.
- **Quien tuviera uno de esos modos activo lo encontrará parado** tras actualizar: se arranca de nuevo con `*`. `#` sigue enviando una vez.

## 2.1.22

**English**

- **APRS 1200 receive no longer depends on the audio level.** The demodulator works in integers and lost frames with quiet audio: on the WA8LMF TNC Test CD at 8 kHz, track 2 at a quarter of its level gave 568 frames of 940, at a sixteenth 7; now 938 and 943. The audio is brought to one level before the correlators (it follows the peak: up at once, so nothing clips; down in an eighth of a second; never more than 64 times). At its own level nothing changes: 980, 939, 100 and 99 on the four tracks.
- **Positions with the hemisphere in lower case** (`3301.22n/11653.34w`) are read. The specification wants capitals; Dire Wolf, aprx and aprslib read them too.
- **Raw GPS packets** (`$GPRMC`, `$GPGGA`): besides the position, the speed and course from RMC and the altitude from GGA, as Dire Wolf reads them.
- The parser and its 71 cases are those of `aprs-core`. With it, the 846 different frames of the CD's tracks 1 and 2 give the same position, speed, course and altitude as Dire Wolf.
- **P25 Phase 2 (TDMA) receive.** With *P25 trunking* on, a call granted on a two-slot channel is now followed: the radio goes to its carrier and its slot, and the voice plays through the Baofeng codec, the one DMR uses. It used to say "Phase 2: can't follow". Receive only and no keys: an encrypted call is not heard. The bursts, their codes and the receive engine are RadioFoundry / M17Forge's (MIT); the demodulator and the framer are this firmware's. **Checked on the PC with a modeled signal; not yet with a real network.** 8.8 KB of flash.

**Español**

- **La recepción de APRS a 1200 ya no depende del nivel del audio.** El demodulador trabaja con enteros y con audio flojo perdía tramas: en el CD de pruebas de WA8LMF a 8 kHz, la pista 2 a la cuarta parte de su nivel daba 568 tramas de 940, y a la decimosexta parte 7; ahora 938 y 943. El audio se lleva a un nivel fijo antes de los correladores (sigue el pico: sube en el acto, así que nada se recorta; baja en un octavo de segundo; nunca más de 64 veces). A su nivel no cambia nada: 980, 939, 100 y 99 en las cuatro pistas.
- **Posiciones con el hemisferio en minúsculas** (`3301.22n/11653.34w`): se leen. La norma pide mayúsculas; Dire Wolf, aprx y aprslib también las leen.
- **GPS en crudo** (`$GPRMC`, `$GPGGA`): además de la posición, la velocidad y el rumbo de RMC y la altitud de GGA, como las lee Dire Wolf.
- El analizador y sus 71 casos son los de `aprs-core`. Con él, las 846 tramas distintas de las pistas 1 y 2 del CD dan la misma posición, velocidad, rumbo y altitud que Dire Wolf.
- **P25 fase 2 (TDMA) en recepción.** Con *P25 trunking* activo, una llamada concedida en un canal de dos slots ya se sigue: la radio va a su portadora y a su slot y la voz sale por el códec de Baofeng, el mismo de DMR. Antes decía «Phase 2: can't follow». Solo recepción y sin claves: una llamada cifrada no se oye. Las ráfagas, sus códigos y el motor de recepción son de RadioFoundry / M17Forge (MIT); el demodulador y el entramador son de este firmware. **Comprobado en el PC con una señal modelada; aún no con una red real.** 8,8 KB de flash.

## 2.1.21

**English**

- **66 KB more flash freed: the APRS symbols live in the data memory.** The 192 symbol pictures leave the firmware. The web installer loads them into the radio when you press **Connect to WAVE-X+**, only if they are missing or of another version. Free flash goes from 79 to 145 KB.
- **After updating, connect the radio to the page once.** Until then the APRS lists and map show no symbol and the radio says so on opening APRS (*Symbols missing: web installer*). Everything else works the same.
- **About** no longer shows the small logo; the start-up screen is unchanged.

**Español**

- **Otros 66 KB de flash libres: los símbolos APRS van en la memoria de datos.** Los 192 dibujos de los símbolos salen del firmware. El instalador web los carga en la radio al pulsar **Connect to WAVE-X+**, solo si faltan o son de otra versión. La flash libre pasa de 79 a 145 KB.
- **Después de actualizar, conecta una vez la radio a la página.** Hasta entonces las listas y el mapa de APRS salen sin símbolo y la radio lo avisa al abrir APRS (*Symbols missing: web installer*). Todo lo demás funciona igual.
- **About** ya no lleva el logo pequeño; la pantalla de arranque no cambia.

## 2.1.20

**English**

- **Satellites: only the ones the radio can work.** The web installer no longer downloads whole CelesTrak groups: it offers a list to tick (up to 10) with FM voice on 2 m / 70 cm (ISS, SO-50, AO-91, AO-123, SO-131...) and the APRS digipeaters on 145.825, from AMSAT's live FM satellite list. Each is written with its frequencies, tone and a note.
- **APRS through a satellite.** On *ISS APRS* (or *SONATE-2*, *NO-44*), OK follows the satellite with its Doppler and APRS goes through it: **P2** sends your beacon with the path `ARISS,WIDE2-1`, and what the satellite repeats shows as a station heard. When the pass ends your APRS frequency is back. See the APRS guide.
- **35 KB more flash freed.** The fonts and the icons are kept without their blank parts; the screen is the same. Free flash goes from 44 to 79 KB.

**Español**

- **Satélites: solo los que la radio puede trabajar.** El instalador web ya no descarga grupos enteros de CelesTrak: ofrece una lista para marcar (hasta 10) con voz FM en 2 m / 70 cm (ISS, SO-50, AO-91, AO-123, SO-131…) y los digipetidores APRS de 145.825, tomada de la lista de satélites FM en servicio de AMSAT. Cada uno se escribe con sus frecuencias, su tono y una nota.
- **APRS por satélite.** En *ISS APRS* (o *SONATE-2*, *NO-44*), OK sigue al satélite con su Doppler y el APRS pasa a ir por él: **P2** envía tu baliza con la ruta `ARISS,WIDE2-1` y lo que repite el satélite sale como estación oída. Al acabar el pase vuelve tu frecuencia de APRS. Ver la guía de APRS.
- **35 KB más de flash libres.** Las fuentes y los iconos se guardan sin sus zonas vacías; la pantalla es idéntica. La flash libre pasa de 44 a 79 KB.

## 2.1.19

**English**

- **Another 11 KB of RAM freed.** Three buffers only the main loop uses (the PC link's, the working copies of the settings and the satellite list) move to a part of the memory shared with the modem that nothing used. The stack's margin goes from 7.9 to 19 KB. Nothing changes on screen; *Tools > Radio check* adds "Cold ok" to its last line.

**Español**

- **Otros 11 KB de RAM libres.** Tres búferes que solo usa el bucle principal (el del enlace con el PC, las copias de trabajo de los ajustes y la lista de satélites) pasan a una parte de la memoria compartida con el módem que estaba sin usar. El margen de pila sube de 7,9 a 19 KB. No cambia nada a la vista; *Tools > Radio check* añade «Cold ok» a su última línea.

## 2.1.18

**English**

- **31 KB of flash and 7.7 KB of RAM freed.** Free flash goes from 13 to 44 KB and the stack's margin from 24 bytes to 7.9 KB: room for new functions. The largest part was the encoder of the third-party IMBE vocoder, which nothing had used since 1.1.2 and was still inside (20 KB). The voice received in P25 and C4FM VW does not change.
- **The SCOPE app (the band scope) was taken out.** *HUNT* still looks for the strongest signals.
- **APRS at 300 bd on HF was taken out**; it only received. *Modem* is now *AFSK 1200*, *FSK 4800* or *Off*; a radio set to *HF 300 bd* goes back to *AFSK 1200*.

**Español**

- **31 KB de flash y 7,7 KB de RAM libres.** La flash libre pasa de 13 a 44 KB y el margen de pila de 24 bytes a 7,9 KB: sitio para funciones nuevas. Lo que más pesaba era el codificador del vocoder IMBE de terceros, que nadie usaba desde la 1.1.2 y seguía dentro (20 KB). La voz recibida en P25 y C4FM VW no cambia.
- **Quitada la app SCOPE** (el analizador de banda). *HUNT* sigue buscando las señales más fuertes.
- **Quitado el APRS de 300 bd en HF**, que solo recibía. *Modem* queda en *AFSK 1200*, *FSK 4800* y *Off*; si tenías *HF 300 bd*, vuelve a *AFSK 1200*.

## 2.1.17

**English**

- **Fixed: APRS beacons did not go out with the squelch open.** With the squelch at 0, or opened by noise on the APRS frequency, everything stopped at "Channel busy": no automatic beacons, messages or acks. Now an open squelch holds them only for its first 3 s; a packet the modem hears still does.
- **The card of an APRS station heard, in the middle.** With the APRS app closed, a station heard comes in a card under the frequency (it was a strip at the top): symbol and kind, callsign, distance and bearing, movement or weather, how it came and its text. OK opens its card; Back closes it.

**Español**

- **Arreglado: las balizas APRS no salían con el squelch abierto.** Con el squelch a 0, o abierto por el ruido en la frecuencia APRS, todo quedaba en «Channel busy»: ni balizas automáticas, ni mensajes, ni acuses. Ahora el squelch abierto solo retiene sus 3 primeros segundos; un paquete que oye el módem sigue reteniendo.
- **Tarjeta de estación APRS oída, en el centro.** Con la app APRS cerrada, la estación oída sale en una tarjeta bajo la frecuencia (antes una tira arriba): símbolo y tipo, indicativo, distancia y rumbo, movimiento o tiempo, por dónde llegó y su texto. OK abre su ficha; Back la cierra.

## 2.1.16

**English**

- **Nearest VORs in the AIR app.** *AIR > OK > Near VOR* shows the 100 nearest, with the distance and bearing from your GPS; OK tunes. When the Morse ident is confirmed, the card gives the name, the distance and the bearing, or "not in the list" if your list does not have it.
- **VOR installer** (`vor.html`, with a button in the web configurator). It downloads OurAirports' data, filters it by country and by distance from you, and sends it to the radio: 1152 fit. For Spain, 7 stations are corrected and 8 added from ENAIRE's AIP. The list stays when the firmware is updated. **It is to listen and identify, not to navigate.**
- **An APRS beacon with one key.** *Settings > Keys*: the job **APRS beacon** can go on SK1, SK2 and on SK1, SK2, P1 and P2 held. It sends a beacon from the home screen and comes back to your frequency.
- **New APRS guide**: use, how it works and the 48 rows of *APRS setup*.
- **Fixed:** *Back* from the AIR and Marine lists left remains on the screen, and in AIR it changed the label without changing the frequency.

**Español**

- **VOR cercanos en la app AIR.** *AIR > OK > Near VOR* muestra los 100 más cercanos, con distancia y rumbo desde tu GPS; OK sintoniza. Al confirmarse el ident Morse, la tarjeta pone el nombre, la distancia y el rumbo, o «not in the list» si no está en tu lista.
- **Instalador de VOR** (`vor.html`, con un botón en el configurador web). Descarga la base de OurAirports, la filtra por países y por distancia a tu posición, y la envía a la radio: caben 1152. En España lleva 7 estaciones corregidas y 8 añadidas con el AIP de ENAIRE. La lista se conserva al actualizar el firmware. **Es para escuchar e identificar, no para navegar.**
- **Baliza APRS con una tecla.** *Settings > Keys*: la acción **APRS beacon** se puede poner en SK1, SK2 y en las pulsaciones largas de SK1, SK2, P1 y P2. Envía una baliza desde la pantalla principal y vuelve a tu frecuencia.
- **Guía de APRS nueva**: uso, funcionamiento y las 48 filas de *APRS setup*.
- **Arreglado:** al volver con *Back* desde las listas de AIR y Marine quedaban restos en pantalla, y en AIR cambiaba el rótulo sin cambiar la frecuencia.

## 2.1.15

**English**

- **VOR / ILS Morse ident in the AIR app.** Read by itself on 108–118 MHz, at the slow speed VORs use (6 to 14 WPM) and with a weak signal. Heard twice (three times for two letters), the card shows it large as *ident confirmed*; it goes on a change of frequency or after 60 s without it. Tried on the radio by EA7JRS with a weak signal in noise.
- **With the guard on.** Entering by the *NAV VOR/ILS* category, the 121.500 guard kept the decoder off. It now decodes, and **the 121.500 guard stops while on 108–118 MHz** (its looks would cut the letters); it comes back by itself on leaving that band.
- **A larger VOR card**, with the ident large and the text received under it.
- **CW: every *CW pitch*.** At 350, 450, 550, 650, 750, 850 or 950 Hz the CW decoder read nothing; it now works at all of them, 300 to 1000 Hz. Tried on the radio.

**Español**

- **Ident Morse de VOR / ILS en la app AIR.** Se lee solo en 108–118 MHz, a la velocidad lenta de los VOR (6 a 14 WPM) y con señal débil. Al oírlo dos veces (tres si son dos letras) la tarjeta lo muestra en grande como *ident confirmed*; se borra al cambiar de frecuencia o tras 60 s sin oírlo. Probado en la radio por EA7JRS con señal débil bajo ruido.
- **Con la guardia puesta.** Al entrar por la categoría *NAV VOR/ILS*, la guardia de 121.500 dejaba el decodificador apagado. Ahora decodifica, y **la guardia de 121.500 se detiene mientras se está en 108–118 MHz** (sus saltos cortarían las letras); vuelve sola al salir de esa banda.
- **Tarjeta del VOR más grande**, con el ident en grande y debajo el texto recibido.
- **CW: todos los tonos de *CW pitch*.** Con 350, 450, 550, 650, 750, 850 o 950 Hz el decodificador de CW no leía nada; ahora funciona con todos, de 300 a 1000 Hz. Probado en la radio.

## 2.1.14

APRS conformance: the DM-32 catches up with the shared `aprs-core`, so the APRS format and logic are **identical** across the whole ecosystem (tracker, iGate, Android app, sat-aprs). Checked on the PC with the same conformance vectors; no screen or usage changes. · Conformidad APRS: el DM-32 se pone al día con el núcleo común `aprs-core`, para que el formato y la lógica APRS sean **idénticos** en todos los equipos (tracker, iGate, app Android, sat-aprs). Comprobado en el PC con los mismos vectores; sin cambios de pantalla ni de uso.

**English**

- **Locator at 180° E.** The Maidenhead locator wrapped wrongly right at the antimeridian (180° E); it now takes that case (mandatory in the IARU tests).
- **APRS, IL2P and keyer in step with `aprs-core`.** Corrections from the shared-core review (same files and vectors as `aprs-core`, `tests/aprs.tsv`), so the DM-32 does not diverge from the other devices.
- **Correct PHGR.** The PHGR rate digit is read only with its bar; PHG vectors added.
- **Messages: braces are not a number.** A `{` in a message's text is no longer mistaken for the sequence number.
- **Messages: a repeat by number and text.** A repeated message is recognised by its number **and** its text, not the number alone.
- **Finer SmartBeaconing.** The low-speed turn is computed without rounding to whole mph.

**Español**

- **Localizador en 180° E.** El localizador Maidenhead daba la vuelta mal justo en el antimeridiano (180° E); ahora toma ese caso (obligatorio en las pruebas de la IARU).
- **APRS, IL2P y manipulador al día con `aprs-core`.** Correcciones de la revisión del núcleo común (mismos ficheros y vectores que `aprs-core`, `tests/aprs.tsv`), para no divergir del resto de equipos.
- **PHGR correcto.** El dígito de tasa de PHGR se interpreta solo con su barra; añadidos vectores de PHG.
- **Mensajes: las llaves no son número.** Un `{` en el texto de un mensaje ya no se confunde con el número de secuencia.
- **Mensajes: repetido por número y texto.** Un mensaje repetido se reconoce por su número **y** su texto, no solo por el número.
- **SmartBeaconing más fino.** El giro a baja velocidad se calcula sin redondear a mph enteras.

## 2.1.13

Marine and aviation modes, repeaters and satellites. Checked on the PC with the simulator; a real weak VOR ident is a radio test. · Modos marítimo y aeronáutico, repetidores y satélites. Comprobado en el PC con el simulador; el ident real de un VOR débil es prueba de radio.

**English**

- **Dedicated marine (sea-walkie) and aviation (cockpit) home.** Each mode's main screen now matches the approved preview: marine shows group · VFO · power on top, the big centred **CH NN** with its role and frequency, a **B WATCH** card (the VFO B guard) and the radio's **native S-meter**; aviation shows **AM + role**, the big frequency, the step + AM filter, the S-meter and a **VFO B GUARD 121.500** card.
- **The Marine app opens straight into the sea-walkie.** No sub-menu: it opens the operating view. The **DSC** (ch 70) and **406 MHz** decoders run in the background and distress pops its own card; **AIS** is in the APRS list; the **channel list** (INT / USA / CAN groups) and the **watch choice** (CH 16 / DSC 70 / EPIRB 406 / AIS / tri) are reached from the walkie with **OK** and the **✱** key.
- **Cockpit keys.** Aviation: **✱** selects the **8.33 / 25 kHz** step. Marine: **✱** cycles the VFO B watch. **P1 / P2** set the squelch with an on-screen note (P1 down to 0 = open).
- **Clean exit.** Leaving marine / aviation / satellite puts **VFO B** back as it was before the app (the mode's guard / watch / uplink no longer lingers), and the screen is fully redrawn.
- **VOR / ILS ident in aviation.** A VOR/ILS Morse ident is at **1020 Hz**; on NAV frequencies (108–118 MHz) the decoder centres there to pull it out of the noise, the ident refreshes in Air AM too, and the cockpit shows its panel.
- **Automatic repeater shift at 145.800.** The Region 1 2 m output range excluded exactly 145.800 MHz; it now takes it (−600 kHz).
- **Repeaters: the installer reads RepeaterBook's KML.** The **KML** (map) export is the one that carries coordinates outside North America, so the DM-32 list comes out **sorted by distance** with your local repeaters first. The input is derived from the Region 1 standard shift (2 m −600 kHz, 70 cm −1.6 MHz). CSV, CHIRP, Anytone and JSON still work.
- **Satellites: the installer filters the working ones.** The "amateur" option uses the real satellite base (2 m / 70 cm), with short OSCAR-style names (RS-44, SO-50, ISS…).

**Español**

- **Pantalla dedicada de los modos marítimo (sea-walkie) y aeronáutico (cockpit).** La pantalla principal de cada modo se dibuja ya como la vista previa aprobada: en marino, grupo · VFO · potencia arriba, el canal **CH NN** grande y centrado con su rol y frecuencia, panel **B WATCH** (la guardia en VFO B) y el **S-meter nativo** de la radio; en aeronáutico, **AM + rol**, la frecuencia grande, el paso + filtro AM, el S-meter y el panel **VFO B GUARD 121.500**.
- **La app Marine entra directa al walkie.** Sin submenú: abre la vista de operación. Los decodificadores **DSC** (canal 70) y **406 MHz** corren de fondo y el socorro salta su tarjeta solo; el **AIS** va en la lista APRS; la **lista de canales** (grupos INT / USA / CAN) y la **selección de guardia** (CH 16 / DSC 70 / EPIRB 406 / AIS / tri) se alcanzan desde el walkie con **OK** y la tecla **✱**.
- **Teclas del cockpit.** Aeronáutico: **✱** selecciona el paso **8,33 / 25 kHz**. Marino: **✱** cicla la guardia de VFO B. **P1 / P2** ajustan el squelch con aviso en pantalla (P1 hasta 0 = abierto).
- **Salida limpia.** Al salir de marino / aeronáutico / satélite, la **VFO B** vuelve a como estaba antes de abrir la app (ya no se queda la guardia / escucha / enlace del modo), y la pantalla se redibuja entera.
- **Baliza VOR / ILS en aeronáutico.** El identificador Morse de un VOR/ILS va a **1020 Hz**; en las frecuencias NAV (108–118 MHz) el decodificador se centra ahí para sacarlo del ruido, el ident se refresca también en AM de aire y el cockpit muestra su panel.
- **Desplazamiento automático de 145.800.** El rango de salidas de repetidor de 2 m de la Región 1 excluía justo 145.800 MHz; ahora la coge (−600 kHz).
- **Repetidores: el instalador lee el KML de RepeaterBook.** El export **KML** (el del mapa) es el que trae coordenadas fuera de Norteamérica, así que la lista del DM-32 sale **ordenada por distancia** con los repetidores de tu zona primero. La entrada se calcula con el salto estándar de la Región 1 (2 m −600 kHz, 70 cm −1,6 MHz). Siguen valiendo CSV, CHIRP, Anytone y JSON.
- **Satélites: el instalador filtra los operativos.** La opción «amateur» usa la base real de satélites (2 m / 70 cm), con nombres cortos tipo OSCAR (RS-44, SO-50, ISS…).

## 2.1.12

Safety and stability fixes. Built and checked on the PC; nothing here tried on a radio yet. · Correcciones de seguridad y estabilidad. Comprobadas en el PC; nada probado aún en una radio.

**English**

- **Self-keyed FM tone / CW on a digital channel.** A CW beacon, the fox, ARTS and the EAI (SOS) ident/alert are generated in FM. On a DMR channel they went out through the digital vocoder with no voice, so no one heard them. A tone or CW the radio keys for itself now **transmits in FM even when the channel is digital**; normal digital voice is unchanged.
- **Mic muted during the 1200-baud APRS beacon.** The mic was left open during the beacon and leaked room audio into the transmission; it is now muted for the length of the beacon.
- **Auto light/dark theme follows real sunrise/sunset.** The dark switch was re-checked every N main-loop passes, not on a clock, so on a busy screen it lagged the real sunset by minutes. It is now time-based and lands within ~20 s of the real sunrise/sunset.
- **Steadier GPS under load.** The GPS UART has only a 16-byte FIFO; a full-screen redraw at 9600 baud overran it and dropped NMEA sentences (a jittery fix). The FIFO is now drained into a ring **during** the redraw, so no bytes are lost. The module (ATGM336H-5N31) is already GPS+BeiDou from the factory; real sensitivity is in the antenna.

**Español**

- **Tono/CW autogenerado en FM sobre canal digital.** Una baliza de CW, el *fox*, el ARTS y el identificador/aviso del EAI (SOS) se generan en FM. En un canal DMR salían por el vocoder digital sin voz y nadie los oía. Ahora un tono o CW que el equipo se manda a sí mismo **transmite en FM aunque el canal sea digital**; la voz digital normal no cambia.
- **Micro silenciado en la baliza APRS de 1200 baudios.** El micro iba abierto durante la baliza y colaba audio de la sala en la transmisión; ahora se silencia mientras dura la baliza.
- **Tema claro/oscuro automático al orto/ocaso.** El cambio a oscuro se reevaluaba por número de vueltas del bucle, no por reloj, así que en pantallas cargadas se retrasaba minutos respecto al ocaso real. Ahora va por tiempo y cae a ≤20 s del orto/ocaso real.
- **GPS más estable bajo carga.** La UART del GPS solo tiene un FIFO de 16 bytes; un redibujado a pantalla completa a 9600 baudios lo desbordaba y perdía sentencias NMEA (fix a tirones). Ahora el FIFO se vacía a un anillo **durante** el redibujado, sin perder bytes. El módulo (ATGM336H-5N31) ya usa GPS+BeiDou de fábrica; la sensibilidad de verdad está en la antena.

## 2.1.10

Field report by Mathias Maidana (ZP5DXS); thanks. · Informe de campo de Mathias Maidana (ZP5DXS); gracias.

**English**

- **External straight key / accessory PTT (CW).** On the Baofeng K1 connector the key is the **PTT line** of the accessory jack: a speaker-mic's PTT, or a key wired **PTT-to-ground across the K1 plug** (the 3.5 mm side carries Mic/PTT, ground is on the 2.5 mm side — a lone mono 3.5 mm plug shorts +V to PTT and does nothing). With **Settings > CW > External key = Straight**, that PTT line keys CW (read raw; the serial mask is only for a programming cable on the same line). A speaker-mic that transmits in FM will key CW here.
- **ADC scan in Radio check.** Tools > Radio check shows **`0:n 1:n … 7:n`** (all ADC channels live), a diagnostic for wiring external accessories.

**Español**

- **Llave recta externa / PTT del accesorio (CW).** En el conector Baofeng K1 la llave es la **línea PTT** del jack de accesorios: el PTT de un microauricular, o una llave cableada **PTT↔masa en el conector K1** (el lado de 3,5 mm lleva Mic/PTT y la masa está en el de 2,5 mm — un jack mono suelto de 3,5 mm une +V con PTT y no hace nada). Con **Ajustes > CW > External key = Straight**, esa línea PTT manipula en CW (lectura en bruto; la máscara de serie es solo para un cable de programación en la misma línea). Un microauricular que transmita en FM manipulará aquí en CW.
- **Escáner ADC en Radio check.** Tools > Radio check muestra **`0:n 1:n … 7:n`** (todos los canales del ADC en vivo), un diagnóstico para cablear accesorios externos.

## 2.1.9

Field report by Mathias Maidana (ZP5DXS) on 2.1.8; thanks. · Informe de campo de Mathias Maidana (ZP5DXS) sobre la 2.1.8; gracias.

**English**

- **External straight key (CW) keys again.** With **External key = Straight**, the key on the PTT line did nothing: it was read through the serial-traffic mask, and each CW make/break looks like a UART break, so the mask swallowed the key. It is now read raw (the jack is a key, not a serial cable), so it keys CW normally.
- **No "Mic TX" warning in CW.** The digital-voice mic-level helper ("Mic TX low / Raise Mic TX in Settings") wrongly fired in Mode CW, which has no mic. It now runs only in the digital voice modes (DMR, P25, NXDN, YSF, M17, D-STAR). The "TX Mid  N s" line under the S-meter while keying is just the normal transmit indicator.

**Español**

- **La llave recta externa (CW) vuelve a manipular.** Con **External key = Straight**, la llave en la línea PTT no hacía nada: se leía a través de la máscara de tráfico serie, y cada cierre/apertura de CW parece un *break* de la UART, así que la máscara se la tragaba. Ahora se lee en bruto (el jack es una llave, no un cable serie) y manipula CW con normalidad.
- **Sin aviso «Mic TX» en CW.** El ayudante de nivel de micro de voz digital («Mic TX low / Raise Mic TX in Settings») saltaba por error en modo CW, que no tiene micro. Ahora solo corre en los modos de voz digital (DMR, P25, NXDN, YSF, M17, D-STAR). La línea «TX Mid  N s» bajo el S-meter al manipular es solo el indicador normal de transmisión.

## 2.1.8

Field report by Mathias Maidana (ZP5DXS) on 2.1.6; thanks. · Informe de campo de Mathias Maidana (ZP5DXS) sobre la 2.1.6; gracias.

**English**

- **CW offset (zero-beat trim):** a new **Settings > CW > CW offset** (0 to ±300 Hz) shifts the received CW tone so it matches your chosen pitch, and the Morse **decoder now follows the pitch** instead of a fixed set of bins. Index 0 = no trim, so radios keep today's behaviour.
- **SSB offset:** the USB/LSB carrier offset was fixed at ±1500 Hz. **Settings > SSB offset** now picks it (1500/1200/1000/800/500/**0** Hz), applied to both sidebands; **0 Hz puts the carrier on the dial** (LSB zero-offset). Index 0 = 1500 Hz, so nothing changes unless you set it.
- **Satellites from a local TLE file:** when the browser or network blocks the live CelesTrak fetch, the installer now has a **file picker** — download the TLE file from celestrak.org and load it locally. The CelesTrak error points at it. (The write format itself was already correct.)
- **Top-bar mode badges fit:** the AVIATION badge is now **AIR** and MARITIME is **MARINE**, so they no longer clip in the status bar.
- **TX level no longer overlaps the CW line:** while keying CW, "TX High  N s" could run into "CW  A1A  NN WPM"; the decoded WPM is hidden on transmit and the mode line is dropped whenever it would overlap the level/TX line.

**Español**

- **CW offset (batido cero):** nuevo **Ajustes > CW > CW offset** (0 a ±300 Hz) que desplaza el tono CW recibido para que coincida con tu pitch, y el **decodificador Morse sigue ahora al pitch** en vez de unas campanas fijas. Índice 0 = sin ajuste, así que las radios mantienen el comportamiento actual.
- **SSB offset:** el offset de portadora USB/LSB era fijo en ±1500 Hz. **Ajustes > SSB offset** lo elige ahora (1500/1200/1000/800/500/**0** Hz), aplicado a ambas bandas laterales; **0 Hz deja la portadora en el dial** (LSB con offset cero). Índice 0 = 1500 Hz, así que no cambia nada salvo que lo ajustes.
- **Satélites desde un fichero TLE local:** cuando el navegador o la red bloquean la descarga en vivo de CelesTrak, el instalador tiene ya un **selector de fichero** — descarga el .tle de celestrak.org y cárgalo en local. El error de CelesTrak apunta a esa vía. (El formato de escritura ya era correcto.)
- **Insignias de modo de la barra superior:** la insignia AVIATION pasa a **AIR** y MARITIME a **MARINE**, para que no se recorten.
- **El nivel de TX ya no se solapa con la línea CW:** transmitiendo en CW, «TX High  N s» podía invadir «CW  A1A  NN WPM»; el WPM decodificado se oculta al transmitir y la línea de modo se recorta siempre que fuese a solaparse con la de nivel/TX.

## 2.1.7

**English**

- **CW memory keyer:** the old Morse tool is now a memory keyer with **four message memories kept in flash**. In Mode CW, **1–4 send** a memory on the air; **OK** edits the picked one (T9 typing, `*` inserts `{CALL}`); `{CALL}/{LOC}/{VBAT}` expand on send as in the beacon. Reached from **Settings > CW > CW keyer** (no longer in Tools). The automatic beacon stays, its sixth text now "Memory n".
- **CW pitch and filter widened:** pitch **300–1000 Hz in 50 Hz steps** (was 700/600/800) and an audio filter of **six widths** (50/100/150/250/350/500 Hz, was 225/100/500). Defaults 700 Hz / 250 Hz.
- **CW keyer weight:** the dash/dot ratio **2.5–4.5** (default 3.0, the usual 3:1).
- **CW zero-beat (SPOT and ZIN):** two assignable key actions (Settings > Keys). **SPOT** sounds a reference tone at the CW pitch to zero-beat a station by ear; **ZIN**, on the VFO in Mode CW, measures the received tone and moves the dial so it lands on the pitch.
- **CW auto character spacing (ACS):** with it on, the keyer holds a new character off until a full 3-dit character space, cleaning up loose spacing (squeezed elements within a character are unaffected).
- **Marine and aviation open straight into their mode:** the Marine CH and Air apps now land on the dedicated screen (channel / cockpit) instead of a list; the frequency list is one **OK**-tap away (OK-hold still opens Settings, Back leaves with confirm).
- **Repeaters:** the list shows just the **callsign and the distance**; **OK tunes the repeater onto the VFO** (output, input offset and access tone) so it can be worked. Digital repeaters keep channel mode (their colour code / timeslot / talkgroup).

**Español**

- **Manipulador de memorias CW:** el antiguo Morse es ahora un keyer con **4 memorias en flash**. En modo CW, **1–4 envían** una memoria al aire; **OK** edita la elegida (teclado T9, `*` inserta `{CALL}`); `{CALL}/{LOC}/{VBAT}` se expanden al enviar, como en la baliza. Se abre desde **Ajustes > CW > CW keyer** (ya no está en Herramientas). La baliza automática sigue, con su texto 6 = «Memory n».
- **Pitch y filtro CW ampliados:** pitch **300–1000 Hz en pasos de 50** (antes 700/600/800) y filtro de audio de **6 anchos** (50/100/150/250/350/500 Hz, antes 225/100/500). Por defecto 700 Hz / 250 Hz.
- **Peso del manipulador CW:** relación raya/punto **2.5–4.5** (por defecto 3.0, el 3:1 habitual).
- **Zero-beat CW (SPOT y ZIN):** dos acciones asignables a tecla (Ajustes > Keys). **SPOT** suena un tono de referencia al pitch para batir cero de oído; **ZIN**, en modo CW sobre el VFO, mide el tono recibido y mueve el dial para dejarlo en el pitch.
- **Espaciado automático CW (ACS):** con él activo, el manipulador retiene un carácter nuevo hasta completar el espacio de 3 puntos, limpiando el espaciado (los elementos en squeeze dentro de un carácter no se tocan).
- **Marina y aeronáutica abren directas al modo:** las apps Marine CH y Air entran ya en la pantalla dedicada (canal / cabina) en vez de en una lista; la lista de frecuencias queda a un toque de **OK** (OK mantenido sigue abriendo Ajustes, Back sale con confirmación).
- **Repetidores:** la lista muestra solo el **indicativo y la distancia**; **OK sintoniza el repetidor en el VFO** (salida, offset de entrada y tono de acceso) para poder trabajarlo. Los repetidores digitales mantienen modo canal (su código de color / timeslot / grupo).

## 2.1.6

**English**

- **Aviation (cockpit) mode:** picking an air-band frequency in the Air app keeps you on a dedicated screen — the big frequency and the radio's own VFO S-meter, with **121.5 MHz guarded on VFO B** (the aeronautical parallel of the marine DSC/EPIRB watch), an AVIATION badge, and Back-to-confirm before dropping the guard. Receive only below 136 MHz; VOR/ILS stays listen-only with the 1020 Hz Morse ident, no CDI (the hardware can't demodulate the navigation subcarriers).
- **FM broadcast no longer auto-powers-off while playing:** broadcast FM plays through the RDA5807, a separate chip, so Auto off (30 min / 1 h) used to power the radio down mid-song. It now counts FM playback as activity.
- **More from the RDA5807 FM chip:** **FM stereo** (Auto forces mono on a weak signal to cut the hiss / Stereo / Mono), **FM bass** boost, **FM seek** sensitivity (how weak a station the seek stops on), and **FM traffic** (RDS TA/EON): Off / Alert / Switch — Switch hops to the other network's traffic station and comes back when the announcement ends.
- **More from the FD6818:** **Soft mute** (Off / Soft / Strong) — the chip quiets weak, low-SNR audio on its own, cutting the hiss between and during weak signals; the **SNR** reading is shown in the Tools signal diagnostics; and a **voice scrambler** (inversion, FM/AM, both ends must match, off by default).
- **Digital TX mic-level guide:** while transmitting digital, the radio watches the mic peak and warns once per transmission if it is clipping ("lower Mic TX") or too low ("raise it"), so the AMBE+2 encoder gets the level it wants.
- **Build tooling:** the C-SKY toolchain script now builds on Fedora / GCC 15+ and stops on the first failing step instead of reporting success without a compiler — thanks to Vincent Larkin ([#87](https://github.com/EA7JRS/wavexplus/pull/87)). No change to the firmware binary.

**Español**

- **Modo aeronáutico (cabina):** al elegir una frecuencia de banda aérea en la app Air te quedas en una pantalla dedicada — la frecuencia grande y el S-meter nativo del VFO, con **121.5 MHz de guardia en VFO B** (el equivalente aeronáutico de la escucha DSC/EPIRB del marítimo), insignia AVIATION y Back para confirmar antes de soltar la guardia. Solo RX por debajo de 136 MHz; VOR/ILS sigue siendo solo escucha con el ident Morse de 1020 Hz, sin CDI (el hardware no demodula las subportadoras de navegación).
- **La FM broadcast ya no se autoapaga mientras suena:** suena por el RDA5807, un chip aparte, así que el Auto apagado (30 min / 1 h) apagaba la radio a mitad de canción. Ahora cuenta la FM como actividad.
- **Más del chip de FM RDA5807:** **FM stereo** (Auto fuerza mono en señal débil para quitar el siseo / Stereo / Mono), realce de **graves (bass)**, sensibilidad del **seek** (en cuántas emisoras para), y **tráfico FM** (RDS TA/EON): Off / Alert / Switch — Switch salta a la emisora de tráfico de la otra red y vuelve cuando acaba el boletín.
- **Más del FD6818:** **Soft mute** (Off / Soft / Strong) — el chip baja solo el audio débil y de bajo SNR, quitando el siseo entre y durante señales flojas; se muestra la lectura de **SNR** en el diagnóstico de señal; y un **scrambler de voz** (inversión, FM/AM, los dos extremos deben coincidir, apagado de serie).
- **Guía de nivel de micro en TX digital:** al transmitir en digital, la radio vigila el pico del micro y avisa una vez por transmisión si recorta («lower Mic TX») o va demasiado bajo («raise it»), para que el codificador AMBE+2 reciba el nivel que pide.
- **Herramientas de compilación:** el script del toolchain C-SKY ahora compila en Fedora / GCC 15+ y para en el primer paso que falle, en vez de dar éxito sin compilador — gracias a Vincent Larkin ([#87](https://github.com/EA7JRS/wavexplus/pull/87)). No cambia el binario del firmware.

## 2.1.5

**English**

- **CW receive drift fixed:** on SSB/CW the AFC is now turned off (FD6818 register 0x73), so a received CW tone stays fixed at the pitch instead of sliding toward zero-beat over the first characters and snapping back every few seconds. TX was already fine. SSB benefits too (a fixed BFO).
- **CW settings grouped:** all CW parameters (keyer, WPM, paddle, hang, sidetone, practice, filter, pitch) now live in their own **CW** group in Settings, no longer mixed into the Channel group.
- **External straight key:** a straight key wired to the **PTT line** of the accessory jack (3.5 mm sleeve to ground) can key CW. Enable it in **Settings > CW > External key = Straight (PTT)** (off by default). The mic line can't be used (its ADC doesn't change with the key).
- **Satellites, one screen:** the two satellite views are merged into one, and the needle points at the tracked satellite. The app no longer ships factory satellites — it shows only the TLEs you download, and fills the frequencies for the amateur satellites it knows by their NORAD catalog number, so the VFO no longer reads 0 and Doppler tunes. The web installer now fetches the TLEs **live from CelesTrak** when you press the button (no daily copy kept in the repo).
- **SK1 (mode) button:** SK1 now only cycles the mode (FM → analog → digital → FM) and no longer rolls into the memory channels.
- **PMR446 / FRS / GMRS by channel:** the knob steps these bands channel by channel with the standard plan, showing "PMR n" / "CH n".
- **FM broadcast radio:** with the VFO in DMR, turning on the FM radio now silences the DMR audio (the HR_C7000 is held too, not just the analog path).
- **AM/SSB navigation:** turning the knob or Up/Down on AM/SSB is quiet now (the mute holds a little longer after each retune, so no burst of noise per step).
- **Weather is a background guard:** the openable Weather app is gone; **Settings > Weather alert** guards the NOAA channels in the background (the 1050 Hz tone and SAME), like the manual's "triple guard", and pops the alert by itself. OK on that setting opens the SAME area (county code) editor; the APRS heard pop-up now defaults to "All".
- **Maritime (sea-walkie) mode:** picking a marine channel keeps you on a dedicated maritime screen — the big channel and the radio's own VFO S-meter, the CH 16 / DSC / EPIRB watch on VFO B, Up/Down stepping the channels, a MARITIME badge, and Back-to-confirm before leaving (so the distress watch isn't dropped by accident). A DSC distress or a 406 EPIRB beacon pops a distress alert.
- **Aviation (cockpit) mode:** picking an air-band frequency in the Air app keeps you on a dedicated screen — the big frequency and the radio's own VFO S-meter, with **121.5 MHz guarded on VFO B** (the aeronautical parallel of the marine DSC/EPIRB watch), an AVIATION badge, and Back-to-confirm before dropping the guard. Receive only below 136 MHz; VOR/ILS stays listen-only with the 1020 Hz Morse ident, no CDI (the hardware can't demodulate the navigation subcarriers).

**Español**

- **Arreglado el arrastre del tono en RX de CW:** en SSB/CW se apaga ahora el AFC (registro 0x73 del FD6818), así el tono de CW queda fijo en el pitch en vez de deslizarse hacia el batido cero en los primeros caracteres y re-centrarse cada pocos segundos. El TX ya iba bien. La SSB también mejora (BFO fijo).
- **Ajustes de CW agrupados:** todos los parámetros de CW (keyer, WPM, pala, cola, sidetone, práctica, filtro, pitch) están ahora en su propio grupo **CW** en Ajustes, ya no mezclados con el grupo Canal.
- **Llave vertical externa:** una llave vertical conectada a la **línea PTT** del conector de accesorios (base del jack de 3,5 mm a masa) puntea en CW. Se activa en **Ajustes > CW > External key = Straight (PTT)** (apagado de serie). La línea de micro no sirve (su ADC no cambia con la llave).
- **Satélites, una pantalla:** las dos vistas de satélites se unen en una, y la aguja apunta al satélite en seguimiento. La app ya no lleva satélites de fábrica — solo muestra los TLE que descargas y rellena las frecuencias de los satélites de aficionado que conoce por su número de catálogo NORAD, así el VFO ya no marca 0 y el Doppler sintoniza. El instalador web descarga ahora los TLE **en directo desde CelesTrak** al pulsar el botón (sin copia diaria en el repositorio).
- **Botón SK1 (modo):** SK1 solo alterna el modo (FM → analógico → digital → FM) y ya no entra en los canales memorizados.
- **PMR446 / FRS / GMRS por canal:** el dial cambia estas bandas canal a canal con el plan estándar, mostrando "PMR n" / "CH n".
- **FM radio comercial:** con el VFO en DMR, al encender la FM radio ahora se silencia el audio de DMR (se detiene también el HR_C7000, no solo la ruta analógica).
- **Navegación en AM/SSB:** girar el dial o Arriba/Abajo en AM/SSB es silencioso (el mute se mantiene un poco más tras cada reajuste, sin ruido en cada paso).
- **Weather como guardia de fondo:** desaparece la app Weather abrible; **Ajustes > Weather alert** vigila los canales NOAA en segundo plano (el tono de 1050 Hz y SAME), como el "triple guard" del manual, y abre la alerta solo. OK sobre ese ajuste abre el editor de zona/condado SAME; la tarjeta de baliza APRS pasa a "All" de serie.
- **Modo marítimo (walkie de mar):** al elegir un canal náutico te quedas en una pantalla marina dedicada — el canal grande y el S-meter nativo del VFO, la guardia CH 16 / DSC / EPIRB en VFO B, Arriba/Abajo cambia canal, insignia MARITIME y Back para confirmar antes de salir (para no soltar la guardia de socorro sin querer). Una llamada DSC de socorro o una baliza EPIRB 406 abren la tarjeta de alerta.
- **Modo aeronáutico (cabina):** al elegir una frecuencia de banda aérea en la app Air te quedas en una pantalla dedicada — la frecuencia grande y el S-meter nativo del VFO, con **121.5 MHz de guardia en VFO B** (el equivalente aeronáutico de la escucha DSC/EPIRB del marítimo), insignia AVIATION y Back para confirmar antes de soltar la guardia. Solo RX por debajo de 136 MHz; VOR/ILS sigue siendo solo escucha con el ident Morse de 1020 Hz, sin CDI (el hardware no demodula las subportadoras de navegación).

## 2.1.4

**English**

- **11m (CB) by channel:** turning the knob on 11m in FM or AM now steps **channel by channel (CB 1-40)** with the exact international plan frequencies (Spanish CNAF note UN-3: 10 kHz, including the 23/24/25 order), instead of the generic step that did not match. The home card shows "CB n", and **channel 9 (27.065 MHz) shows "EMERG"** as the national distress channel. SSB/CW still tune freely. Receive only (no TX below 136 MHz).
- **Small-boat 27 MHz safety channels (CNAF UN-5):** added 26.905/26.915/26.925/26.935/26.945 MHz, for safety and operations on small boats, just below CB 1 on the knob ("BOAT 1-5"). Receive only.
- **8m band widened:** from 40.660-40.700 to **40.650-40.750 MHz**, Spain's experimental amateur allocation (URE/SETID, 100 W PEP, fixed stations). Receive only here.

Checked against the CNAF (Orden TDF/732/2026) and Orden IET/1311/2013: amateur transmit was already correct by region (2m 144-146 and 70cm 430-440 MHz in Region 1).

**Español**

- **Banda de 11m (CB) por canales:** al girar el dial en 11m en FM o AM, ahora salta **canal a canal (CB 1-40)** con las frecuencias exactas del plan internacional (CNAF UN-3: 10 kHz, con el salto 23/24/25), en vez del paso genérico que no cuadraba. La pantalla muestra «CB n», y el **canal 9 (27,065 MHz) sale como «EMERG»** por ser el canal de socorro nacional. En SSB/CW sigue con sintonía libre. Solo recepción (no transmite por debajo de 136 MHz).
- **Canales de embarcaciones en 27 MHz (CNAF UN-5):** añadidos 26,905/26,915/26,925/26,935/26,945 MHz, de seguridad y operaciones en pequeñas embarcaciones, justo debajo de CB 1 en el dial («BOAT 1-5»). Solo recepción.
- **Banda de 8m ampliada:** de 40,660-40,700 a **40,650-40,750 MHz**, la banda experimental de aficionado autorizada en España (URE/SETID, 100 W PEP, estaciones fijas). Solo recepción aquí.

Contrastado con el CNAF (Orden TDF/732/2026) y la Orden IET/1311/2013: la emisión de aficionado ya quedaba correcta por región (2m 144-146 y 70cm 430-440 MHz en Región 1).

## 2.1.3

**English**

- **APRS — HF 300 bd selectable modem (receive only):** the HF 300 bd receiver (1600/1800 Hz, 200 Hz shift, Bell 103) already existed but was hidden. "HF 300 bd" is now a fourth modem value (AFSK 1200 / FSK 4800 / Off / HF 300 bd), selectable from the Settings APRS group and the app Setup, and it persists. When selected the APRS app does not force FM/VHF -- it leaves the VFO on your HF band in SSB and decodes. The DM-32 cannot transmit below 136 MHz, so this mode is receive only.
- **APRS — app settings now persist:** changing Modem, APRS frequency, Path or APRS heard from the app Setup took effect but was lost on reboot (only a change from the Settings menu persisted). Both paths now save the same way. Same fix for the WX3in1 FSK 4800 frequency entry.
- **Dual watch — do not let voice mask APRS (experimental):** with APRS on side B and voice on A, dual watch did not look at B while A had an open signal, missing packets that started during a conversation. An APRS side B now still gets a ~1 s peek while A is busy; an incoming packet stays on B until it finishes. Single-receiver trade-off: a brief gap in A's audio.

**Español**

- **APRS — módem HF 300 bd seleccionable (solo recepción):** el receptor de 300 bd en HF (1600/1800 Hz, 200 Hz shift, Bell 103) ya existía pero estaba oculto. «HF 300 bd» es ahora una cuarta opción de módem (AFSK 1200 / FSK 4800 / Off / HF 300 bd), elegible desde el grupo APRS del menú Settings y desde el Setup de la app, y persiste. Al seleccionarlo la app no fuerza FM/VHF: deja el VFO en tu banda HF en SSB y decodifica. El DM-32 no transmite por debajo de 136 MHz, así que es solo recepción.
- **APRS — los ajustes de la app ahora persisten:** cambiar Modem, frecuencia APRS, Path o APRS heard desde el Setup de la app se aplicaba pero se perdía al reiniciar (solo persistía al cambiarlo desde el menú Settings). Ahora ambas vías guardan igual. Mismo arreglo en el ajuste de frecuencia FSK 4800 del WX3in1.
- **Vigilancia dual — no enmascarar APRS con la voz (experimental):** con APRS en el lado B y voz en A, el dual watch no miraba a B mientras A tenía señal abierta, perdiendo tramas que empezaban durante la conversación. Un lado B de APRS recibe ahora un vistazo cada ~1 s aunque A esté ocupado; una trama entrante se queda en B hasta terminar. Compromiso de un solo receptor: un pequeño corte en el audio de A.

## 2.1.2

**English**

- **Air band — 121.5 MHz distress-beacon detector:** the SAR app homes on 121.5 by signal strength, but a bar cannot tell a real ELT/EPIRB/PLB from any AM carrier. The audio **distress tone** is now decoded (ICAO Annex 10 / ITU-R M.690: a downward sweep ~300–1600 Hz, 2–4 times a second): the *HOMING 121.5* screen shows **"! DISTRESS TONE !"** in red and a two-note alarm fires when it is confirmed. The air-band AM decoder now runs across 108–137 MHz. Validated against a real recording (confidence 100) and in `make test`.
- **Air band — AIR app and VOR/ILS ident:** the AIR app with the 8.33 kHz grid is restored, with the **1020 Hz Morse ident decoder** for VOR/ILS in AM NAV (108–117.975 MHz).
- **Contacts:** full talkgroup list, **DMR ID** directory, and **call or message** from any contact.
- **Marine:** the **INT/USA/CAN** channel group is picked from GPS, then from the region.
- **FM broadcast:** band and channel spacing set by **region** and by **GPS country** (special cases for Japan, Brazil and the Americas).
- **Repeaters:** channel **width** from the band plan when a repeater is picked; the list shows **distance in the chosen units** (km); and **analog FM repeater roaming** by GPS proximity.
- **APRS:** **QSY** data in the position beacon (freq/tone/shift of the active FM channel); and the manual beacon can send the **last known position** when GPS is off.
- **Satellites:** background **Doppler tracking stops at LOS** (elevation < 0°), nothing left running on leaving the app.
- **Safety & emergency:** automatic **1750 Hz tone burst** on PTT in FM; **Lone worker** (inactivity timer that raises your emergency); and **emergency revert** (any emergency switches to the region's 2 m calling channel for a voice call while the beacons go out).
- Settings kept in the fork's record `LPSF` (an older record is taken over, the new rows as they come). Built and checked on the PC; `make test` includes the new core cases (the 121.5 detector among them).

**Español**

- **Banda aérea — detector de baliza de socorro 121,5 MHz:** la app SAR hace *homing* por intensidad, pero una barra no distingue una ELT/EPIRB/PLB real de cualquier portadora AM. Ahora se decodifica el **tono de socorro** (OACI Anexo 10 / UIT-R M.690: barrido descendente ~300–1600 Hz, 2–4 veces por segundo): la pantalla *HOMING 121.5* muestra **«! DISTRESS TONE !»** en rojo y suena una alarma de dos notas al confirmarlo. El decodificador de AM aérea corre en 108–137 MHz. Validado contra una grabación real (confianza 100) y en `make test`.
- **Banda aérea — app AIR e ident VOR/ILS:** se recupera la app AIR con la rejilla de 8,33 kHz y el **decodificador del ident Morse de 1020 Hz** de VOR/ILS en AM NAV (108–117,975 MHz).
- **Contactos:** lista completa de *talkgroups*, directorio de **DMR ID** y **llamar o enviar mensaje** desde cada contacto.
- **Marítimo:** el grupo de canales **INT/USA/CAN** se elige por GPS y, en su defecto, por la región.
- **FM broadcast:** banda y espaciado por **región** y por **país según el GPS** (casos de Japón, Brasil y América).
- **Repetidores:** **ancho de canal** del plan de banda al elegir un repetidor; la lista muestra la **distancia en las unidades elegidas** (km); y **roaming de repetidores analógicos FM** por cercanía GPS.
- **APRS:** datos **QSY** en la baliza de posición (frecuencia/tono/*shift* del canal FM activo); y la baliza manual puede enviar la **última posición conocida** con el GPS apagado.
- **Satélites:** el **seguimiento Doppler en segundo plano se detiene al LOS** (elevación < 0°), sin dejar nada corriendo al salir de la app.
- **Seguridad y emergencia:** **tono de 1750 Hz automático** al PTT en FM; **Lone worker** (temporizador de inactividad que lanza tu emergencia); y **reversión de emergencia** (cualquier emergencia salta al canal de llamada de 2 m de tu región para pedir ayuda por voz mientras salen las balizas).
- Ajustes guardados en el registro propio `LPSF` (un registro anterior se conserva, con las filas nuevas en su valor de serie). Compilado y comprobado en el PC; `make test` incluye los casos de núcleo nuevos (el detector de 121,5 entre ellos).

## 2.1.1

**English**

- **D-STAR — weak-signal sensitivity:** D-STAR is binary GMSK, but each symbol was sliced from a single sample of the discriminator, with no matched filter. An integrate-and-dump matched filter is now applied **to the 72 voice bits only** of each frame; the 24 slow-data bits stay on a single sample, so D-PRS, D-RATS and the RF header are exact. On the realistic GMSK channel, voice at C/N 5 dB goes 73/81/85 % → **75/85/88 %** with fewer noise frames taken as good; 30 dB unchanged (100 %).
- **YSF (C4FM) — weak-signal sensitivity:** YSF is C4FM 4800 like P25, but was the only 4-level mode **without** a matched filter. It now uses P25's integrate-and-dump: C/N 3 dB 27 → **42 %**, 5 dB 90 → **94 %**, 6 dB 99 → **100 %**; FICH callsigns up too.
- P25, M17 and NXDN already had their matched filters (integrate-and-dump, RRC 0.5 and RRC): unchanged. The rest as in 2.1.0. Checked on the PC (tests and simulator).

**Español**

- **D-STAR — sensibilidad en señal débil:** D-STAR es GMSK binaria, pero cada símbolo se decidía con una sola muestra del discriminador, sin filtro adaptado. Ahora se aplica un filtro adaptado (integrate-and-dump) **solo a los 72 bits de voz** de cada trama; los 24 bits de datos lentos siguen con muestra única, así que D-PRS, D-RATS y la cabecera quedan exactos. En el canal GMSK realista, la voz a C/N 5 dB pasa de 73/81/85 % a **75/85/88 %** con menos tramas de ruido coladas; a 30 dB igual (100 %).
- **YSF (C4FM) — sensibilidad en señal débil:** YSF es C4FM 4800 como P25, pero era el único modo de 4 niveles **sin** filtro adaptado. Ahora usa el integrate-and-dump de P25: a C/N 3 dB 27 → **42 %**, a 5 dB 90 → **94 %**, a 6 dB 99 → **100 %**; los indicativos (FICH) también suben.
- P25, M17 y NXDN ya tenían su filtro adaptado (integrate-and-dump, RRC 0.5 y RRC): sin cambios. Lo demás, como en la 2.1.0. Comprobado en el PC (pruebas y simulador).

## 2.1.0

**English**

- **Own identity — EA7JRS:** the start-up screen shows the **EA7JRS logo** (in place of WaveX's antenna emblem) and the model line now reads **"by EA7JRS"** (was "DM-32"). WAVE-X+ goes its own way, for the licensed amateur.
- **Flash — talkgroup database to external memory (~49 KB freed):** the 2273 DMR talkgroup names are no longer compiled into program flash; they live in data flash (`FLASH_TGDB`), freeing ~49 KB. The installer writes them on connect (header-checked, so no needless rewrites). Verified against the firmware readers (2277 checks, 0 mismatches).
- **Reorganised UI:** a dedicated **C4FM** settings group (DG-ID RX and YSF voice leave "DMR & digital"); the personal fields (My DMR ID, NXDN ID/TG/RAN, MDC, privacy, encrypt TX) and "Send alias" move to **Settings > User/ID**, and **Contacts** is talkgroups only; the **Signals** app leaves the grid for **Tools > Measure**; cleaner empty-state cards (no icon box).
- **Installer — databases from the internet:** downloads ready-to-flash databases (DMR IDs, repeaters, satellites) from GitHub Pages and writes them to external flash, with a country / proximity / satellite-type filter and a cap. It never touches the CPS codeplug (low flash), so it stays compatible with programming channels with the official Baofeng CPS. *Pending Pages enablement and a cable test.*
- The rest as in 2.0.14. Checked on the PC (tests and simulator).

**Español**

- **Identidad propia — EA7JRS:** la pantalla de arranque muestra el **logo de EA7JRS** (en vez del emblema de WaveX) y la línea del modelo pasa a decir **«by EA7JRS»** (antes «DM-32»). WAVE-X+ sigue su propio camino, para el radioaficionado con licencia.
- **Flash — base de talkgroups a memoria externa (~49 KB libres):** los 2273 nombres de talkgroup DMR dejan de compilarse en la flash de programa; viven en la flash de datos (`FLASH_TGDB`), liberando ~49 KB. El instalador los escribe al conectar (comprobación de cabecera, sin reescrituras inútiles). Verificado contra los lectores del firmware (2277 comprobaciones, 0 discrepancias).
- **Interfaz reorganizada:** grupo de ajustes **C4FM** propio (DG-ID RX e YSF voice salen de «DMR & digital»); los campos personales (My DMR ID, NXDN ID/TG/RAN, MDC, privacidad, cifrar TX) y «Send alias» pasan a **Ajustes > User/ID**, y **Contactos** queda solo con los talkgroups; la app **Signals** sale de la rejilla a **Tools > Measure**; tarjetas de estado vacío más limpias (sin cuadro de icono).
- **Instalador — bases de datos desde internet:** descarga de GitHub Pages las BDs listas para flash (DMR-ID, repetidores, satélites) y las escribe en flash externa, con filtro (país MCC / cercanía por geolocalización / tipo de satélite) y tope. Nunca toca el codeplug del CPS (flash baja), así que es compatible con programar canales con el Baofeng CPS oficial. *Pendiente de activar Pages y probar con cable.*
- Lo demás, como en la 2.0.14. Comprobada en el PC.

## 2.0.14

**English**

- **Satellites — faster RX Doppler (CW / SSB):** Doppler was recomputed once a second, so near the zenith the CW/SSB tone slid and jumped (the "progressive drift on receive"). On **CW, SSB or linear-transponder** passes it is now checked every 100 ms on **both bands**, and the radio only re-tunes when the drift reaches the 50 Hz step (~6x/s near TCA, far fewer away): smooth tracking, easy on the PLL, screen refresh unchanged. *To verify on a radio.* (Reported by Mathias, ZP5DXS.)
- **Flash — relaid sectors and a persistent QR/ICE card (phase 1):** WAVE-X+'s own sectors move to a dedicated free block (`0xFF0000–0xFF4000`), leaving `0xFBC000/0xFBD000` aligned with WaveX 1.7 (contacts/waypoints) for future ports. One-time migration on first boot (reads the old sectors, magic-checked, and rewrites them in place: no settings or inbox lost). It also fixes a latent clash: the QR/ICE card shared a sector with the fork settings; it now has its own and **persists for real**. ok_area never touches the stock codeplug or calibration. *To verify on hardware that 0xFF0000 is writable on the DM-32 (if not, it is reversible with no corruption).*
- The rest as in 2.0.13. Checked on the PC (tests and simulator).

**Español**

- **Satélites — Doppler de RX más rápido (CW / SSB):** el Doppler se recalculaba una vez por segundo, así que cerca del cenit el tono de CW/SSB se deslizaba y saltaba (el «desplazamiento progresivo en recepción»). En pasadas de **CW, SSB o transpondedor lineal** se comprueba ahora cada 100 ms en **ambas bandas**, y la radio solo se resintoniza al llegar al paso de 50 Hz (≈6 veces/s cerca del TCA, mucho menos lejos): seguimiento suave, sin castigar al PLL y sin tocar el refresco. *A verificar en radio.* (Reporte de Mathias, ZP5DXS.)
- **Flash — sectores reorganizados y tarjeta QR/ICE persistente (Fase 1):** los sectores propios de WAVE-X+ pasan a un bloque libre (`0xFF0000–0xFF4000`), dejando `0xFBC000/0xFBD000` alineados con WaveX 1.7 para futuros ports. Migración automática al primer arranque (no pierdes ajustes ni inbox). Corrige una colisión latente: la tarjeta QR/ICE compartía sector con los ajustes del fork; ahora tiene el suyo y **persiste de verdad**. `ok_area` nunca toca codeplug ni calibración. *A verificar en hardware que `0xFF0000` es escribible (si no, reversible y sin corrupción).*
- Lo demás, como en la 2.0.13. Comprobada en el PC.

## 2.0.13

Inspired by the Yaesu FT5D manuals (C4FM / GM) and how a real radio is operated. · Inspiradas en los manuales del Yaesu FT5D (C4FM / GM) y en cómo se opera un equipo de radio.

**English**

- **C4FM Voice Wide (VW) transmit:** the radio already received VW; now it also **transmits in VW** (full-rate IMBE, using P25's encoder). New setting *Settings > DMR & digital > YSF voice: DN/VW*.
- **Chats (MESSAGES > Chats):** DMR texts as **conversations**, one per person (private texts) or talk group, newest first; bubbles with send state (Sending / Sent / Not sent), "+ New message" (a number typed or the channel's destination) and P1/P2 quick texts. The current Contacts app is unchanged.
- **Preset receivers (P.RCVR) from the band:** FT5D-style, one tap of **SK2** (*Settings > SK2 key = Preset RX*) opens the **Weather / Marine VHF / Air band / PMR-FRS-GMRS** chooser and tunes each on the band. **Weather, Air and PMR leave the app grid** (operated from the band; still reached via Preset RX). An assignable **Preset RX** key (SK1/SK2/P1/P2) cycles WX → Marine → Air → PMR. The background WX (SAME) alert is unchanged.
- **Ham standard messages** in the *Text* and *Chats* compose (P1/P2): OK, 73, QRZ?, QRL?, QSY, QRX, QRT, QRV, ON MY WAY, WAIT FOR ME, PICK ME UP, THANKS, URGENT, CALL ME, GOOD DX.
- Near the partition ceiling (~1.4 KB free). The rest as in 2.0.12. Checked on the PC (tests and simulator), not on a radio.

**Español**

- **C4FM Voice Wide (VW), transmisión:** la radio ya recibía VW; ahora también **transmite en VW** (IMBE a tasa completa, usando el codificador de P25). Ajuste nuevo *Settings > DMR & digital > YSF voice: DN/VW*.
- **Chats (MESSAGES > Chats):** los textos DMR como **conversaciones**, una por persona (textos privados) o por grupo, más recientes primero; *bubbles* con estado (Sending / Sent / Not sent), «+ New message» (un número tecleado o el destino del canal) y textos rápidos con P1/P2. El Contactos actual no cambia.
- **Receptores preajustados (P.RCVR) desde la banda:** al estilo del FT5D, un toque de **SK2** (*Settings > SK2 key = Preset RX*) abre el selector **Weather / Marine VHF / Air band / PMR-FRS-GMRS** y sintoniza cada uno en la banda. **Weather, Air y PMR salen de la rejilla de inicio** (se operan desde la banda; siguen accesibles por Preset RX). Una tecla asignable **Preset RX** (SK1/SK2/P1/P2) cicla WX → Marina → Aire → PMR. La alerta WX de fondo (SAME) no cambia.
- **Mensajes estándar de radioafición** en el compositor de *Text* y *Chats* (P1/P2): OK, 73, QRZ?, QRL?, QSY, QRX, QRT, QRV, ON MY WAY, WAIT FOR ME, PICK ME UP, THANKS, URGENT, CALL ME, GOOD DX.
- Cerca del techo de la partición (~1,4 KB libres). Lo demás, como en la 2.0.12. Comprobada en el PC (pruebas y simulador), no en una radio.

## 2.0.12

**English**

- **APRS, what was missing from the FT5D's manual:** the beacon intervals: besides 5, 10 and 30 min, now 30 s, 1, 2, 3, 15, 20 and 60 min (the FT5D's ten); # on the list and the Beacon row step through them in order of time, then After TX and Smart. A station off the list: key 9 on its card. The weather card: the gust (after the wind, "G") and the last hour's rain.
- **A notice's time:** APRS setup > Notice lasts: Default, 2, 5, 10, 30 or 60 s, or "Until a key", for the station heard and the message notices. **The home screen's meter holds the peak:** the highest segment of the last 2 s stays lit when the signal drops. **The S-meter tool is gone** (Tools): its peak is on the home screen now; the antenna comparison goes with it; where SK2 or a programmable key opened it, it opens Signal graph. 1.6 KB freed.
- **The Pager app is off the app screen:** POCSAG and FLEX pages are read in Messages > Inbox, whole (up to 240 characters, in the tiny font when long). Messages > Pager RX stays: the frequency listened on (P1/P2, # your own), the capcode filter (0-9) and OK to the Inbox. As before, pages come in only with that screen open or with Dual Watch on a pager frequency. After power-off the Inbox keeps the first 53 characters of a page. 1.0 KB freed.
- **FM radio:** the station's name (RDS) on the first line, big, the frequency on the line below. # saves the preset with the name heard (8 characters); on a preset already there, # gives it the name heard now. The preset list is one column: number, frequency, name. Presets from earlier versions are kept, unnamed.
- **Home screen keys with two jobs:** # short: VFO / MR; held 0.8 s: the scan of the one showing (it stepped VFO > MR > SCAN); #, Back or PTT stop a scan. OK short: the apps; held: Settings. The short press acts when the key is let go, as * already did. **CW without PTT:** in CW the PTT keys nothing; with CW keyer on Straight either paddle key (P1/P2 or SK1/SK2) is the straight key. An outside key on the connector's PTT line no longer keys.
- **The Clock app's code is out** (its tile was off the screen already): the time and date view, the stopwatch, the timer and the time typed by hand. The time comes from the GPS, or from APRS with no GPS. 4.1 KB freed.
- **Out of Tools:** GPS track (logging stays off, its row leaves Settings > GPS), Reference (phonetic alphabet, Q codes, the 2 m and 70 cm bands, signal reports, weather radio, common tones) and Flashlight. Where SK2 or a programmable key lit the flashlight, the option reads "Off" and does nothing. 3.2 KB freed.
- **Mic-line ADC probe for an external key** (diagnostic, read-only): Tools > Radio check, key 1 shows the microphone ADC (channel 1), to find the levels a telegraph key/paddle on the jack produces (idle, dit, dah) before CW keying from the jack is implemented.
- **HR_C7000 RTC probe** (diagnostic, read-only): Tools > Radio check, key 0 reads the SoC's built-in RTC (I2C2 base 0x14080000, device 0x70) and shows the time as a toast, or the controller status if it does not answer. Writes nothing, resets nothing. First step toward using the RTC; still to be tried on a radio.
- The rest as in 2.0.10. Checked on the PC (tests and simulator), not on a radio.

**Español**

- **APRS, lo que faltaba del manual del FT5D:**
  - **Intervalos de baliza:** además de 5, 10 y 30 min, ahora 30 s, 1, 2, 3, 15, 20 y 60 min (los diez del FT5D). La tecla # de la lista y la fila *Beacon* pasan por ellos en orden de tiempo; después, *After TX* y *Smart*.
  - **Borrar una estación de la lista:** en la ficha de la estación, tecla 9.
  - **Ficha meteorológica:** la racha de viento (junto al viento, «G») y la lluvia de la última hora.
  - La ficha indica las teclas como «2:pkt 9:del».
  - **Duración del aviso:** *APRS setup > Notice lasts*: Default, 2, 5, 10, 30 o 60 s, o «Until a key» (se queda hasta pulsar una tecla), para el aviso de estación oída y el de mensaje.
- **Medidor de la pantalla principal con retención de pico:** el segmento más alto de los últimos 2 s se queda encendido cuando la señal baja.
- **Fuera la herramienta S-meter** (*Tools*): su pico está ahora en la pantalla principal. Se pierde la comparación de antenas. Donde la tecla SK2 o una tecla programable abría el S-meter, ahora abre *Signal graph*. Libera 1,6 KB.
- **Fuera la aplicación Pager** de la pantalla de aplicaciones: las páginas POCSAG y FLEX se leen en *Messages > Inbox*, enteras (hasta 240 caracteres, en letra pequeña cuando son largas). Queda *Messages > Pager RX*: la frecuencia de escucha (P1/P2, # la propia), el filtro por capcode (0-9) y OK para ir a Inbox. Como antes, las páginas solo se reciben con esa pantalla abierta o con Dual Watch en una frecuencia de pager. Tras apagar la radio, Inbox conserva los primeros 53 caracteres de cada página. Libera 1,0 KB.
- **FM radio:** el nombre de la emisora (RDS) va en la primera línea, en grande, y la frecuencia en la línea de abajo. `#` guarda el preset con el nombre recibido (8 caracteres); sobre un preset ya guardado, `#` le pone el nombre que se oye ahora. La lista de presets pasa a una columna: número, frecuencia y nombre. Los presets de versiones anteriores se conservan, sin nombre.
- **Teclas de la pantalla principal con dos funciones:** `#` corta alterna VFO / MR y mantenida (0,8 s) inicia el escaneo de lo que esté en pantalla (antes recorría VFO > MR > SCAN); con el escaneo en marcha, `#`, Back o PTT lo paran. **OK** corta abre las aplicaciones y mantenida abre *Settings*. Las pulsaciones cortas actúan al soltar la tecla, como ya hacía `*`.
- **CW sin PTT:** en modo CW el PTT ya no manipula. Con *CW keyer* en «Straight», cualquiera de las dos teclas de paleta (P1/P2 o SK1/SK2, según *CW paddles*) es el manipulador vertical. Un manipulador externo conectado a la línea de PTT del conector deja de servir.
- **Fuera el código de la aplicación Clock** (su botón ya no estaba en pantalla): la vista de hora y fecha, el cronómetro, el temporizador y la hora puesta a mano. La hora sigue viniendo del GPS, o de APRS sin GPS. Libera 4,1 KB.
- **Fuera de Tools:** *GPS track* (el registro de ruta queda apagado y su fila sale de *Settings > GPS*), *Reference* (alfabeto fonético, códigos Q, bandas de 2 m y 70 cm, informes de señal, Weather radio, tonos habituales) y *Flashlight*. Donde SK2 o una tecla programable encendía la linterna, la opción pasa a «Off» y no hace nada. Libera 3,2 KB.
- Lo demás, como en la 2.0.10. Comprobada en el PC (pruebas y simulador), no en una radio.

# WAVE-X+ 2.0.10

## 2.0.10

**English**

- **GPS, by the radio's module (ATGM336H-5N31):** Settings > GPS systems is now "As is", "GPS + BeiDou", "GPS only" (it offered "GPS+BDS+GLO"; this module has no GLONASS; that choice becomes "GPS + BeiDou"); the antenna as the module says it: with no fix the GPS app shows "Antenna open" or "Antenna short" in red instead of "Searching"; key 0 in the GPS app asks the module for a cold start (what it had learnt is dropped; a fix takes about a minute), for when it will not fix. Experimental.
- The rest as in 2.0.9. Checked on the PC (tests and simulator), not on a radio: the commands to the module have not been seen working on the set.

**Español**

- **GPS, según el módulo de la radio (ATGM336H-5N31):**
  - ***GPS systems*:** las opciones son ahora «As is», «GPS + BeiDou» y «GPS only». Antes ofrecía «GPS+BDS+GLO», pero este módulo no recibe GLONASS. Quien tuviera esa opción puesta queda en «GPS + BeiDou».
  - **Estado de la antena:** el módulo comprueba su antena y lo dice; sin posición, la app GPS muestra «Antenna open» o «Antenna short» en rojo en vez de «Searching».
  - **Reinicio:** en la app GPS, la tecla 0 pide al módulo un arranque en frío (olvida lo aprendido y busca de nuevo; tarda alrededor de un minuto). Para cuando no fija posición. Experimental.
- Lo demás, como en la 2.0.9. Comprobada en el PC (pruebas y simulador), no en una radio: las órdenes al módulo no se han visto funcionar en el aparato.

# WAVE-X+ 2.0.9

## 2.0.9

**English**

- **Fix: no width limit on 70 cm.** 2.0.7 and 2.0.8 would not send wide FM (Width: Wide) on 432.500-433.600 and 434.000-435.000 ("Band plan: FM wide (25 kHz): the plan says 12 kHz"). That limit came from the 2020 table; the IARU Region 1 plan in force (VHF Handbook 10.03, February 2026) has no width limit in those segments. Wide and narrow FM go out on 70 cm again, as up to 2.0.6. On 2 m the 12 kHz limit stays: the Handbook has it.
- Kept from 2.0.7: the automatic -1.6 MHz shift on 434.600-434.9875 and the segments' names.
- The rest as in 2.0.8. Checked on the PC (tests and simulator), not on a radio.

**Español**

- **Corrección: sin límite de ancho en 70 cm.** La 2.0.7 y la 2.0.8 no dejaban emitir FM ancha (*Width: Wide*) en 432,500–433,600 y 434,000–435,000 («Band plan: FM wide (25 kHz): the plan says 12 kHz»). Ese límite venía de la tabla de 2020; el plan vigente de la IARU Región 1 (VHF Handbook 10.03, febrero de 2026) no pone límite de ancho en esos segmentos. Vuelve a emitirse en FM ancha y estrecha en 70 cm, como hasta la 2.0.6. En 2 m el límite de 12 kHz sigue, porque el Handbook sí lo da.
- Se quedan de la 2.0.7 el desplazamiento automático de −1,6 MHz en 434,600–434,9875 y los nombres de los segmentos.
- Lo demás, como en la 2.0.8. Comprobada en el PC (pruebas y simulador), no en una radio.

# WAVE-X+ 2.0.8

## 2.0.8

**English**

- **CW: what the first test on a radio asked for (ZP5DXS):** a **sidetone** (Settings > Channel > CW sidetone: Off, Low, Mid, High; Off to start): the key in the speaker while sending, at the CW pitch row's note (600, 700 or 800 Hz), 4 ms edges; **CW practice**: PTT and the paddles only sound the tone, no carrier, on any frequency; **the first element goes out whole**: the transmitter takes a while to come up and that time came off the first dit or dash; with the keyer the element now starts once the carrier is up, with PTT as a straight key the carrier is let go that much later; **both paddles at once**: the key scan gave one key, so a squeeze was read as one paddle; now both are read (P1 + P2 or SK1 + SK2).
- **APRS, a station's card:** without the symbol (the list has it) and larger: the whole width of the screen, down to the keys' line. The kind of station is no longer cut by "2: packet".
- The rest as in 2.0.7. Checked on the PC (tests and simulator), not on a radio: whether the speaker sounds while the radio transmits, and whether P1 and P2 read well together (they share a keypad column), only a radio can tell.

**Español**

- **CW: lo pedido en la primera prueba en radio (ZP5DXS):**
  - **Tono lateral** (*Settings > Channel > CW sidetone*: Off, Low, Mid, High; viene en Off): el manipulador se oye en el altavoz mientras se emite, con la nota de *CW pitch* (600, 700 u 800 Hz) y flancos de 4 ms. El volumen general es el del mando.
  - **Práctica sin emitir** (*CW practice*): el PTT y las palas solo hacen sonar el tono; no sale portadora, en ninguna frecuencia.
  - **El primer elemento sale entero.** Arrancar el transmisor tarda, y ese tiempo se le quitaba al primer punto o raya. Con el manipulador electrónico el elemento empieza a contar cuando la portadora ya está arriba; con el PTT como vertical, la portadora se suelta ese mismo tiempo más tarde.
  - **Las dos palas a la vez.** La lectura de teclas daba una sola, así que apretar las dos (el «squeeze» de los modos yámbicos) se leía como una. Ahora se leen las dos: P1 + P2 o SK1 + SK2.
- **APRS, ficha de estación:** sin el símbolo (ya está en la lista) y más grande: todo el ancho de la pantalla y hasta la línea de teclas. El tipo de estación ya no se corta contra «2: packet».
- Lo demás, como en la 2.0.7. Comprobada en el PC (pruebas y simulador), no en una radio: que el altavoz suene mientras la radio emite, y que P1 y P2 se lean bien juntas (comparten columna del teclado), solo se sabrá en la radio.

# WAVE-X+ 2.0.7

## 2.0.7

**English**

- **NXDN, as NXDN radios are set up:** no transmission without this radio's own NXDN ID (with none set it went out as unit 1; now "Set your NXDN ID (Contacts)"); an NXDN channel's own talk group (its Talk group field, 1-65535; 0: the radio's, from Contacts), so a channel a talk group; an NXDN channel's own RAN (the field that is the colour code on DMR, named RAN there, 1-63): the one sent and the only one played, a call with another RAN shown "(not ours)" and silent; 0 ("Radio's"): the radio's sent, any played. On the VFO, the radio's. **On updating:** an NXDN channel already kept now uses what those two fields hold: check Talk group and RAN of your NXDN channels (a new channel comes with RAN 1).
- **70 cm by the IARU Region 1 band plan:** the automatic repeater shift puts -1.6 MHz on 434.600-434.9875 (inputs 433.000-433.375), besides -7.6 MHz on 438.650-439.425 and +1.6 MHz on 430.025-430.375 (a -2 MHz repeater: Offset > Custom); the width of each segment: 12 kHz on 432.500-433.600 and 434.000-435.000, where wide FM (Width: Wide) is not sent, "Band plan: FM wide (25 kHz): the plan says 12 kHz", as on 2 m already (Width: Narrow: as before); no limit on 430-432, 433.600-434.000 and 435-440; the repeater and digital sub-bands by name in the notes.
- The rest as in 2.0.6. Checked on the PC (tests and simulator), not on a radio.

**Español**

- **NXDN, como se programa cualquier radio NXDN:**
  - **Sin ID propio no se emite.** Antes, sin ID de NXDN puesto, la radio salía al aire como la unidad 1. Ahora avisa «Set your NXDN ID (Contacts)».
  - **Grupo propio en cada canal NXDN.** El campo *Talk group* del canal (1 a 65535) es el grupo al que llama; con 0, el de la radio (*Contacts*). Así se tiene un canal por grupo.
  - **RAN propio en cada canal NXDN.** El campo que en DMR es *Color code* se llama *RAN* en un canal NXDN (1 a 63): es el que se emite y el único que abre el altavoz; una llamada con otro RAN se muestra «(not ours)» y no suena. Con 0 («Radio's»), se emite el de la radio y se oye cualquiera. En el VFO, siempre el de la radio.
  - **Atención al actualizar:** un canal NXDN ya guardado usa desde ahora lo que tenga en esos dos campos. Revisa *Talk group* y *RAN* de tus canales NXDN (un canal recién creado trae RAN 1).
- **70 cm según el plan de bandas de la IARU Región 1:**
  - **Desplazamiento automático en 434,600–434,9875:** el VFO pone −1,6 MHz (entradas en 433,000–433,375), además de los −7,6 MHz de 438,650–439,425 y los +1,6 MHz de 430,025–430,375 que ya ponía. Donde el repetidor use −2 MHz, *Offset > Custom*.
  - **Ancho por segmento:** 12 kHz en 432,500–433,600 y 434,000–435,000. Ahí la FM ancha (*Width: Wide*) no se emite y avisa «Band plan: FM wide (25 kHz): the plan says 12 kHz», como ya pasaba en 2 m; con *Width: Narrow*, como siempre. Sin límite en 430–432, 433,600–434,000 y 435–440.
  - **Segmentos con su nombre** en los avisos: salidas y entradas de repetidor, comunicaciones digitales.
- Lo demás, como en la 2.0.6. Comprobada en el PC (pruebas y simulador), no en una radio.

# WAVE-X+ 2.0.6

## 2.0.6

**English**

- **The FM radio's RDS, by EN 50067:** accented letters (the RDS character set of annex E has á, é, í, ó, ú, ñ, ü, ç, ¿ and ¡ at codes that were shown as spaces: "ESPA A") in the station's name, the radio text and the title / artist, the ones the screen cannot draw as their plain letter; alternative frequencies taken when a pair comes again among the last eight (it had to come in two groups running, which a list of more than two frequencies never does: no list, no automatic change), and the LF / MF frequency after code 250 no longer taken for a VHF one; programme type 31 (Alarm) says "RDS ALARM" in red.
- The rest as in 2.0.5. Checked on the PC (tests and simulator), not on a radio.

**Español**

- **RDS de la radio FM, según EN 50067:** letras acentuadas (á, é, í, ó, ú, ñ, ü, ç, ¿, ¡) en el nombre, el radiotexto y el título / artista, que salían como espacios; lista de frecuencias alternativas que ahora sí se llena cuando la emisora manda las parejas por turno, y la frecuencia de onda larga o media tras el código 250 ya no se toma por una de FM; aviso «RDS ALARM» con el tipo de programa 31.
- Lo demás, como en la 2.0.5. Comprobada en el PC (pruebas y simulador), no en una radio.

# WAVE-X+ 2.0.5

## 2.0.5

**English**

- **Fix: the FM radio's presets.** The FM app's 10 presets were kept in the same bytes as several Settings rows (Roger level to AIS alarm: SSB step, KISS, NMEA...) and as Marine DSC's Auto channel: saving a preset could change those settings, and at power-on the settings wrote over the presets. They are now kept in the firmware's own record. **Saved FM presets are lost once** on updating (they were not reliable); settings are kept. If one of those settings was left changed, check it once.
- **Marine CH, fixed and extended** (ITU-R RR Appendix 18's table and a current marine handheld's lists). Fixed: channels 11, 12, 14, 87 and 88 are simplex (they were heard 4.6 MHz up); on duplex channels PTT sends on the ship's frequency, not the coast station's; 75 and 76 at 1 W; channel 70 is DSC only (no voice); 87 and 88 no longer named AIS. New: channel groups INT / USA / CAN (key 0; USA to start in Region 2, INT elsewhere) with the four-digit channels, the receive-only ones, the UK's M1 and M2 and WX 8-10; tri-watch (16 and 09 in turn on side B); favourites (key 5, kept) and their scan with 16 watched (key 9). Marine transmit stays closed as it comes (TX range > Ham).
- **DV app: a "DV modes" row.** The mode button's list of digital voice modes (DMR, D-STAR, C4FM, P25, NXDN 4800 / 9600, M17); on a channel it goes to the VFO on its frequency and sets the mode. Back returns to the DV app.
- **From WaveX 1.6 and 1.7:** no noise tail when the FM squelch shuts on a strong carrier that goes; D-STAR ends at the call's end and hears a signal the other way up; digital voice (DMR, NXDN, C4FM) +12 dB with a limiter, on top of Mic TX; KISS does not key receive-only, AM, SSB or CW.
- **NOAA weather alerts (SAME):** a code of yours ending 000 is your whole state, 000000 sent is every area, and a new event code the table lacks is shown by its kind (Warning, Watch, Emergency, Statement) and sounds all the same.
- **Its own numbering.** WAVE-X+ no longer names a WaveX version: About shows "Base: WaveX", and the error screen, the log and the hotspot mode say WAVE-X+ and its version. The credit to WaveX and its notices stay.
- Size 897,148 bytes (3,972 free); stack margin 1,776 bytes. Checked on the PC (tests and simulator), not on a radio.

**Español**

- **Corrección: memorias de la radio FM.** Las 10 memorias de la app FM se guardaban en los mismos bytes que varias filas de Ajustes (de Roger level a AIS alarm) y que el canal Auto de DSC. Ahora van en el registro propio del firmware. **Las memorias FM guardadas se pierden una vez** al actualizar; los ajustes se conservan. Si alguno de esos ajustes quedó cambiado, revísalo una vez.
- **Marine CH, corregida y ampliada** (tabla del Apéndice 18 de la UIT y listas de un portátil marino actual). Corregido: los canales 11, 12, 14, 87 y 88 son símplex; en los dúplex se emite en la frecuencia de barco; 75 y 76 a 1 W; el canal 70 es solo DSC; 87 y 88 ya no se rotulan como AIS. Nuevo: grupos INT / USA / CAN (tecla 0), canales de cuatro cifras, los de solo recepción, M1 y M2 y WX 8 a 10; tri-watch (16 y 09 por turno en el lado B); favoritos (tecla 5) y su escaneo con el 16 vigilado (tecla 9). La emisión marina sigue cerrada de serie (TX range > Ham).
- **App DV: fila «DV modes».** La misma lista de modos de voz digital que la tecla SK1; desde un canal pasa al VFO. Atrás vuelve a la app DV.
- **De WaveX 1.6 y 1.7:** sin cola de ruido al cerrarse el silenciador en FM; D-STAR corta al acabar la llamada y recibe señales con la polaridad invertida; voz digital (DMR, NXDN, C4FM) +12 dB con limitador, que se suma a Mic TX; KISS no emite en canales de solo recepción, AM, SSB ni CW.
- **Alertas NOAA (SAME):** un código propio acabado en 000 vale para todo el estado, 000000 enviado vale para cualquier zona, y un código de evento nuevo se muestra por su tipo y suena igual.
- **Numeración propia.** WAVE-X+ ya no indica una versión de WaveX: About muestra «Base: WaveX»; el crédito a WaveX y sus avisos se conservan.
- Tamaño 897.148 bytes (quedan 3.972); margen de pila 1.776 bytes. Comprobada en el PC (pruebas y simulador), no en una radio.

# WAVE-X+ 2.0.4

## English

- **AIR** (new app, receive only): the VHF air band, 108-137 MHz, AM, with its common frequencies (121.500 emergency, 123.100 SAR, 123.450 air to air, NAV, COM, ACARS, VDL2). `#` picks the step (25 / 8.33 kHz; 8.33 by default in Region 1 outside the Canaries; emergency, SAR, NAV, ACARS and VDL2 always 25 kHz, by Regulation (EU) 2023/1771), `*` the AM filter. The radio never transmits on this band.
- **PMR GMRS** (new app): the PMR446, FRS and GMRS channels (and GMRS's repeater pairs). Power is capped by service: about 0.5 W on PMR446 and FRS 8-14, 1 W on marine channels 15 and 17, 1 W / 5 W with `#` on the other marine channels. FRS and GMRS transmit only in Region 2. The radio is not type-approved for PMR446, FRS, GMRS or marine use.
- **AM filter Auto** (Settings > Channel): 3.0 kHz with the 25 kHz step, 2.5 kHz with the 6.25 kHz channel filter with the 8.33 kHz step.
- **RX DSP** (with RX DSP on): spectral noise reduction NR2 (in the test, noise alone 15 dB down and a voice-like signal in noise 6.5 dB cleaner; it delays the audio 32 ms), CW filter (225 / 100 / 500 Hz) and CW pitch (700 / 600 / 800 Hz), DSP AGC for AM, SSB and CW, an impulse Blanker, and a 300-2500 Hz voice filter in AM with the 8.33 kHz step.
- **APRS 1200 receive**: the tones' difference smoothed by a linear-phase filter. WA8LMF TNC Test CD at 8 kHz, tracks 1-4: 980, 940, 100, 99 frames (976, 935, 100, 100 before); in noise, clearly more frames (AX.25 38 of 40 where it was 25).
- **Busy lock**: Off / Carrier (as On before) / Own code. Own code: in DMR only a call with the channel's colour code blocks PTT (ETSI TS 102 361-1, 5.2.1.6); in FM only the open squelch.
- **Scope**: a green tick at each channel of the zone in the window, its name under the marker; a dotted "SQ" line about where the squelch holds.
- **Tools** in five groups (`#` / `*` jump between them) and a new screen, **DSP now**: what the receiver is doing to the signal at this moment.
- **TX range > Wide** now starts at 137 MHz (136-137 MHz is aeronautical band).
- Settings kept in the fork's record `LPSA` (an older record is taken over, the four new rows as they come).
- About 8 KB of flash are left; the stack fits with 1.9 KB to spare.

## Español

- **AIR** (app nueva, solo escucha): banda aérea de VHF, 108-137 MHz, AM, con sus frecuencias comunes (121,500 emergencia, 123,100 SAR, 123,450 aire-aire, NAV, COM, ACARS, VDL2). `#` elige el paso (25 / 8,33 kHz; de serie 8,33 en la Región 1 salvo Canarias; emergencia, SAR, NAV, ACARS y VDL2 siempre a 25 kHz, según el Reglamento (UE) 2023/1771) y `*` el filtro de AM. La radio no emite nunca en esta banda.
- **PMR GMRS** (app nueva): canales de PMR446, FRS y GMRS (y los pares de repetidor de GMRS). La potencia se limita por servicio: unos 0,5 W en PMR446 y FRS 8-14, 1 W en los canales marítimos 15 y 17, y 1 W / 5 W con `#` en los demás marítimos. FRS y GMRS solo emiten en la Región 2. La radio no está homologada para PMR446, FRS, GMRS ni uso marítimo.
- **Filtro de AM Auto** (*Settings > Channel*): 3,0 kHz con paso de 25 kHz y 2,5 kHz con el filtro de canal de 6,25 kHz con paso de 8,33 kHz.
- **RX DSP** (con *RX DSP* encendido): reducción de ruido espectral NR2 (en la prueba, ruido solo 15 dB abajo y una voz simulada con ruido 6,5 dB más limpia; retrasa el audio 32 ms), *CW filter* (225 / 100 / 500 Hz) y *CW pitch* (700 / 600 / 800 Hz), *DSP AGC* para AM, SSB y CW, *Blanker* de impulsos y filtro de voz de 300-2500 Hz en AM con paso de 8,33 kHz.
- **Recepción de APRS a 1200**: la diferencia de tonos suavizada con un filtro de fase lineal. CD de pruebas de WA8LMF a 8 kHz, pistas 1-4: 980, 940, 100 y 99 tramas (antes 976, 935, 100 y 100); con ruido, claramente más tramas (AX.25 38 de 40 donde eran 25).
- **Busy lock**: *Off / Carrier* (lo que antes era *On*) */ Own code*. *Own code*: en DMR solo bloquea el PTT una llamada con el código de color del canal (ETSI TS 102 361-1, 5.2.1.6); en FM solo el silenciador abierto.
- **Scope**: marca verde en cada canal de la zona dentro de la ventana y su nombre bajo el marcador; línea punteada «SQ» con el nivel aproximado del silenciador.
- **Tools** en cinco grupos (`#` / `*` saltan de uno a otro) y pantalla nueva **DSP now**: lo que el receptor hace con la señal en este momento.
- **TX range > Wide** empieza ahora en 137 MHz (136-137 MHz es banda aeronáutica).
- Ajustes guardados en el registro propio `LPSA` (un registro anterior se conserva, con las cuatro filas nuevas en su valor de serie).
- Quedan unos 8 KB de flash libres; la pila cabe con 1,9 KB de margen.

---

# WAVE-X+ 2.0.3

*WAVE-X+ for the Baofeng DM-32, derived from WaveX. Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

Files · Ficheros: `wavexplus-dm32-2.0.3.bin`, `wavexplus-dm32-2.0.3-baofeng.bin` and the installer `wavexplus-dm32-2.0.3-installer.html` (open it in Chrome or Edge · ábrelo en Chrome o Edge), or https://ea7jrs.github.io/wavexplus/.

> Built and checked on the PC (tests and simulator); not yet tried on a radio. · Compilado y comprobado en el PC (pruebas y simulador); aún sin probar en una radio.

## English

- **Stack fix (update from 2.0.2):** 2.0.2 left less stack than the firmware needs (2 KB short by the call graphs), which can hang the radio, above all transmitting in the digital modes. The Scope's waterfall (4 bits a point) and the Pager's page view now take 4.3 KB less RAM: the stack fits with 2.2 KB to spare, and the CI fails when it does not.
- **App screen:** in A-Z order as it comes (Settings > Display & sound > App order: A-Z or Classic). **COMPASS** (the compass and GO TO, out of the GPS app) and **WIRES-X** (out of DV) have tiles of their own. SCAN and CLOCK are off the screen; Scan stays on the keys.
- **Home screen:** `#` steps VFO → MR (the memory channels) → SCAN → VFO; Back or PTT stops a scan where it is. The name line says **VFO-A / VFO-B** and shows the repeater shift (`+` / `-`) and the tone in use (T, TSQ, SQL, DCS). The VFO's own scan is on a key (Settings > Keys > Scan).
- **TX range** (Settings > Zones & region): Ham as it comes; Wide lets PTT transmit over 136-174 and 420-470 MHz, never on 406 MHz, the marine DSC channel or the AIS ones. What the radio sends by itself stays on the amateur bands. Outside the amateur bands a licence is needed, and the radio is not type-approved as a marine or PMR446 set.
- **Start-up and About:** the start-up screen shows WaveX's antenna and waves (drawn, not a picture: 13 KB of flash back) over the WAVE-X+ name, and *DM-32*. About shows the same emblem and name and the radio's data in rows (radio, CPU, firmware, base, build date, radio ID, licence); the donation QR and its lines are gone.
- Settings kept in the fork's record `LPS9` (an older record is taken over).
- About 15 KB of flash are left.

## Español

- **Arreglo de la pila (actualiza desde la 2.0.2):** la 2.0.2 dejaba menos pila de la que el firmware necesita (2 KB de menos según el grafo de llamadas), lo que puede colgar la radio, sobre todo al transmitir en los modos digitales. La cascada del Scope (4 bits por punto) y la página del buscapersonas ocupan ahora 4,3 KB menos de RAM: la pila cabe con 2,2 KB de margen, y la CI falla si no cabe.
- **Pantalla de apps:** orden alfabético de serie (*Settings > Display & sound > App order*: A-Z o Classic). **COMPASS** (la brújula y GO TO, fuera de la app GPS) y **WIRES-X** (fuera de DV) tienen icono propio. SCAN y CLOCK salen de la pantalla; el escaneo sigue en las teclas.
- **Pantalla principal:** `#` recorre VFO → MR (canales memorizados) → SCAN → VFO; *Back* o el PTT paran un escaneo donde esté. La línea del nombre dice **VFO-A / VFO-B** y muestra el desplazamiento de repetidor (`+` / `-`) y el subtono en uso (T, TSQ, SQL, DCS). El escaneo propio del VFO queda en una tecla (*Settings > Keys > Scan*).
- **TX range** (*Settings > Zones & region*): Ham de serie; Wide permite el PTT en 136-174 y 420-470 MHz, nunca en 406 MHz, el canal LSD marino ni los de AIS. Lo que la radio emite por sí sola sigue en bandas de aficionado. Fuera de ellas hace falta licencia, y la radio no está homologada como equipo marino ni PMR446.
- **Arranque y About:** la pantalla de arranque muestra la antena y las ondas de WaveX (dibujadas, ya no una imagen: 13 KB de flash recuperados) sobre el nombre WAVE-X+, y *DM-32*. About muestra el mismo emblema y nombre y los datos de la radio en filas (radio, CPU, firmware, base, fecha de compilación, ID de la radio, licencia); el QR de donativo y sus líneas ya no están.
- Ajustes guardados en el registro propio `LPS9` (un registro anterior se conserva).
- Quedan unos 15 KB de flash libres.

---

# WAVE-X+ 2.0.0

*WaveX 1.5 + APRS+ for the Baofeng DM-32. Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

Files · Ficheros: `wavexplus-dm32-2.0.0.bin` and its installer `wavexplus-dm32-2.0.0-installer.html` (open it in Chrome or Edge · ábrelo en Chrome o Edge).

> Built and checked on the PC (tests and simulator); most of it not yet tried on a radio. · Compilado y comprobado en el PC (pruebas y simulador); la mayor parte aún sin probar en una radio.

## English

- **WAVE-X+ 2.0.0**: the fork's own name and version (WaveX 1.5 underneath). New start-up screen: the WAVE-X+ logo, *Radio · APRS+ · Data network* and *by EA7JRS*. About: version, and the donation QR code (paypal.me/ea7jrs).
- **APRS FSK 4800** with the APRS LoRa+ trackers and iGates (2FSK 4800 bit/s, 1.2 kHz, G3RUH scrambler; AX.25, FX.25, IL2P). Its frequency follows the IARU 70 cm band plan: 432.500 MHz in Regions 1 and 3, 433.025 MHz in Region 2. The trackers and iGates must use the same frequency, at 4.8 kbps, 1.2 kHz, BT 0.5.
- **Every APRS setting in the APRS app** (`9`): the modem (AFSK 1200, FSK 4800 or Off), both frequencies, the path and the heard notice are there now, not in Settings.
- **From the Yaesu FT5DE**: my position (GPS, typed, memories P1-P10), position ambiguity, speed/course on or off, notice, sound and station list by kind of packet, SmartBeaconing Custom, own digipeater paths, 5 status texts, 8 standard messages, message groups and bulletins, units and DMS coordinates; your GPS in C4FM as a Yaesu sends it, the C4FM talker's distance and direction, the compass following the last digital talker; the two-tone CTCSS pager; 10 DTMF memories.
- **D-STAR reflectors**: DStarGateway's list and PA7LIM's BlueDV lists (DPlus, DExtra, DCS): 295 REF, 612 XRF, 548 DCS, the lettered ones too.
- Also since the last build: GPS heading, averaging and error; standard APRS symbols, the list by the last heard, the heard notice, a station's last packet, the list filter; YSF DG-ID per channel; DMR reflectors and XLX as DMRGateway takes them.

Not tried with a Yaesu radio: the GPS in C4FM and the pager (Yaesu does not publish how fast its radios switch the two tones).

## Español

- **WAVE-X+ 2.0.0**: nombre y versión propios del fork (WaveX 1.5 por debajo). Nueva pantalla de arranque: el logo de WAVE-X+, *Radio · APRS+ · Data network* y *by EA7JRS*. Acerca de: la versión y el QR de donativo (paypal.me/ea7jrs).
- **APRS FSK 4800** con los trackers e iGates APRS LoRa+ (2FSK 4800 bit/s, 1,2 kHz, aleatorizador G3RUH; AX.25, FX.25, IL2P). Su frecuencia sigue el plan de bandas de 70 cm de la IARU: 432,500 MHz en las regiones 1 y 3, 433,025 MHz en la región 2. Los trackers e iGates deben usar la misma frecuencia, a 4,8 kbps, 1,2 kHz, BT 0,5.
- **Todos los ajustes de APRS en la app APRS** (`9`): el módem (AFSK 1200, FSK 4800 u Off), las dos frecuencias, la ruta y el aviso de estación oída están ahí, ya no en Ajustes.
- **Del Yaesu FT5DE**: mi posición (GPS, tecleada, memorias P1-P10), ambigüedad de posición, velocidad/rumbo sí o no, aviso, sonido y lista de estaciones por tipo de paquete, SmartBeaconing a medida, rutas de digipetidor propias, 5 textos de estado, 8 mensajes estándar, grupos de mensajes y boletines, unidades y coordenadas en grados, minutos y segundos; tu GPS en C4FM como lo envía un Yaesu, distancia y dirección de quien habla en C4FM, la brújula siguiendo al último que habló en digital; el buscapersonas de dos tonos CTCSS; 10 memorias DTMF.
- **Reflectores D-STAR**: la lista de DStarGateway y las de BlueDV de PA7LIM (DPlus, DExtra, DCS): 295 REF, 612 XRF, 548 DCS, también los de letras.
- Además, desde la última compilación: rumbo, promediado y error del GPS; símbolos APRS estándar, lista por la última oída, aviso de estación oída, último paquete de una estación, filtro de la lista; DG-ID de YSF por canal; reflectores DMR y XLX como los toma DMRGateway.

Sin probar con una radio Yaesu: el GPS en C4FM y el buscapersonas (Yaesu no publica a qué ritmo alternan sus radios los dos tonos).

[![PayPal](https://img.shields.io/badge/PayPal-donate%20·%20donar-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs)
