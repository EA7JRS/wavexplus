# WAVE-X+ para Baofeng DM-32UV (v2.1.53)

Firmware alternativo de código abierto (**GPL-3.0-or-later**) para el transceptor portátil **Baofeng DM-32UV** (arquitectura C-SKY CK803S, chip RF `FD6818 / FD6818B` y módem banda base `HR_C7000`), mantenido por **Manuel — EA7JRS**.

- **Instalador web con verificación Ed25519 (Chrome / Edge):** https://ea7jrs.github.io/wavexplus/
- **Simulador en el navegador** (la misma interfaz y lógica de radio que el firmware, en WebAssembly; sin codeplug): https://ea7jrs.github.io/wavexplus/try/ · en local: `make demo`
- **Descargas, binarios firmados y atestaciones (Releases):** https://github.com/EA7JRS/wavexplus/releases
- **Integración continua:** compilación automática, pruebas de host (`make test`), firma digital **Ed25519**, atestación **Sigstore** y despliegue automático en GitHub Pages.

> [!CAUTION]
> **Ajusta el ppm.** El DM-32UV no lleva TCXO: su cristal se desvía con la temperatura y de una radio a otra. Antes de usar los modos digitales y de banda estrecha (APRS, DMR, DSC, TETRA, satélites, VOR…), ajusta la corrección de frecuencia en *Settings > Freq trim* (pasos de 0,1 ppm, de −5,0 a +5,0; P1/P2 afinan las décimas). Un ppm mal puesto corre la frecuencia y empeora la recepción de estos modos.

---

## Instalación rápida y verificación de firma

1. Conecta el DM-32UV al PC con el cable de programación (conector K1).
2. Abre https://ea7jrs.github.io/wavexplus/ en **Google Chrome** o **Microsoft Edge** (Web Serial).
3. Comprueba en la barra superior el sello verde **`✓ Firmware autentico firmado por EA7JRS (Ed25519 verificado)`** (también puedes verificar cualquier `.bin` local antes de flashear).
4. Pulsa **Connect**, selecciona el puerto serie y flashea la imagen `BFUV32-V2` (`wavexplus-dm32-*-baofeng.bin`) o utiliza el instalador offline (`wavexplus-dm32-*-installer.html`) de cada *Release*.

### Verificación manual por línea de comandos
```bash
# 1) Verificar firma Ed25519 con OpenSSL y la clave pública del repositorio
openssl pkeyutl -verify -pubin -inkey SIGNING_KEY.pub -rawin \
  -in wavexplus-dm32-2.1.35-baofeng.bin \
  -sigfile wavexplus-dm32-2.1.35-baofeng.bin.sig

# 2) O mediante el script incluido
python3 tools/verify_release.py --file wavexplus-dm32-2.1.35-baofeng.bin --pubkey SIGNING_KEY.pub

# 3) Verificar procedencia de compilación (Sigstore / GitHub Attestations)
gh attestation verify wavexplus-dm32-2.1.35-baofeng.bin --repo EA7JRS/wavexplus
```

> **Conservación del codeplug:** las actualizaciones preservan canales, zonas y contactos y migran los ajustes de `xplus` (hasta `LPSI`) automáticamente. Aun así, se recomienda realizar una copia de seguridad previa.

---

## Novedades de la 2.1.53

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **Corrección: voz digital en 144,8125–144,950 MHz (Región 1).** La radio no dejaba emitir en DMR, C4FM, D-STAR… en el segmento de comunicaciones digitales de 2 m («Band plan: Data segment (APRS 144.800)»): solo admitía datos. El plan de la IARU Región 1 pone ahí los canales de pasarela de voz digital (144,8125, 144,8250, 144,8375, 144,8500 y 144,8625), así que ahora la voz digital se emite en todo el segmento, también desde un hotspot (estación sin operador). No en el canal de APRS (144,800) ni en 144,9625, que queda en la guarda entre segmentos; la FM de voz sigue fuera. De 144,975 en adelante (entradas de repetidor) ya se podía.
- **Corrección: voz en FM con Voice Alert en la frecuencia de APRS.** Con *APRS > Setup > Voice Alert* encendido, pulsar el PTT en 144,800 para hablar daba «Band plan: Data segment (APRS 144.800)». Voice Alert es justo eso: una llamada corta de voz en FM en la frecuencia de APRS, con el subtono de Voice Alert, para quien está en alcance simplex. Ahora sale, con Voice Alert encendido, en la frecuencia de APRS de la radio, en 144,800 y en 144,390 (Región 2); solo la voz del operador, no lo que la radio emite sola, y solo FM. Con Voice Alert apagado, como antes. Para que la otra estación abra, el canal o el VFO ha de llevar el subtono de Voice Alert en emisión (136,5 Hz en la Región 1, 100,0 Hz en la Región 2).

## Novedades de la 2.1.52

Comprobada en el PC (pruebas y grabaciones reales); sin probar aún en la radio.

- **Buscador de tonos: menos tonos falsos con señales digitales.** *Tools > Tone* daba un CTCSS con P25, Tetrapol, radiosondas, packet, Morse o DTMF. Ahora el tono ha de estar solo por debajo de 255 Hz, y uno débil ha de durar tres segundos. Comprobado con 40 grabaciones reales: la de 173,8 Hz se sigue leyendo; POCSAG y una señal GMSK propietaria aún pueden dar un tono.

## Novedades de la 2.1.51

Comprobada en el PC (pruebas y grabaciones reales); sin probar aún en la radio.

- **Tono de socorro de 121,5 MHz: sin falsas alarmas.** *! DISTRESS TONE !* (Distress beacons > homing) salía también con voz, Morse, llamadas de 5 tonos y packet. Ahora mira la forma del barrido (baja poco a poco y vuelve arriba de golpe) o, con ruido, su ritmo constante, durante un segundo entero. Comprobado con 21 grabaciones reales: solo salta con la radiobaliza, y con ruido la sigue encontrando hasta 3 dB de señal a ruido.
- **SELCALL: recepción limpia.** Cada llamada sale sola (se acumulaban: 91672, 9167291672...), el ruido ya no añade cifras, las secuencias de menos de tres cifras no se muestran, y Arriba / Abajo cambian también la norma que se recibe (el receptor se quedaba en la primera).
- **SELCALL: normas CCITT y EURO.** Comprobado con grabaciones de 9 1 6 7 2 en CCIR, EEA, EIA, CCITT y EURO; los tonos 0, 3, 4, 5, 8 y de repetición de CCITT están sin comprobar.
- **DSC de MF/HF** (módulo compartido, la DM-32 no lo usa): los dos tonos estaban cambiados.

## Novedades de la 2.1.50

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **AIR: nombres de canal de 8,33 kHz.** En 8,33 kHz la torre y las cartas dan el nombre del canal, no la frecuencia: 132,010 está en 132,00833. La pantalla de AIR muestra ahora el nombre (antes 132,008), y un nombre tecleado en la pantalla principal va a su frecuencia real: 132,005 → 132,000, 132,010 → 132,00833, 132,015 → 132,01667. Antes, 132,005 sintonizaba 5 kHz fuera de la portadora, fuera del filtro de AM. En modo aviación el paso sigue al nombre, como en la radio de un avión: un nombre de 25 kHz (132,000) pone el paso y el filtro de 25 kHz; uno de 8,33, los de 8,33.
- **AIR: para qué sirve la frecuencia.** La cabecera dice el uso de lo sintonizado, según el Anexo 10 de la OACI: *Emergency*, *Emergency guard band*, *Aerodrome surface*, *SAR auxiliary*, *Air to air*, *National voice*, *ATC voice*, *ACARS data*, *Data link (VDL)*, *ILS localizer* (décimas impares de 108–111,975) o *VOR*.
- **AIR: 243,000 MHz** (*Military guard*), la frecuencia militar de emergencia y la segunda de las radiobalizas, en AM de UHF, solo escucha. La banda militar de 225–400 MHz cuenta como modo aviación, con la escucha de 121,5 en el lado B.
- Fuente: el estudio del COIT «Elementos técnicos para la gestión de frecuencias en espacios complejos: entornos aeronáuticos» (2009) y la guía de 8,33 kHz de EUROCONTROL.

## Novedades de la 2.1.49

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **AllStarLink con su propio icono.** La app de la 2.1.48 estaba dentro de *Tools*; ahora tiene su icono **ALLSTAR** en la pantalla de apps (la segunda por orden alfabético) y ya no está en *Tools*. Funciona igual; **Back** vuelve a la pantalla de apps.

## Novedades de la 2.1.48

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **AllStarLink desde el teclado** (*Tools > AllStarLink*). Un nodo AllStarLink se maneja con DTMF en su propia frecuencia de FM; hasta ahora había que teclear o guardar cada orden en el marcador. La pantalla nueva las compone: tecleas el número de nodo, **Arriba / Abajo** eligen qué hacer y **OK** lo emite.
  - Órdenes: *Connect* (`*3` + nodo), *Monitor* (`*2`, solo escucha), *Disconnect* (`*1`), *Status* (`*70`), *Say the time* (`*81`) y *Disconnect all* (`*71`).
  - **P1 / P2** recorren los 8 últimos nodos usados, que se guardan.
  - **`#`** abre los códigos: la cifra tras el asterisco de conectar, escuchar y desconectar, por si el dueño del nodo la cambió.
  - Usa el mismo *DTMF lead-in* que el marcador y necesita un canal de FM con la frecuencia (y el subtono) del nodo. La radio no entra en la red por sí sola: hace falta un nodo al alcance por radio.
- En *Tools*, SELCALL salía bajo el grupo «System»; ahora está con el marcador y AllStarLink en «Send».

## Novedades de la 2.1.47

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **MDC-1200: cada operación con su nombre.** La pantalla de decodificadores mostraba *PTT start*, *PTT end* y, para todo lo demás, *other*. Ahora nombra las operaciones conocidas: *Emergency*, *Emerg. ack*, *Radio check*, *Check ack*, *Call alert*, *Monitor*, *Status req*, *Status nn*, *Message nn*, *Enable* y *Disable*. Lo que no está en la tabla sale con sus dos códigos (*op 7E/A5*), sin esconder nada. Motorola no publica la tabla: los códigos son los que dan otros decodificadores libres (`src/mdc_names.h`). La radio solo los muestra; no obedece ni contesta a ninguno.

## Novedades de la 2.1.46

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **MDC-1200: ya no se pierden ráfagas limpias.** El preámbulo de MDC es un tono fijo y no da al reloj de bits nada con qué engancharse antes de la sincronía: según el instante en que llegaba la ráfaga, el decodificador la perdía aunque no hubiera ruido (de ninguna al 31 % de las ráfagas, un 6 % de media). Ahora lleva tres relojes de bits separados un tercio de bit, cada uno con su decodificador; una ráfaga leída por dos se avisa una sola vez. Medido en el PC con ráfagas del propio firmware: sin ruido 94 % → 100 %; con 10 dB de señal/ruido 76 % → 91 %; con 8 dB 50 % → 70 %. Ningún falso en 4 horas de ruido.
- **MDC-1200: las ráfagas de nivel muy bajo.** El decodificador recibía el audio dividido entre cuatro y una ráfaga muy baja se perdía en el redondeo; ahora lo recibe entero.
- Comprobado además con seis grabaciones de MDC-1200 (no van en el repositorio): se leen las cuatro que llevan una ráfaga completa; las otras dos no las lee tampoco un decodificador independiente.

## Novedades de la 2.1.45

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **DMR: el límite de emisión, como pide la norma.** En un canal DMR la emisión se corta a los 3 minutos como mucho (ETSI TS 102 361-2: de 0 a 180 s), aunque *TX limit* esté en 5 min; *Off* sigue sin límite. En FM y en los demás modos, 5 min sigue valiendo.
- **DMR: la radio contesta «función no disponible».** Cuando otra radio le pide por su ID algo del juego de funciones estándar que WAVE-X+ no tiene, ya no calla: contesta con `NACK_Rsp` (obligatorio en la norma, 5.1.2). Solo a peticiones dirigidas a su propio ID; nunca a grupos, a respuestas de otras radios ni a lo que envía un repetidor o un sistema de trunking. *DMR replies = Off* también la apaga.

## Novedades de la 2.1.44

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **Registro de depuración: el GPS.** Con *Cable = Debug log*, cada 5 s: `gps fix 3D used 9 view 14 snr 38 hdop 0.9 age 0 nmea 1234 ant ok` (posición 2D / 3D o ninguna, satélites usados y vistos, señal media de los usados en dB-Hz —sin posición, la de los 4 más fuertes—, HDOP, segundos desde la última posición, frases recibidas del módulo y lo que el módulo dice de su antena). `tools/traza.py` lo resume por tramo: porcentaje del tiempo con posición, satélites, señal, y avisa si el módulo no manda nada o la señal es floja.
- **Chequeo general del receptor con el cable, paso a paso y sin instrumentos** (suelo de ruido, silenciador, ruido del sitio, GPS), con los resultados del 2027-01-01 en una radio de sección B: [Sensibilidad §3.4](docs/es/SENSIBILIDAD.md#34-chequeo-general-con-el-cable-sin-instrumentos). El silenciador y el GPS, bien; el nivel en dBm de la sección B marca de menos por abajo y queda pendiente de medir con generador. Las especificaciones del fabricante (−122 dBm a 12 dB SINAD, ±2,5 ppm...) quedan como criterio en el §3.5.
- **`tools/traza.py`**: un canal vacío de la DM-32 ya no sale como «señal floja».

## Novedades de la 2.1.43

Compilada y comprobada en el PC (pruebas; el firmware compilado con el compilador de la radio); sin probar aún en la radio.

- **Texto con las UV-32: los mensajes largos llegan enteros.** Un texto de más de 25 caracteres va en dos paquetes, y el final del segundo pisaba el principio del primero (su preámbulo y su sincronía) antes de emitirse: no llegaba entero nunca. Arreglado; los textos cortos salen al aire igual que antes, símbolo a símbolo.
- **8 KB de RAM más.** La cola de emisión de ese texto guarda ahora los bits (128 bytes) en lugar de los símbolos (8 192 bytes). El margen de pila pasa de 8,9 a 16,9 KB.
- **Más comprobaciones, mismo firmware.** El modo hotspot y los modos digitales (M17, NXDN, YSF, D-STAR, P25) probados en el PC con tramas dañadas (`make fuzz`, `tests/fuzz_dig.c`): 6 millones de rondas del hotspot y cientos de llamadas dañadas por modo, sin un solo fallo de memoria. El firmware no cambia.
- **Manuales: M17 y los puntos de acceso MMDVM.** El firmware de módem MMDVM de G4KLX ya no lleva M17 desde agosto de 2025: un repetidor o punto de acceso actualizado con él no pasa M17 (nota en *DV > Reflectors*).

## Novedades de la 2.1.42

Compilada y comprobada en el PC (pruebas; el firmware compila en la CI); sin probar aún en la radio.

- **Recepción: las bandas de telefonía móvil, cerradas.** De 824 a 849 y de 869 a 894 MHz (solo al alcance con *Wide receive*) el receptor queda apagado: sin sonido, sin nivel en el medidor ni en el analizador, nada para los decodificadores. El teclado y el CAT las rechazan («Cellular band: no receive») y el VFO salta por encima. Es lo que pide la FCC a un receptor de barrido (47 CFR 15.121).
- **Emisión: fuera el modo sin límite.** El firmware tenía un modo de instalación que dejaba emitir en todo el margen del aparato (136-174 y 400-470 MHz) sin mirar la región ni las bandas; el instalador de WAVE-X+ no lo ofrecía, pero la marca seguía en la imagen. Ya no existe: una imagen marcada así emite como cualquiera, en las bandas de aficionado de la región (y lo que diga *TX range*).

## Novedades de la 2.1.41

Compilada y comprobada en el PC (pruebas, fuzzing y sanitizadores; el firmware compila en la CI); sin probar aún en la radio.

- **Repetidores: la distancia a los lejanos.** Todo repetidor a más de 2097 km salía a «2097 km» y sin orden entre ellos (la raíz cuadrada entera se quedaba corta). Ahora sale su distancia.
- **APRS: la velocidad de un `$GPRMC`.** Una velocidad por encima de 1160 nudos en una trama de GPS en crudo daba una cifra falsa (la cuenta no cabía en 32 bits). Arreglado también en el núcleo común (aprs-core), con su caso de prueba.
- **GPS: ruido en la línea.** Un número absurdo en una sentencia NMEA dañada desbordaba al leerlo o al pasarlo a km/h; ahora se acota.
- **Más firme por dentro.** El detector de tonos (CTCSS / DCS) ya no depende de un desbordamiento con signo, y dos cuentas del audio (tono lateral y DSP) tampoco de desplazar un negativo. El resultado es el mismo.
- **Pruebas nuevas: `make fuzz`.** Lo que llega del aire y del cable (APRS, AX.25 / FX.25 / IL2P, AIS, DSC, SAME, SSDV, D-PRS, NMEA, 406 MHz, RDS) dañado a propósito, y la flash dañada (ajustes a cualquier valor, canales y bases de datos con cabeceras que mienten) con toda la interfaz recorrida encima, bajo los sanitizadores: más de 10 millones de entradas, ninguna corrupción de memoria.

## Novedades de la 2.1.40

Compilada en el PC; la corrección de audio de la sección B está pendiente de confirmar en una radio.

- **FM: audio en las radios de sección B (FD6818B).** La FM analógica no sacaba nada por el altavoz con el DSP apagado (solo se oía por el camino del DSP). El arranque de la sección B dejaba el volumen analógico de recepción del FD6818 (registro 0x53, campo `audio_rx_gain`) casi en silencio, de modo que solo sonaba el camino digital por el HR_C7000. La FM sube ahora ese volumen. Las radios de sección A quedan igual.

## Novedades de la 2.1.39

Compilada y comprobada en el PC (pruebas); sin probar aún en la radio.

- **CW: la velocidad que se enseña y el texto a baja velocidad.** El decodificador tomaba los puntos por rayas cuando una estación iba a menos de la mitad de la velocidad aprendida antes: la pantalla daba el triple (5 salía 15, 9 salía 27, 11 salía 33 tras una estación más rápida) y el texto era `T TT TTT`. Ahora compara los últimos signos entre sí y con los huecos: sigue de 5 a 40 palabras por minuto y los cambios de una a otra; la cifra va redondeada (11 salía 10).
- **Tools > DSP now: *CW pitch* y *CW filter*, los puestos.** Solo acertaba con las tres primeras opciones: 800 Hz salía como 300 Hz.
- **FM comercial: se ven las otras redes (EON).** Las emisoras mandan los trozos de EON por turno, y se pedían dos iguales seguidos, que no llegaban nunca: sin nombre, y *RDS traffic: Switch* no tenía adónde ir.
- **Debug log: la misma traza que la RT-880G**, con el modo, el *glitch*, la ganancia y la identificación del VOR, y `tools/traza.py`, que lee una radio o las dos a la vez, la guarda y hace el resumen.

## Novedades de la 2.1.38

Compilada y comprobada en el PC (núcleo con 49 comprobaciones; el simulador enlaza); sin probar aún en la radio.

- **SELCALL (llamada selectiva de 5 tonos)**: app nueva en *Tools > SELCALL*. Estándares CCIR, EEA, ZVEI1, ZVEI2, EIA; tecleas dígitos y OK los envía por aire (FM), y las secuencias que llegan se decodifican en vivo. Tonos por el HR_C7000 (como el DTMF) y decodificación por banco Goertzel en software. Las A-F y el tono de repetición hay que verificarlos en el aire.
- Dos ideas (anti-tearing del LCD por el pin TE del ST7789; ajuste de audio TX del FD6818) se investigaron y **no** se hicieron, con razones, en `docs/dev/HARDWARE.md`.

## Novedades de la 2.1.37

Compilada y comprobada en el PC (pruebas y simulador); sin probar aún en la radio.

- **Cargar tu propia imagen para SSDV desde el instalador web**: la sección *Image to send (SSDV)* codifica la imagen a paquetes SSDV en el navegador y los escribe en la radio; la app SSDV la envía con `#`. El codificador usa las mismas tablas que el decodificador de la radio y se comprueba con un round-trip (codifica → decodifica con el decodificador del firmware). Múltiplo de 16, hasta 112 paquetes. (La *Picture to send* de SSTV de la 2.1.36 ya cargaba imagen para SSTV.)

## Novedades de la 2.1.36

Compilada y comprobada en el PC (pruebas y simulador); sin probar aún en la radio.

- **Trunking P25 — denegación / cola y roaming**: siguiendo un canal de control P25, la pantalla muestra **BUSY** o **QUEUED** cuando el sitio deniega o encola llamadas, y marca **ROAM** en ámbar cuando el canal de control es de otro sistema (como el roaming de TETRA).
- **Satélites — el split de los lineales se arregla solo**: el tipo de transpondedor (FM / invertido / no invertido) se pone según el número NORAD del satélite (FO-29, AO-7, RS-44, CAS-4A/B, AO-73, JO-97, EO-88, TO-108 son invertidos), así que la subida sigue a la bajada al revés **sin pulsar 1 cada vez**. Se puede cambiar con `1`.
- **SSDV — enviar la imagen guardada**: en la app SSDV, `#` emite la imagen que haya en flash (la última recibida o una cargada con el instalador) por la capa física de D-STAR, tal como la manda el tracker APRS LoRa+, para que el tracker y la app la reciban.
- **SSTV — foto para enviar aparte del splash**: carga una foto con el instalador («Picture to send»), en su propia zona de flash; la bienvenida sigue siendo la marca del firmware. En SSTV, `*` cicla a **«Loaded picture»**.
- Los documentos de versión se pusieron al día y ahora los comprueba `version_test` (no vuelven a quedarse atrás).

## Novedades de la 2.1.35

Compilada y comprobada en el PC (pruebas y simulador); sin probar aún en la radio.

- **Balizas IBP (NCDXF / IARU) simplificadas**: en lugar del app y el medidor de señal, al sintonizar una de sus frecuencias (18.110, 21.150, 24.930 o 28.200 MHz; la radio no baja a 14.100) la **tarjeta de abajo** dice, con la hora del GPS, qué baliza de las 18 está emitiendo: indicativo, locator, distancia, rumbo, los segundos que le quedan y la siguiente. Misma tabla y horario que la app APRS LoRa+ y la **RT-880G** (su tarjeta de Operación), que es de donde viene la idea. Fuera el app *IBP beacons*, `ibp_meter` y su pantalla (unas 270 líneas menos).

## Novedades de la 2.1.34

Compilada y comprobada en el PC (pruebas y simulador); sin probar aún en la radio. Al estilo del menú APRS de los Yaesu (FT5D / FTM-400) y en paridad con la RT-880G.

- **Voice Alert** (*APRS > Setup > Voice Alert*). La baliza sale con el subtono CTCSS de la región y la radio avisa (**VOICE ALERT**, cian) de las estaciones que oye con ese mismo tono: están en **alcance simplex de voz**. El subtono va por región IARU: **136,5 Hz** en la Región 1 (Europa, en 144,800 MHz), **100,0 Hz** en la Región 2 (América) y el que se elija en *Voice Alert tone* en la Región 3 (136,5 por defecto). En la 1 y la 2 es fijo. La CTCSS en TX (bajo el AFSK del códec) y la lectura del tono en RX (con el detector `tonefind`) quedan por comprobar en la radio.
- **Timbre de proximidad** (*APRS > Setup > Range ringer*, 0 off … 100 km): avisa (**STATION IN RANGE**, verde) cuando cualquier estación entra en el radio elegido, una vez, y vuelve a avisar al reentrar. El aviso de favoritos lo da ya la vigilancia de grupo.
- **Tarjeta emergente coloreada por clase**: la tarjeta de estación oída toma el color de la clase del paquete —posición en verde, objeto o ítem en ámbar, estación meteorológica en cian— y conserva el rojo de la emergencia; también lo pone en el encabezado.
- Mismas normas, formatos y grafía APRS que el tracker, el iGate, la app Android y la RT-880G.

## Novedades de la 2.1.33

Compilada y comprobada en el PC (pruebas y simulador); sin probar aún en la radio.

- **Balizas IBP (NCDXF / IARU)** en *Tools > Measure > IBP beacons*. Con la hora del GPS la radio sabe qué baliza de las 18 está en cada una de las cinco frecuencias (14.100, 18.110, 21.150, 24.930 y 28.200), con su distancia y rumbo, y escucha en CW. Por el nivel de la señal dice cuántas de las cuatro rayas (100 W, 10 W, 1 W y 100 mW) se han oído, sin decodificar el Morse. Dos formas: seguir una baliza por las bandas (`#`) o quedarse en una banda y oírlas pasar. `*` abre la rejilla de lo oído (18 × 5). Misma tabla y horario que la app APRS LoRa+ y la RT-880G.

## Novedades de la 2.1.32

Compilada y comprobada en el PC (pruebas y simulador). Verificado en la radio (EA7JRS): recepción APRS —una baliza a 350 km— y CW (TX y RX) con los trackers; las cifras de margen de señal débil son del PC.

- **APRS a 1200 con señal débil: el decodificador de la RT-880G.** La recepción AFSK 1200 pasa a decodificar con siete decisores a la vez (cada uno corta a otra altura, para el audio con los tonos descompensados), confianza por bit y corrección de bits, el mismo módulo que la RT-880G. En pruebas con ruido lee bastantes más tramas donde antes se perdían: por ejemplo, de 58 a 164 de 200 en un nivel de ruido, y de 0 a 31 en otro más fuerte. Misma grafía y lógica APRS que el resto del ecosistema (tracker, iGate, app).
- **APRS FSK 4800 (G3RUH) con señal débil.** La recepción FSK 4800 de los trackers APRS LoRa+ pasa del decisor único al mismo decodificador de tres decisores con confianza y corrección de la RT-880G. Lee la trama del tracker igual que antes y, con ruido, más tramas (p. ej., con Eb/N0 de 9 dB, de 4 a 14 de 50). La emisión FSK 4800 no cambia.

## Novedades de la 2.1.31

Compilada y comprobada en el PC (pruebas y simulador). El arreglo del squelch de AM (issue #212) está verificado en la radio (EA7JRS y un probador, 10/10 en banda aérea AM); el fin de llamada M17 por EOT y la recepción de paquetes M17 siguen sin probar en la radio.

- **Squelch en AM: cierra al acabar la recepción** (corrige el issue #212). En AM (banda aérea y VFO) el silenciador ya no se queda abierto con estática tras una comunicación, ni el S-meter clavado en S9+20: al caer la portadora el canal cierra y el AGC vuelve a ganancia plena, sin tener que resintonizar.
- **M17: fin de llamada por el burst EOT.** La recepción M17 termina al momento cuando el emisor cierra con el patrón EOT (555D) sin poner el bit de fin del número de trama, como hace MMDVMHost por hotspot o reflector; antes se arrastraba la última sílaba en el ruido hasta el tiempo de espera.
- **M17: recepción de modo paquete (SMS).** Además de la voz, WAVE-X+ recibe paquetes M17 (sincronismo 75FF): los mensajes de texto (SMS) entran en la bandeja de mensajes bajo el indicativo del emisor. De momento solo recepción.

## Novedades de la 2.1.30

Compilada y comprobada en el PC (pruebas y simulador); sin probar aún en la radio salvo donde se diga.

- **Recepción de TETRA** (fases 1-5). Sobre la toma ancha a 32 kHz del HR_C7000 (fase 1, probada en la radio): núcleo de recepción del enlace descendente (red, llamadas, bloques), app TETRA con red/país/operador, descifrado por red con la SCK (guardada por MCC/MNC y auto-aplicada), país por el Boletín UIT-T E.212, operadores de España, memorias de frecuencia y **roaming por ubicación** (el MCG de la celda en verde si coincide con tu país, ámbar en roaming). La voz se activa cargando las tablas ETSI (EN 300 395-2) con el instalador web; no se distribuyen en la imagen.
- **DSC / AIS Clase M — hombre al agua** (EN 300 338-6). Una alerta DSC de socorro con naturaleza «man overboard» (canal 70) se titula «DSC MAN OVERBOARD»; en el AIS que entra por NMEA, los textos «MOB OFF» / «MOB CANCEL» cierran la alerta.
- **DSC de MF/HF** (1615/1785 Hz, 100 bd) en el módulo compartido, con autocentrado (AFC): para un receptor SSB/HF del ecosistema.

## Novedades de la 2.1.29

Probada en la radio por EA7JRS con grabaciones I/Q (SDRplay RSPdx-R2 con GPSDO Leo Bodnar LBE-1420, firmwares de prueba `2.1.28-W1` a `2.1.28-W7`, 2026-12-26).

- **APRS sigue el ancho del VFO.** La app APRS y las balizas ya no fuerzan FM ancha: emiten y escuchan con *Settings > Width*. En estrecho (12,5 kHz, el de 144.800 en la Región 1 de la IARU) la baliza AFSK sale con 1,65 a 2,0 kHz de pico, limpia y sin ensanchar el canal (5,6 kHz de banda); en ancho, ~2,85 kHz. En estrecho tampoco entra ruido con el silenciador del VFO, y se siguen recibiendo las balizas de otras estaciones.

## Novedades de la 2.1.28

Probada en la radio por EA7JRS con grabaciones I/Q (SDRplay RSPdx-R2 con GPSDO Leo Bodnar LBE-1420, firmwares de prueba `2.1.27-F4B` a `2.1.27-F4L`, 2026-12-26).

- **La radio va más ágil: la flash de programa se lee de cuatro en cuatro bits.** El cargador de Baofeng la deja en su modo más lento (un bit, reloj dividido por 4) y WaveX nunca lo cambiaba. Ahora, al encender, se comprueba que la flash da lo mismo de las dos maneras y se pasa al modo rápido: arranque y menús más fluidos, y el código que no está en la caché va unas 3 a 9 veces más rápido (el códec de voz desde flash: decodificar 12,9 → 4,3 ms, codificar 74 → 20 ms por trama). Antes de cualquier reinicio vuelve al modo lento, el único que entiende el cargador. Encender con **SK2** pulsado la deja en lento; *Tools > Radio check > OK* (*Codec test*) dice cómo está y `*` la cambia.
- **CW: la portadora sale limpia.** El tono local se colaba en la emisión: bandas a ±pitch y sus armónicos a solo 15-22 dB de la portadora. Ahora, mientras se emite en CW, el módem no pone nada sobre la portadora (desviación, PTT y amplitudes de modulación a cero) y esas bandas quedan al nivel del ruido de la radio (−40 a −51 dBc); el tono local se sigue oyendo.
- **APRS 1200 con su desviación.** Las balizas AFSK salían con solo 0,8 a 1,35 kHz de desviación, y cambiando de una a otra: el generador de tonos del módem no da más. Ahora los tonos se generan como sonido y van por el camino de reproducción al modulador, con el micrófono silenciado: unos 2,3 kHz en los tonos y picos por debajo de 3 kHz, limpios (tercer armónico a −67 dBc), y se decodifican con el decodificador de la propia radio en AX.25, FX.25 e IL2P.
- ***Tools > Radio check > OK* abre *Codec test***: mide el códec de voz desde RAM y desde la flash (para la fase siguiente del estudio de memoria) y muestra el modo de la flash.

## Novedades de la 2.1.27

Probada en la radio por EA7JRS (firmware `2.1.25-S2`, 2026-12-26), salvo el nombre que deja en *Auto TX* una emisión que no sea APRS.

- **Solo el APRS emite por su cuenta.** La baliza CW, el zorro y ARTS ya no sobreviven al apagado: la radio se enciende siempre con ellos parados y solo emiten con la app Morse abierta; al salir de ella se paran y lo dicen. El arranque con `*` y confirmación sigue igual.
- **Las tramas APRS se ven al emitirse.** La baliza, los acuses y las tramas repetidas salían sin encender nada. Ahora el LED se pone en rojo y la pantalla de inicio muestra **TX APRS** con la frecuencia por la que sale; en las demás pantallas, el icono de señal de la barra de estado pasa a rojo.
- ***Tools > Radio check* dice qué emitió sola.** Su última línea, **Auto TX**, nombra la última emisión hecha sin el PTT, dónde y hace cuánto: en verde si fue APRS, en naranja cualquier otra (baliza CW, zorro, ARTS, señales de la emergencia EAI, PTT o tramas desde el PC). Y sus dos últimas líneas (códec y ajustes), que quedaban fuera de la pantalla, ya caben.
- **Los ajustes de APRS están en *Settings > APRS*.** El grupo abre la lista completa (antes solo tenía 6 filas y el resto estaba en la app). *Back* guarda y vuelve a *Settings*, y al entrar por ahí la radio no cambia de frecuencia. *KISS on* es la última fila de la lista; *Text format*, que es de DMR, pasa a *DMR & digital*. En la app APRS, la tecla `9` ya no abre la lista: dice dónde está.
- **Instalador, satélites**: ya no deja `satellites: AMSAT: Failed to fetch`. SO-131, que no tiene órbita publicada, no viene marcado, y el boletín de AMSAT se lee de una copia diaria.

## Novedades de la 2.1.26

Compilada y comprobada en el PC; **sin probar aún en la radio**.

- ***CW filter* tiene el ancho que dice con cualquier *CW pitch*.** Hasta ahora solo era exacto con la nota en 700 Hz: con 300 Hz, *250 Hz* medía 106 Hz, y con 1000 Hz, 320 Hz. Ahora los seis anchos (50, 100, 150, 250, 350 y 500 Hz) miden lo que dicen, con un 0,4 % de error como mucho, en las quince notas. A 700 Hz casi no cambia (el de 250 Hz medía 237).

## Novedades de la 2.1.25

Compilada y comprobada en el PC; **sin probar aún en la radio**.

- **IL2P se emite con su corrección de errores al máximo** (el nivel 1 de IL2P, «max FEC», que es el que Dire Wolf usa de fábrica): 16 bytes de control por bloque, que corrigen 8 bytes erróneos, en lugar de 2 a 8 según el tamaño. Con ruido donde antes llegaban 80 tramas de 200 en AFSK 1200, llegan 166; leyendo con el propio DM-32, de 89 a 181 con algo menos de ruido. Cuesta de 8 a 14 bytes más por trama: 0,09 s a 1200. **Lo leen los equipos sin actualizar** (la cabecera dice el nivel, y todos leían ya los dos). Es un cambio común al ecosistema: trackers, iGate y la RT-880G emiten igual.
- En *APRS > Setup > FEC* no cambia nada: sigue llamándose *IL2P+CRC*.

## Novedades de la 2.1.24

Compilada y comprobada en el PC; **sin probar aún en la radio**.

- **APRS a 1200 con señal floja: más tramas y casi ninguna falsa.** Cuando una trama llega con el CRC mal, la radio prueba a arreglar uno o dos bits. Hasta ahora probaba todos los bits de la trama, y de cada cien tramas arregladas así una salía equivocada (más errores de los que se pueden arreglar y un CRC que cuadra por azar). Ahora el demodulador dice de qué bits no estaba seguro y solo se prueban esos: uno, o dos. En el CD de pruebas de WA8LMF con ruido añadido (24 pasadas de las pistas 1 y 2): de 14 141 tramas buenas y 24 equivocadas a **15 166 buenas y 1 equivocada**. Con el CD tal cual: 985, 946, 100 y 102 tramas en las cuatro pistas (antes 980, 939, 100 y 99; Dire Wolf con los mismos archivos: 978, 927, 100 y 99).
- **APRS FSK a 4800**: ya no se intenta arreglar bits. En FSK un bit mal en el aire son hasta seis en la trama, y el arreglo no recuperaba ninguna; solo dejaba pasar, alguna vez, una equivocada. FX.25 e IL2P siguen corrigiendo como antes.
- Cuesta 0,6 KB de flash y 0,4 KB de RAM.

## Novedades de la 2.1.23

Probada en la radio por EA7JRS (firmware `2.1.23-T1`, 2026-12-26).

- **La baliza CW, el zorro y ARTS ya no arrancan solos al elegirlos.** En *CW keyer > Down*, la fila *Mode* solo elige el modo. Para que la radio empiece a emitir por su cuenta hay que pulsar `*` y confirmar con OK la pregunta *Start ...?*; `*` otra vez lo para, y cambiar de modo también. Antes bastaban dos pulsaciones de una tecla lateral en esa fila para dejar la radio emitiendo sola cada minuto.
- **Aviso fijo mientras emite sola**: la barra de estado muestra **BCN**, **FOX** o **ARTS** en naranja, en todas las pantallas.
- **Quien tuviera uno de esos modos activo lo encontrará parado** tras actualizar: se arranca de nuevo con `*`. `#` sigue enviando una vez.

## Novedades de la 2.1.22

Instalada y probada en la radio por EA7JRS (2026-12-26). La recepción de P25 fase 2 no se ha podido oír con una señal real.

- **La recepción de APRS a 1200 ya no depende del nivel del audio.** El demodulador trabaja con enteros y con audio flojo perdía tramas: en la pista 2 del CD de pruebas de WA8LMF, con el audio a la cuarta parte, 568 tramas de 940; ahora 938. Antes de demodular lleva el audio a un nivel fijo, sin recortarlo. Con el audio a su nivel no cambia nada (980, 939, 100 y 99 en las cuatro pistas).
- **Posiciones con el hemisferio en minúsculas** (`3301.22n/11653.34w`): se leen, como hacen Dire Wolf, aprx y aprslib.
- **GPS en crudo por APRS** (`$GPRMC`, `$GPGGA`): además de la posición, la velocidad y el rumbo de RMC y la altitud de GGA.
- **P25 fase 2 (TDMA) en recepción.** Con *P25 trunking* activo, una llamada concedida en un canal de dos slots ya se sigue: la radio va a su portadora y a su slot y la voz sale por el códec de Baofeng, el mismo de DMR. Antes decía «Phase 2: can't follow». Solo recepción y sin claves: una llamada cifrada no se oye. **Comprobado en el PC con una señal modelada; aún no con una red real.** Cuesta 8,8 KB de flash.

## Novedades de la 2.1.21

Probada en la radio por EA7JRS (2026-12-25).

- **Otros 66 KB de flash libres: los símbolos APRS van en la memoria de datos.** Los 192 dibujos de los símbolos salen del firmware. El instalador web los carga en la radio al pulsar **Connect to WAVE-X+**, solo si faltan o son de otra versión. La flash libre pasa de 79 a 145 KB.
- **Después de actualizar, conecta una vez la radio a la página.** Hasta entonces las listas y el mapa de APRS salen sin símbolo y la radio lo avisa al abrir APRS (*Symbols missing: web installer*). Todo lo demás funciona igual.
- **About** ya no lleva el logo pequeño; la pantalla de arranque no cambia.

## Novedades de la 2.1.20

Los gráficos, probados en la radio por EA7JRS (2026-12-25); los satélites, comprobados en el PC y aún sin probar en una radio.

- **Satélites: solo los que la radio puede trabajar.** El instalador web ya no descarga grupos enteros de CelesTrak: ofrece una lista para marcar (hasta 10) con voz FM en 2 m / 70 cm (ISS, SO-50, AO-91, AO-123, SO-131…) y los digipetidores APRS de 145.825, tomada de la lista de satélites FM en servicio de AMSAT. Cada uno se escribe con sus frecuencias, su tono y una nota.
- **APRS por satélite.** En *ISS APRS* (o *SONATE-2*, *NO-44*), OK sigue al satélite con su Doppler y el APRS pasa a ir por él: **P2** envía tu baliza con la ruta `ARISS,WIDE2-1` y lo que repite el satélite sale como estación oída. Al acabar el pase vuelve tu frecuencia de APRS. Ver la [guía de APRS](docs/es/GUIA_APRS.md).
- **35 KB más de flash libres.** Las fuentes y los iconos se guardan sin sus zonas vacías; la pantalla es idéntica. La flash libre pasa de 44 a 79 KB.

## Novedades de la 2.1.19

Probada en la radio por EA7JRS (2026-12-25).

- **Otros 11 KB de RAM libres.** Tres búferes que solo usa el bucle principal (el del enlace con el PC, las copias de trabajo de los ajustes y la lista de satélites) pasan a una parte de la memoria compartida con el módem que estaba sin usar. El margen de pila sube de 7,9 a 19 KB. No cambia nada a la vista; *Tools > Radio check* añade «Cold ok» a su última línea.

## Novedades de la 2.1.18

Probada en la radio por EA7JRS (2026-12-25).

- **31 KB de flash y 7,7 KB de RAM libres.** La flash libre pasa de 13 a 44 KB y el margen de pila de 24 bytes a 7,9 KB: sitio para funciones nuevas. Lo que más pesaba era el codificador del vocoder IMBE de terceros, que nadie usaba desde la 1.1.2 y seguía dentro (20 KB). La voz recibida en P25 y C4FM VW no cambia.
- **Quitada la app SCOPE** (el analizador de banda). *HUNT* sigue buscando las señales más fuertes.
- **Quitado el APRS de 300 bd en HF**, que solo recibía. *Modem* queda en *AFSK 1200*, *FSK 4800* y *Off*; si tenías *HF 300 bd*, vuelve a *AFSK 1200*.

## Novedades de la 2.1.17

Comprobado en el PC (pruebas y simulador); sin probar aún en una radio.

- **Arreglado: las balizas APRS no salían con el squelch abierto.** Con el squelch a 0, o abierto por el ruido en la frecuencia APRS, todo quedaba en «Channel busy»: ni balizas automáticas, ni mensajes, ni acuses. Ahora el squelch abierto solo retiene sus 3 primeros segundos; un paquete que oye el módem sigue reteniendo.
- **Tarjeta de estación APRS oída, en el centro.** Con la app APRS cerrada, la estación oída sale en una tarjeta bajo la frecuencia (antes una tira arriba): símbolo y tipo, indicativo, distancia y rumbo, movimiento o tiempo, por dónde llegó y su texto. OK abre su ficha; Back la cierra.

## Novedades de la 2.1.16

Comprobado en el PC (pruebas y simulador); sin probar aún en una radio.

- **VOR cercanos en la app AIR.** *AIR > OK > Near VOR* muestra los 100 más cercanos, con distancia y rumbo desde tu GPS; OK sintoniza. Al confirmarse el ident Morse, la tarjeta pone el nombre, la distancia y el rumbo, o «not in the list» si no está en tu lista.
- **Instalador de VOR** (`vor.html`, con un botón en el configurador web). Descarga la base de OurAirports, la filtra por países y por distancia a tu posición, y la envía a la radio: caben 1152. En España usa los 87 VOR del AIP de ENAIRE (ENR 4.1), la misma tabla que la RT-880G, en lugar de los de OurAirports. La lista se conserva al actualizar el firmware. **Es para escuchar e identificar, no para navegar.**
- **Baliza APRS con una tecla.** *Settings > Keys*: la acción **APRS beacon** se puede poner en SK1, SK2 y en las pulsaciones largas de SK1, SK2, P1 y P2. Envía una baliza desde la pantalla principal y vuelve a tu frecuencia.
- **[Guía de APRS](docs/es/GUIA_APRS.md) nueva** ([English](docs/en/APRS_GUIDE.md)): uso, funcionamiento y las 48 filas de *APRS setup*.
- **Arreglado:** al volver con *Back* desde las listas de AIR y Marine quedaban restos en pantalla, y en AIR cambiaba el rótulo sin cambiar la frecuencia.

## Novedades de la 2.1.15

- **Ident Morse de VOR / ILS en la app AIR.** Se lee solo en 108–118 MHz, a la velocidad lenta de los VOR (6 a 14 WPM) y con señal débil. Al oírlo dos veces (tres si son dos letras) la tarjeta lo muestra en grande como *ident confirmed*; se borra al cambiar de frecuencia o tras 60 s sin oírlo. Probado en la radio por EA7JRS con señal débil bajo ruido.
- **Con la guardia puesta.** Al entrar por la categoría *NAV VOR/ILS*, la guardia de 121.500 dejaba el decodificador apagado. Ahora decodifica, y **la guardia de 121.500 se detiene mientras se está en 108–118 MHz** (sus saltos cortarían las letras); vuelve sola al salir de esa banda.
- **Tarjeta del VOR más grande**, con el ident en grande y debajo el texto recibido.
- **CW: todos los tonos de *CW pitch*.** Con 350, 450, 550, 650, 750, 850 o 950 Hz el decodificador de CW no leía nada; ahora funciona con todos, de 300 a 1000 Hz. Probado en la radio.

## Novedades de la 2.1.14

Conformidad APRS: el DM-32 se pone al día con el núcleo común `aprs-core`, para que el formato y la lógica APRS sean **idénticos** en todos los equipos del ecosistema (tracker, iGate, app Android, sat-aprs). Comprobado en el PC con los mismos vectores de conformidad; sin cambios de pantalla ni de uso.

- **Localizador en 180° E.** El cálculo del localizador Maidenhead daba la vuelta mal justo en el antimeridiano (180° E); ahora toma ese caso (obligatorio en las pruebas de la IARU).
- **APRS, IL2P y manipulador al día con `aprs-core`.** Correcciones de la revisión del núcleo común (mismos ficheros y vectores que `aprs-core`, `tests/aprs.tsv`), para no divergir del resto de equipos.
- **PHGR correcto.** El dígito de tasa de PHGR se interpreta solo con su barra; añadidos vectores de PHG.
- **Mensajes: las llaves no son número.** Un `{` en el texto de un mensaje ya no se confunde con el número de secuencia.
- **Mensajes: repetido por número y texto.** Un mensaje repetido se reconoce por su número **y** su texto, no solo por el número.
- **SmartBeaconing más fino.** El giro a baja velocidad se calcula sin redondear a mph enteras.

## Novedades de la 2.1.13

Modos marítimo y aeronáutico, repetidores y satélites (comprobado en el PC con render del simulador; el decodificado real de un VOR débil verificado en la radio (un VOR a 35 km, EA7JRS)).

- **Modo marítimo (sea-walkie) y aeronáutico (cockpit): pantalla dedicada.** La pantalla principal de cada modo se dibuja ya como la vista previa aprobada: en marino, grupo · VFO · potencia arriba, el canal **CH NN** grande y centrado con su rol y frecuencia, panel **B WATCH** (guardia en VFO B) y el **S-meter nativo** de la radio; en aeronáutico, **AM + rol**, la frecuencia grande, el paso + filtro AM, el S-meter y el panel **VFO B GUARD 121.500**.
- **La app Marine entra directa al walkie.** Ya no muestra un submenú: abre la vista de operación. Los decodificadores **DSC** (canal 70) y **406 MHz** corren de fondo y el socorro salta su tarjeta solo; el **AIS** va en la lista APRS; la **lista de canales** (grupos INT / USA / CAN) y la **selección de guardia** (CH 16 / DSC 70 / EPIRB 406 / AIS / tri) se alcanzan desde el walkie con **OK** y con la tecla **✱**.
- **Teclas del cockpit.** En aeronáutico, **✱** selecciona el paso **8,33 / 25 kHz**. En marino, **✱** cicla la guardia de VFO B. **P1 / P2** ajustan el squelch con aviso en pantalla (P1 hasta 0 = abierto).
- **Salida limpia de los modos.** Al salir de marino, aeronáutico o satélite, la **VFO B** vuelve a como estaba antes de abrir la app (ya no se queda la guardia / escucha / enlace del modo), y la pantalla se redibuja entera sin restos.
- **Baliza VOR / ILS en aeronáutico.** El identificador Morse de un VOR/ILS va a **1020 Hz**; el decodificador se centra ahí en las frecuencias NAV (108–118 MHz) para sacarlo del ruido, el ident se refresca también en AM de aire y el cockpit muestra su panel.
- **Desplazamiento automático de 145.800.** El rango de salidas de repetidor de 2 m de la Región 1 excluía justo 145.800 MHz; ahora la coge (−600 kHz).
- **Repetidores: el instalador lee el KML de RepeaterBook.** El export **KML** (el del mapa) es el que trae coordenadas fuera de Norteamérica, así que la lista del DM-32 sale **ordenada por distancia** con los repetidores de tu zona primero. La entrada se calcula con el salto estándar de la Región 1 (2 m −600 kHz, 70 cm −1,6 MHz). También se admiten CSV, CHIRP, Anytone y JSON.
- **Satélites: el instalador filtra los operativos.** La opción «amateur» usa la base real de satélites (banda de 2 m / 70 cm), con nombres cortos tipo OSCAR (RS-44, SO-50, ISS…).

## Novedades de la 2.1.12

Correcciones de seguridad y estabilidad (comprobadas en el PC; sin probar aún en una radio).

- **Tono/CW autogenerado en FM sobre canal digital.** Una baliza de CW, el *fox*, el ARTS o el identificador/aviso del EAI (SOS) se generan en FM. En un canal DMR salían por el vocoder digital sin voz (nadie los oía). Ahora un tono o CW que el equipo se manda a sí mismo **transmite en FM aunque el canal sea digital**; la voz digital normal no cambia.
- **Micro silenciado en la baliza APRS de 1200 baudios.** Durante la baliza el micro iba abierto y colaba audio de la sala en la transmisión; ahora se silencia mientras dura la baliza.
- **Tema claro/oscuro automático al orto/ocaso.** El cambio a oscuro se reevaluaba por número de vueltas del bucle, no por tiempo, así que en pantallas cargadas se retrasaba minutos respecto al ocaso real. Ahora se comprueba por tiempo y cae a ≤20 s del orto/ocaso real.
- **GPS más estable bajo carga.** La UART del GPS solo tiene un FIFO de 16 bytes; un redibujado completo a 9600 baudios lo desbordaba y se perdían sentencias NMEA (fix a tirones). Ahora el FIFO se vacía a un anillo **durante** el redibujado, sin perder bytes. El módulo (ATGM336H-5N31) ya usa GPS+BeiDou de fábrica; la sensibilidad de verdad depende de la antena.

## Novedades de la 2.1.10

Corrección a partir del informe de campo de Mathias Maidana (ZP5DXS); gracias.

- **Llave recta externa / PTT del accesorio (CW).** En el conector Baofeng K1 la llave es la **línea PTT** del jack de accesorios: el PTT de un microauricular, o una llave cableada **PTT↔masa** en el conector K1 (un jack mono suelto de 3,5 mm une +V con PTT y no hace nada). Con **Ajustes > CW > External key = Straight** esa línea manipula en CW (lectura en bruto). Un microauricular que transmita en FM manipulará aquí en CW. **Tools > Radio check** muestra todos los canales del ADC (`0:n … 7:n`) como diagnóstico para cablear accesorios.

## Novedades de la 2.1.9

Correcciones a partir del informe de campo de Mathias Maidana (ZP5DXS) sobre la 2.1.8; gracias.

- **La llave recta externa (CW) vuelve a manipular.** Con *External key = Straight*, la llave en la línea PTT no hacía nada: se leía a través de la máscara de tráfico serie y cada cierre/apertura de CW parece un *break* de la UART, así que la máscara se la tragaba. Ahora se lee en bruto (el jack es una llave, no un cable serie) y manipula CW con normalidad.
- **Sin aviso «Mic TX» en CW.** El ayudante de nivel de micro de voz digital («Mic TX low / Raise Mic TX in Settings») saltaba por error en modo CW, que no tiene micro. Ahora solo corre en los modos de voz digital. La línea «TX Mid  N s» bajo el S-meter al manipular es solo el indicador normal de transmisión.

## Novedades de la 2.1.8

Correcciones a partir del informe de campo de Mathias Maidana (ZP5DXS) sobre la 2.1.6; gracias.

- **CW offset (batido cero).** Nuevo **Ajustes > CW > CW offset** (0 a ±300 Hz): desplaza el tono CW recibido para que coincida con tu pitch, y el decodificador Morse sigue ahora al pitch en vez de usar unas campanas fijas. Índice 0 = sin ajuste (las radios no cambian).
- **SSB offset.** El offset de portadora USB/LSB era fijo en ±1500 Hz; ahora **Ajustes > SSB offset** lo elige (1500/1200/1000/800/500/**0** Hz), aplicado a ambas bandas laterales. **0 Hz deja la portadora en el dial** (LSB con offset cero). Índice 0 = 1500 Hz, así que nada cambia salvo que lo ajustes.
- **Satélites desde un fichero TLE local.** Si el navegador o la red bloquean la descarga en vivo de CelesTrak, el instalador tiene ya un **selector de fichero**: descarga el .tle de celestrak.org y cárgalo en local. El error de CelesTrak apunta a esa vía.
- **Insignias de modo que no se recortan.** La insignia AVIATION pasa a **AIR** y MARITIME a **MARINE** en la barra superior.
- **El nivel de TX ya no se solapa con la línea CW.** Transmitiendo en CW, «TX High  N s» podía invadir «CW  A1A  NN WPM»: el WPM decodificado se oculta al transmitir y la línea de modo se recorta cuando fuese a solaparse.

## Novedades de la 2.1.7

- **CW: manipulador de memorias (memory keyer).** El antiguo Morse es ahora un keyer con **4 memorias en flash**; en modo CW, las teclas **1–4 envían** cada memoria al aire, **OK** edita la elegida (teclado T9, `*` inserta `{CALL}`) y `{CALL}/{LOC}/{VBAT}` se expanden como en la baliza. Se abre desde **Ajustes > CW > CW keyer** (ya no está en Herramientas). La baliza automática sigue, con su texto 6 = «Memory n».
- **CW: pitch y filtro ampliados.** Pitch **300–1000 Hz en pasos de 50** (antes 700/600/800) y filtro de audio de **6 anchos** (50/100/150/250/350/500 Hz, antes 225/100/500). Por defecto 700 Hz / 250 Hz.
- **CW: peso del manipulador (weight).** Relación raya/punto **2.5–4.5** (por defecto 3.0, el 3:1 habitual).
- **CW: zero‑beat (SPOT y ZIN).** Dos acciones asignables a tecla (Ajustes > Keys): **SPOT** suena un tono de referencia al pitch para batir cero de oído; **ZIN**, en modo CW sobre el VFO, mide el tono recibido y mueve el dial para dejarlo en el pitch.
- **CW: espaciado automático (ACS).** «CW auto space»: el manipulador retiene un carácter nuevo hasta completar el espacio de 3 puntos, limpiando el espaciado (los elementos en squeeze dentro de un carácter no se tocan).
- **Marina y aeronáutica abren directas al modo.** Las apps Marine CH y Air entran ya en su pantalla dedicada (canal/cabina) en vez de en la lista; la lista de frecuencias queda a un toque de **OK** dentro del modo (OK mantenido sigue abriendo Ajustes, Back sale con confirmación).
- **Repetidores:** la lista muestra solo **indicativo y distancia**; **OK sintoniza el repetidor en el VFO** (salida, offset de entrada y tono de acceso) para poder trabajarlo. Los repetidores digitales mantienen modo canal (conservan CC/TS/TG).

## Novedades de la 2.1.6

- **Modo aeronáutico (cabina):** en la app Air, frecuencia grande + S-meter nativo, **121.5 MHz de guardia en VFO B**, insignia AVIATION y Back para confirmar la salida. Solo RX por debajo de 136 MHz; VOR/ILS solo escucha (ident Morse 1020 Hz, sin CDI).
- **La FM broadcast ya no se autoapaga mientras suena** (el Auto apagado cuenta la FM como actividad).
- **Más del chip de FM RDA5807:** FM stereo (Auto/Stereo/Mono, mono automático en señal débil), realce de graves, sensibilidad del seek, y tráfico FM RDS (Off/Alert/Switch; Switch salta a la emisora de tráfico y vuelve).
- **Más del FD6818:** Soft mute (Off/Soft/Strong), lectura de SNR en el diagnóstico de señal, y scrambler de voz (inversión, FM/AM, apagado de serie).
- **Guía de nivel de micro en TX digital:** avisa si el micro recorta o va bajo, para dar al AMBE+2 el nivel correcto.

## Novedades de la 2.1.5

- **Arreglado el arrastre del tono en RX de CW:** en SSB/CW se apaga ahora el AFC del FD6818 (registro 0x73), que estaba quedándose activado del modo FM. El AFC perseguía la portadora y tiraba de la sintonía hacia el batido cero, así que el tono de CW recibido se deslizaba hasta perderse en los primeros caracteres y solo se re-centraba cada pocos segundos. Ahora queda fijo en el pitch. El TX ya iba bien; la SSB también mejora (BFO fijo).
- **Ajustes de CW en su propio grupo:** keyer, WPM, pala, cola, sidetone, práctica, filtro y pitch pasan a un grupo **CW** en Ajustes.
- **Llave vertical externa por PTT:** una llave conectada a la base del jack de 3,5 mm (PTT) a masa puntea en CW, con **Ajustes > CW > External key = Straight (PTT)** (apagado de serie).
- **Satélites, una sola pantalla + sin satélites de fábrica:** vistas unidas con la aguja apuntando al satélite; la app usa solo los TLE descargados y rellena frecuencias por número NORAD (el VFO ya no marca 0, el Doppler sintoniza). El instalador descarga los TLE en directo de CelesTrak al pulsar.
- **SK1 solo alterna el modo** (FM → analógico → digital → FM), sin entrar en canales memorizados.
- **PMR446 / FRS / GMRS por canal** con el plan estándar («PMR n» / «CH n»).
- **FM radio comercial silencia el DMR** (se detiene también el HR_C7000).
- **AM/SSB: navegación silenciosa** (sin ruido al girar el dial).
- **Weather como guardia de fondo:** fuera la app abrible; **Ajustes > Weather alert** vigila NOAA (1050 Hz + SAME) en segundo plano y abre la alerta sola; OK abre el editor de condado SAME.
- **Modo marítimo (walkie de mar):** canal grande + S-meter nativo, guardia CH 16 / DSC / EPIRB en VFO B, insignia MARITIME y Back para confirmar la salida; el socorro DSC/EPIRB abre su alerta.
- **Modo aeronáutico (cabina):** en la app Air, frecuencia grande + S-meter nativo, **121.5 MHz de guardia en VFO B**, insignia AVIATION y Back para confirmar la salida. Solo RX por debajo de 136 MHz; VOR/ILS solo escucha (ident Morse 1020 Hz, sin CDI).

## Novedades de la 2.1.4

- **Banda de 11m (CB) por canales:** al girar el dial en 11m en FM o AM, ahora salta **canal a canal (CB 1–40)** con las frecuencias exactas del plan internacional (CNAF UN-3: 10 kHz, con el salto 23/24/25), en vez del paso genérico que no cuadraba. La pantalla muestra «CB n», y el **canal 9 (27,065 MHz) sale como «EMERG»** por ser el canal de socorro nacional. En SSB/CW la banda sigue con sintonía libre. Solo RX (el DM-32 no transmite por debajo de 136 MHz).
- **Canales de embarcaciones en 27 MHz (CNAF UN-5):** añadidos 26,905 / 26,915 / 26,925 / 26,935 / 26,945 MHz, de seguridad y operaciones en pequeñas embarcaciones, justo debajo de CB1 en el dial (como «BOAT 1–5»). Solo RX.
- **Banda de 8m ampliada:** de 40,660–40,700 a **40,650–40,750 MHz**, la banda experimental de aficionado autorizada en España (URE/SETID, 100 W PEP, estaciones fijas). Solo RX en esta radio.

Contrastado con el CNAF (Orden TDF/732/2026) y la Orden IET/1311/2013: la emisión de aficionado ya quedaba correcta por región (2m 144–146 y 70cm 430–440 MHz en Región 1).

## Novedades de la 2.1.3

- **APRS · módem HF 300 bd seleccionable (solo recepción):** el receptor de 300 bd en HF (1600/1800 Hz, 200 Hz shift, Bell 103) ya existía pero estaba oculto. Ahora **«HF 300 bd»** es una opción de módem más (AFSK 1200 / FSK 4800 / Off / HF 300 bd), elegible desde el grupo APRS del menú Settings y desde el Setup de la app, y persistente. Al seleccionarlo, la app no fuerza FM/VHF: deja el VFO donde lo pongas (una banda HF en SSB) y decodifica. El DM-32 no transmite por debajo de 136 MHz, así que es solo RX.
- **APRS · los ajustes de la app ahora persisten:** cambiar Modem, frecuencia APRS, Path o APRS heard desde el Setup de la app se aplicaba pero se perdía al reiniciar (solo persistía al cambiarlo desde el menú Settings). Ahora ambas vías guardan igual. Mismo arreglo en el ajuste de frecuencia FSK 4800 del WX3in1.
- **Vigilancia dual · no enmascarar APRS con la voz (experimental):** con APRS en el lado B y voz en A, antes el dual watch no miraba a B mientras A tenía señal abierta, perdiendo tramas que empezaban durante la conversación. Ahora un lado B de APRS sigue recibiendo un vistazo cada ~1 s aunque A esté ocupado; una trama entrante se queda en B hasta terminar. Compromiso de un solo receptor: un pequeño corte en el audio de A.

Comprobada en el PC (pruebas de host y simulador).

## Novedades de la 2.1.2

- **Banda aérea · detector de baliza de socorro 121,5 MHz:** la app SAR ya hacía *homing* por intensidad de señal, pero una barra no distingue una ELT/EPIRB/PLB real de cualquier portadora AM. Ahora se decodifica el **tono barrido de socorro** (OACI Anexo 10 / UIT-R M.690: barrido descendente ~300–1600 Hz, 2–4 veces por segundo): la pantalla *HOMING 121.5* muestra **«! DISTRESS TONE !»** en rojo y suena una alarma de dos notas al confirmarlo. El decodificador de AM aérea corre en toda la banda 108–137 MHz. Validado contra una grabación real (confianza 100) y en `make test`.
- **Banda aérea · app AIR e ident VOR/ILS:** se recupera la app AIR con la rejilla de 8,33 kHz y se añade el **decodificador del ident Morse de 1020 Hz** de VOR/ILS en AM NAV (108–117,975 MHz).
- **Contactos:** lista completa de *talkgroups*, directorio de **DMR ID**, y desde cada contacto se puede **llamar o enviar mensaje**.
- **Marítimo:** el grupo de canales **INT/USA/CAN** se elige por GPS y, en su defecto, por la región.
- **FM broadcast:** la banda y el espaciado de canal se ajustan por **región** y por **país según el GPS** (casos especiales de Japón, Brasil y América).
- **Repetidores:** el **ancho de canal** se toma del plan de banda al elegir un repetidor; la lista muestra la **distancia en las unidades elegidas** (km); y **roaming de repetidores analógicos FM** por cercanía GPS.
- **APRS:** datos **QSY** en la baliza de posición (frecuencia/tono/*shift* del canal FM activo) para que otros salten a tu canal; y la **baliza manual** puede enviar la **última posición conocida** cuando el GPS está apagado.
- **Satélites:** el **seguimiento Doppler en segundo plano se detiene al LOS** (elevación < 0°), sin quedar nada corriendo al salir de la app.
- **Seguridad y emergencia:** **tono de 1750 Hz automático** al pulsar PTT en FM (apertura de repetidores europeos); **Lone worker** (temporizador de inactividad que lanza tu emergencia si no respondes); y **reversión de emergencia** (al arrancar cualquier emergencia, salta al canal de llamada de 2 m de tu región para pedir ayuda por voz mientras salen las balizas).

Comprobada en el PC (pruebas de host y simulador); el núcleo nuevo va con sus casos en `make test`.

## Novedades de la 2.1.1

- **D-STAR · más sensibilidad en señal débil:** D-STAR es GMSK binaria, pero cada símbolo se decidía con una sola muestra del discriminador, sin filtro adaptado. Se añade un filtro adaptado (integrate-and-dump) **solo sobre los 72 bits de voz** de cada trama; los 24 bits de datos lentos siguen con muestra única, así que GPS (D-PRS), D-RATS y la cabecera quedan exactos. Medido en el canal GMSK realista: a C/N 5 dB la voz pasa de 73/81/85 % a **75/85/88 %** con menos tramas de ruido coladas; a 30 dB igual (100 %).
- **YSF (C4FM) · más sensibilidad:** YSF es C4FM 4800 como P25, pero era el único modo de 4 niveles **sin** filtro adaptado. Se activa el mismo integrate-and-dump de P25: a C/N 3 dB 27 → **42 %**, a 5 dB 90 → **94 %**, a 6 dB 99 → **100 %**; los indicativos (FICH) también suben.
- P25, M17 y NXDN ya tenían su filtro adaptado (integrate-and-dump, RRC 0.5 y RRC): sin cambios. Lo demás, como en la 2.1.0. Comprobada en el PC (pruebas y simulador).

## Novedades de la 2.1.0

- **Identidad propia · EA7JRS:** la pantalla de arranque muestra el **logo de EA7JRS** (sustituye el emblema de WaveX) y la línea del modelo pasa a decir **«by EA7JRS»** (antes «DM-32»). WAVE-X+ sigue su propio camino, enfocado al radioaficionado con licencia.
- **Flash · base de talkgroups a memoria externa (~49 KB libres):** los 2273 nombres de talkgroup DMR dejan de compilarse en la flash de programa y se leen de la flash de datos (`FLASH_TGDB`), liberando ~49 KB para nuevas funciones. El instalador los escribe solos al conectar (comprobación de cabecera para no reescribir). Verificado contra los lectores del firmware (2277 comprobaciones, 0 discrepancias).
- **Interfaz reorganizada:** grupo de ajustes **C4FM** propio (DG-ID RX e YSF voice salen de «DMR & digital»); los campos personales (My DMR ID, NXDN ID/TG/RAN, MDC, privacidad, cifrar TX) y «Send alias» pasan a **Ajustes > User/ID**, y **Contactos** queda solo con los talkgroups; la app **Signals** sale de la rejilla a **Tools > Measure**; las tarjetas de estado vacío se ven más limpias (sin el cuadro de icono).
- **Instalador · bases de datos desde internet:** descarga de GitHub Pages las BDs ya listas para flash (DMR-ID, repetidores, satélites) y las escribe en flash externa, con filtro (país MCC / cercanía por geolocalización / tipo de satélite) y tope. Nunca toca el codeplug del CPS (flash baja), así que es compatible con programar canales con el Baofeng CPS oficial. *Pendiente de activar GitHub Pages y probar con cable.*
- Lo demás, como en la 2.0.14. Comprobada en el PC (pruebas y simulador).

## Novedades de la 2.0.14

- **Satélites · Doppler de RX más rápido (CW / SSB):** el seguimiento Doppler se recalculaba una vez por segundo, así que cerca del paso por el cenit el tono de CW/SSB se deslizaba y saltaba (el «desplazamiento progresivo en recepción»). Ahora, en pasadas de **CW, SSB o transpondedor lineal**, el Doppler se comprueba cada 100 ms en **ambas bandas**, y la radio solo se resintoniza cuando la deriva llega al paso de 50 Hz (≈6 veces/s cerca del TCA, mucho menos lejos): seguimiento suave, sin castigar al PLL y sin tocar el refresco de pantalla. *A verificar en radio.* (Reporte de Mathias, ZP5DXS — Asunción, Paraguay.)
- **Flash · sectores reorganizados y tarjeta QR/ICE persistente (Fase 1):** los sectores propios de WAVE-X+ pasan a un bloque dedicado y libre (`0xFF0000–0xFF4000`), dejando `0xFBC000/0xFBD000` alineados con WaveX 1.7 (contactos/waypoints) para futuros ports. Migración automática al primer arranque (lee lo viejo, comprobado por *magic*, y lo reescribe en el sitio nuevo: no pierdes ajustes ni inbox). Además se corrige una **colisión latente**: la tarjeta QR/ICE compartía sector con los ajustes del fork; ahora tiene el suyo y **persiste de verdad**. `ok_area` nunca toca el codeplug ni la calibración de fábrica. *A verificar en hardware que la zona `0xFF0000` es escribible en el DM-32 (si no, es reversible y sin corrupción).*
- Lo demás, como en la 2.0.13. Comprobada en el PC (pruebas y simulador).

## Novedades de la 2.0.13

Inspiradas en los manuales del Yaesu FT5D (C4FM / GM) y en su forma de operar como equipo de radio.

- **C4FM Voice Wide (VW), transmisión:** la radio ya recibía VW; ahora también **transmite en VW** (IMBE a tasa completa, usando el codificador de P25). Ajuste nuevo *Settings > DMR & digital > YSF voice: DN/VW*.
- **Chats (MESSAGES > Chats):** los textos DMR como **conversaciones**, una por persona (textos privados) o por grupo, más recientes primero; *bubbles* con estado (Sending / Sent / Not sent), «+ New message» (un número tecleado o el destino del canal) y textos rápidos con P1/P2. El Contactos actual no cambia.
- **Receptores preajustados (P.RCVR) desde la banda:** al estilo del FT5D, un toque de **SK2** (*Settings > SK2 key = Preset RX*) abre el selector **Weather / Marine VHF / Air band / PMR-FRS-GMRS** y sintoniza cada uno en la banda. **Weather, Air y PMR salen de la rejilla de inicio** (se operan desde la banda; siguen accesibles por Preset RX). Una tecla asignable **Preset RX** (SK1/SK2/P1/P2) cicla WX → Marina → Aire → PMR. La alerta WX de fondo (SAME) no cambia.
- **Mensajes estándar de radioafición** en el compositor de *Text* y *Chats* (P1/P2): OK, 73, QRZ?, QRL?, QSY, QRX, QRT, QRV, ON MY WAY, WAIT FOR ME, PICK ME UP, THANKS, URGENT, CALL ME, GOOD DX.
- Cerca del techo de la partición (~1,4 KB libres). Lo demás, como en la 2.0.12. Comprobada en el PC (pruebas y simulador), no en una radio.

## Novedades de la 2.0.12

- **APRS, lo que faltaba:**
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
- **Sonda del micrófono para una llave externa** (diagnóstico, solo lectura): en *Tools > Radio check*, la tecla `1` muestra la lectura del ADC del micrófono (canal 1), para ver qué nivel da una llave o paleta telegráfica enchufada al jack (reposo, punto, raya) antes de implementar la manipulación por el jack en modo CW.
- **Sonda del RTC del HR_C7000** (diagnóstico, solo lectura): en *Tools > Radio check*, la tecla `0` lee el RTC interno del SoC (I2C2, base `0x1408_0000`, dispositivo `0x70`, cristal de 32,768 kHz respaldado por la pila) y muestra la hora como aviso: «RTC HH:MM:SS day N» si contesta, o «RTC no answer st.. ab..» con el estado del controlador si no. No escribe ni reinicia nada: no puede perder la hora que mantiene la pila. Es el primer paso para usar el RTC; falta probar en la radio que el camino I2C2→RTC funciona antes de llevar la hora al arranque.
- **Fuera de Tools:** *GPS track* (el registro de ruta queda apagado y su fila sale de *Settings > GPS*), *Reference* (alfabeto fonético, códigos Q, bandas de 2 m y 70 cm, informes de señal, Weather radio, tonos habituales) y *Flashlight*. Donde SK2 o una tecla programable encendía la linterna, la opción pasa a «Off» y no hace nada. Libera 3,2 KB.
- Lo demás, como en la 2.0.10. Comprobada en el PC (pruebas y simulador), no en una radio.

## Novedades de la 2.0.10

- **GPS, según el módulo de la radio (ATGM336H-5N31):**
  - ***GPS systems*:** las opciones son ahora «As is», «GPS + BeiDou» y «GPS only». Antes ofrecía «GPS+BDS+GLO», pero este módulo no recibe GLONASS. Quien tuviera esa opción puesta queda en «GPS + BeiDou».
  - **Estado de la antena:** el módulo comprueba su antena y lo dice; sin posición, la app GPS muestra «Antenna open» o «Antenna short» en rojo en vez de «Searching».
  - **Reinicio:** en la app GPS, la tecla 0 pide al módulo un arranque en frío (olvida lo aprendido y busca de nuevo; tarda alrededor de un minuto). Para cuando no fija posición. Experimental.
- Lo demás, como en la 2.0.9. Comprobada en el PC (pruebas y simulador), no en una radio: las órdenes al módulo no se han visto funcionar en el aparato.

## Novedades de la 2.0.9

- **Corrección: sin límite de ancho en 70 cm.** La 2.0.7 y la 2.0.8 no dejaban emitir FM ancha (*Width: Wide*) en 432,500–433,600 y 434,000–435,000 («Band plan: FM wide (25 kHz): the plan says 12 kHz»). Ese límite venía de la tabla de 2020; el plan vigente de la IARU Región 1 (VHF Handbook 10.03, febrero de 2026) no pone límite de ancho en esos segmentos. Vuelve a emitirse en FM ancha y estrecha en 70 cm, como hasta la 2.0.6. En 2 m el límite de 12 kHz sigue, porque el Handbook sí lo da.
- Se quedan de la 2.0.7 el desplazamiento automático de −1,6 MHz en 434,600–434,9875 y los nombres de los segmentos.
- Lo demás, como en la 2.0.8. Comprobada en el PC (pruebas y simulador), no en una radio.

## Novedades de la 2.0.8

- **CW: lo pedido en la primera prueba en radio (ZP5DXS):**
  - **Tono lateral** (*Settings > Channel > CW sidetone*: Off, Low, Mid, High; viene en Off): el manipulador se oye en el altavoz mientras se emite, con la nota de *CW pitch* (600, 700 u 800 Hz) y flancos de 4 ms. El volumen general es el del mando.
  - **Práctica sin emitir** (*CW practice*): el PTT y las palas solo hacen sonar el tono; no sale portadora, en ninguna frecuencia.
  - **El primer elemento sale entero.** Arrancar el transmisor tarda, y ese tiempo se le quitaba al primer punto o raya. Con el manipulador electrónico el elemento empieza a contar cuando la portadora ya está arriba; con el PTT como vertical, la portadora se suelta ese mismo tiempo más tarde.
  - **Las dos palas a la vez.** La lectura de teclas daba una sola, así que apretar las dos (el «squeeze» de los modos yámbicos) se leía como una. Ahora se leen las dos: P1 + P2 o SK1 + SK2.
- **APRS, ficha de estación:** sin el símbolo (ya está en la lista) y más grande: todo el ancho de la pantalla y hasta la línea de teclas. El tipo de estación ya no se corta contra «2: packet».
- Lo demás, como en la 2.0.7. Comprobada en el PC (pruebas y simulador), no en una radio: que el altavoz suene mientras la radio emite, y que P1 y P2 se lean bien juntas (comparten columna del teclado), solo se sabrá en la radio.

## Novedades de la 2.0.7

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

## Novedades de la 2.0.6

- **RDS de la radio FM, según EN 50067:**
  - **Letras acentuadas.** El juego de caracteres de RDS (anexo E) pone á, é, í, ó, ú, ñ, ü, ç, ¿ y ¡ en códigos que se mostraban como espacios («ESPA A»). Ahora se ven en el nombre de la emisora, el radiotexto y el título / artista; las letras que la pantalla no dibuja salen sin acento.
  - **Frecuencias alternativas.** La lista solo se llenaba si la misma pareja llegaba en dos grupos seguidos, y una emisora con más de dos frecuencias las manda por turno: no había lista y el salto automático no actuaba. Ahora vale una pareja repetida entre las ocho últimas. Además, tras el código 250 viene una frecuencia de onda larga o media, que ya no se toma por una de FM.
  - **Tipo de programa 31 (Alarm):** aviso en rojo «RDS ALARM» cuando la emisora lo activa.
- Lo demás, como en la 2.0.5. Comprobada en el PC (pruebas y simulador), no en una radio.

## Novedades de la 2.0.5

- **Corrección: memorias de la radio FM.** Las 10 memorias de la app FM se guardaban en los mismos bytes que varias filas de Ajustes (de *Roger level* a *AIS alarm*: paso de SSB, KISS, NMEA...) y que el canal *Auto* de DSC: guardar una memoria podía cambiar esos ajustes, y al encender los ajustes pisaban las memorias. Ahora van en el registro propio del firmware. **Las memorias FM guardadas se pierden una vez** al actualizar (no eran fiables); los ajustes se conservan. Si alguno de esos ajustes quedó cambiado, revísalo una vez.
- **App DV: fila «DV modes».** Abre la misma lista de modos de voz digital que la tecla SK1 (DMR, D-STAR, C4FM, P25, NXDN 4800 / 9600, M17); desde un canal pasa al VFO en su frecuencia y pone el modo. Atrás vuelve a la app DV.
- **Numeración propia.** WAVE-X+ ya no indica una versión de WaveX: *About* muestra «Base: WaveX», y la pantalla de error, el registro y el modo hotspot dicen WAVE-X+ y su versión. El crédito a WaveX y sus avisos se conservan.
- **Marine CH, corregida y ampliada** (según la tabla de canales del Apéndice 18 de la UIT y las listas de un portátil marino actual):
  - Corregido: los canales 11, 12, 14, 87 y 88 son símplex (se escuchaban 4,6 MHz más arriba); en los canales dúplex se emite en la frecuencia de barco, no en la de costera; 75 y 76 a 1 W; el canal 70 es solo DSC (sin voz); 87 y 88 ya no se rotulan como AIS.
  - Grupos de canales **INT / USA / CAN** (tecla `0`; de serie USA en la Región 2 e INT en el resto), con los canales de cuatro cifras (1019, 2019...), los de solo recepción, M1 y M2 de las marinas británicas y WX 8 a 10.
  - **Tri-watch**: canal 16 y canal 9 por turno en el lado B (`*` elige la vigilancia).
  - **Favoritos** (tecla `5`, se guardan) y **escaneo de favoritos** con el 16 vigilado (tecla `9`; cualquier tecla lo para).
  - La emisión en banda marina sigue cerrada de serie (*TX range > Ham*).
- **Alertas NOAA / SAME:** un código propio acabado en 000 vale para todo el estado, el código 000000 enviado vale para cualquier zona, y un código de evento nuevo que la tabla no conoce se muestra por su tipo (Warning, Watch, Emergency, Statement) y suena igual. La tabla ya tenía los 53 códigos de evento que publica el NWS, con sus mismos nombres.
- **De WaveX 1.6 y 1.7:** sin cola de ruido al cerrarse el silenciador en FM; D-STAR corta al acabar la llamada y recibe señales con la polaridad invertida; voz digital (DMR, NXDN, C4FM) +12 dB con limitador; KISS no emite en canales de solo recepción, AM, SSB ni CW.
- Lo demás, sin cambios respecto a la 2.0.4. Comprobada en el PC (pruebas y simulador), no en una radio.

## Novedades de la 2.0.4

> Compilada y comprobada en el PC (pruebas y simulador). Nada de esta versión está probado aún en una radio; el nivel de ~0,5 W, el filtro de AM *Auto* y el DSP nuevo son experimentales.

- **AIR** (app nueva, solo escucha): banda aérea 108–137 MHz en AM con sus frecuencias comunes (121,500 emergencia, 123,100 SAR, 123,450 aire-aire, NAV, COM, ACARS, VDL2). `#` elige el paso (25 / 8,33 kHz; de serie 8,33 en la Región 1 salvo Canarias, y siempre 25 kHz en emergencia, SAR, NAV, ACARS y VDL2, según el Reglamento (UE) 2023/1771) y `*` el filtro de AM. Nunca se emite en esta banda.
- **PMR GMRS** (app nueva): canales de PMR446, FRS y GMRS (con sus pares de repetidor). La potencia se limita sola por servicio: ~0,5 W en PMR446 y FRS 8–14, 1 W en los canales marítimos 15 y 17, y 1 W / 5 W con `#` en el resto de marítimos. FRS y GMRS solo emiten en la Región 2.
- **Filtro de AM Auto** (*Settings > Channel > AM filter*): 3,0 kHz con paso de 25 kHz y 2,5 kHz con filtro de canal de 6,25 kHz con paso de 8,33 kHz.
- **DSP de recepción ampliado** (con *RX DSP* encendido): reducción de ruido espectral *NR2*, *CW filter* (225 / 100 / 500 Hz) y *CW pitch* (700 / 600 / 800 Hz), *DSP AGC* para AM, SSB y CW, *Blanker* de impulsos y voz de 300–2500 Hz en AM a 8,33 kHz.
- **APRS a 1200 recibe mejor**: filtro de fase lineal tras los correladores. CD de pruebas de WA8LMF, pistas 1–4: 980, 940, 100 y 99 tramas (antes 976, 935, 100 y 100), y bastantes más tramas con señal débil.
- **Busy lock** de tres niveles (*Off / Carrier / Own code*): en DMR, *Own code* solo bloquea una llamada con el código de color del canal (ETSI TS 102 361-1, 5.2.1.6).
- **Scope**: marca verde en cada canal de la zona que cae en la ventana, con su nombre bajo el marcador, y línea «SQ» con el nivel aproximado del silenciador.
- **Tools** en cinco grupos (`#` / `*` saltan de grupo) y pantalla nueva **DSP now** con lo que el receptor hace en este momento.
- **TX range > Wide** empieza en 137 MHz (136–137 MHz es banda aeronáutica).

### De la 2.0.3

- **Arreglo de la pila:** la 2.0.2 dejaba menos pila de la necesaria (riesgo de cuelgues al transmitir en digital). La cascada del *Scope* y la página del buscapersonas ocupan ahora 4,3 KB menos de RAM, y la integración continua falla si la pila no cabe.
- **Pantalla de apps:** orden alfabético de serie (*Settings > Display & sound > App order*: A-Z o Classic). **COMPASS** (brújula y GO TO) y **WIRES-X** tienen icono propio; SCAN y CLOCK salen de la pantalla.
- **Pantalla principal:** `#` alterna VFO y MR (canales memorizados); mantenida inicia el escaneo, y `#`, *Back* o el PTT lo paran. La línea del nombre indica **VFO-A / VFO-B**, el desplazamiento (`+` / `-`) y el subtono (T, TSQ, SQL, DCS).

Notas completas: [`docs/RELEASE_NOTES.md`](docs/RELEASE_NOTES.md).

---

## Características principales y modos de operación

### 1. Voz analógica, Banda Aérea 8,33 kHz y filtros FM optimizados
- **FM analógica (TX + RX):**
  - **Wide (25 kHz):** registro RF/FI `0x43 = 0x4028` (filtro RF 3,75 kHz, canal 25 kHz) para audio limpio sin recortes con desviación completa (±5 kHz).
  - **Narrow (12,5 kHz):** registro RF/FI `0x43 = 0x2048` (sección B) / `0x3008` (sección A) para mayor rechazo de canal adyacente; opción extra **FM narrower** (`6,25 kHz`, `0x2058 / 0x2018`).
  - 50 tonos CTCSS, DCS normal/invertido, tono 1750 Hz, DTMF, MDC1200, buscador de tonos/códigos y DSP analógico en punto fijo.
- **Banda Aérea AM (`108.000 – 137.000 MHz`, solo RX):**
  - Conmutación automática a AM en toda la banda aeronáutica civil (`108–136.975 MHz`).
  - **Salto exacto de `8.33k`** (`25000 / 3 Hz`: `.000`, `.008333`, `.016667`, `.025`…) en sintonía manual y escaneo VFO con **0 Hz de deriva acumulada**.
- **SSB (solo RX) y CW / Morse (TX + RX):** USB/LSB con pasos finos (`10 Hz / 100 Hz / 1 kHz`) y filtros ajustables (*SSB filter*, *AM filter*); CW A1A con nota lateral de 700 Hz, conformado coseno alzado de 5 ms, *semi break-in* de 0,8 s y decodificador Morse.

### 2. Modos digitales de voz (TX + RX)
- **DMR Tier II:** 2 slots TDMA, Color Code 0–15, *roaming* (*Keep TG*), llamadas de grupo/privadas, LRRP GPS, Hotspot MMDVM y mensajería SMS ampliada (**Standard**, **ETSI**, **Motorola M-SMS**, **Baofeng D-SMS** y **Hytera/Baofeng H-SMS**).
- **D-STAR:** GMSK 4800 bit/s (AMBE), Viterbi blando, D-PRS, GPS-A/NMEA, D-RATS 115200 8N1 y reflectores.
- **YSF / C4FM:** modos DN / VW, metadatos GPS/indicativo y salas/reflectores **WIRES-X**.
- **M17:** 4FSK 4800 sym/s con **Codec 2 3200** en enteros, Viterbi blando, Chase en LICH y GNSS en LSF.
- **P25 Phase 1:** C4FM 4800 sym/s (IMBE), NAC, talkgroups, seguidor *trunking* y reflectores P25.
- **NXDN 48 / 96:** 6,25 kHz (4800 bit/s) y 12,5 kHz (9600 bit/s), RAN y talkgroups.

### 3. APRS, datos e imagen
- **APRS VHF / UHF (TX + RX):** **AFSK 1200 bd** (2 m) y **FSK 4800 bd G3RUH** (70 cm, interoperable con **APRS-LoRa-Plus**). Soporte **AX.25**, **FX.25** (FEC) e **IL2P**, SmartBeacon, ACK, digipeater, **KISS TNC** y salida `$GPWPL`.
- **SSTV (TX + RX)** con VIS automático y **SSDV (RX)** FSK con Reed-Solomon.

### 4. Tarjeta de Contacto QR (`MECARD:`) y Tarjeta ICE de Emergencia
- **Motor QR reutilizable (`src/qr.c`):** ISO/IEC 18004 Versiones 1–6 (modo byte, ECC-L, hasta 134 bytes), evaluación de las 8 máscaras estándar, escala entera con zona tranquila ≥ 2 módulos y **0 B de RAM estática** (`qr_t` en pila).
- **Contact QR (`MECARD:`):** comparte nombre, indicativo (`saved.call`), teléfono, correo y QTH con escapado estándar de caracteres reservados y priorización inteligente dentro de los 134 bytes.
- **ICE Card (*In Case of Emergency*):** vista legible de alto contraste por defecto (Contacto, Teléfono, Grupo sanguíneo, Nota médica, Titular), alternancia a QR escaneable con `OK` y modo **solo lectura con teclado bloqueado (`ICE on lock`)**.
- **Almacenamiento aislado:** sector SPI flash dedicado `FLASH_CARD` (`0xFBC000u`, 4 KB) con magia `WXC1` y verificación **CRC-32**, sin alterar `saved_t`.

### 5. Emergencia, marítimo, paging y vigilancia silenciosa (VFO B)
- **Canales marinos ITU (`Marine CH`):** 57 canales VHF (`CH 01–28`, `60–88`, solo RX).
- **DSC Marino Canal 70 (`156.525 MHz`), Cospas-Sarsat 406 MHz (`406.031 MHz`), POCSAG/FLEX/DAPNET y AIS/SART:** recepción dedicada y **Dual Watch silencioso en VFO B** que alerta únicamente ante tramas válidas decodificadas.

### 6. Interfaz multiidioma (7 idiomas), temas solares y navegación
- **7 idiomas seleccionables en caliente (`Settings > Display & sound > Language`):** **English**, **Español**, **Català**, **Português**, **Français**, **Italiano** y **Deutsch** (`src/lang.c`, persistencia en `XP_LANG` / `LPS6`).
- **Renderizado UTF-8 Latin-1 (`src/gfx.c`):** decodificador UTF-8 con compositor procedural de tildes y diacríticos (`á é í ó ú à è ò â ê ô ã õ ñ ç ü ä ö ß ·`) sobre las fuentes existentes, con opción de compilación ASCII puro (`-DWAVEX_ASCII_ONLY`).
- **Temas de alto contraste y cambio solar automático:** modos **Auto** y **APRS+ auto** sincronizados con la elevación solar GPS (`Auto: Day / Night`), tema **Outdoor** y temas nocturnos tácticos.
- **Navegación GPS, Satélites y puerto K1 (`115200 8N1`):** brújula COG, waypoints *GO TO*, satélites VFO A/B, MMDVM Hotspot, KISS TNC, CAT (Hamlib 2014), NMEA out/in y D-RATS.

---

## Cumplimiento normativo y política de frecuencias

El hardware anfitrión **Baofeng DM-32UV** cuenta con las certificaciones oficiales **CE RED 2014/53/EU (Certificado BACL n.º B2507035)** y **FCC ID `2AJGM-DM32UV`**. WAVE-X+ implementa bloqueos de transmisión por software alineados con los planes de banda **IARU Región 1, 2 y 3**:
- **Bloqueos permanentes:** `406.0–406.1 MHz` (socorro Cospas-Sarsat), banda aérea AM (`108–137 MHz`), el canal LSD marino 70 (`156.525 MHz`) y los de AIS (`161.975` y `162.025 MHz`).
- **TX por región IARU (de serie, *TX range > Ham*):** R1 `144–146 / 430–440 MHz`, R2 `144–148 / 420–450 MHz`, R3 `144–148 / 430–440 MHz`. VHF marina y PMR446: solo recepción.
- **Límites de potencia por servicio** (por frecuencia, aunque se pida más): marina 5 W (1 W en los canales 15 y 17, o con `#` en *Marine CH*), PMR446 ~0,5 W, FRS 1 W (~0,5 W en 8-14), GMRS 5 W en 1-7, ~0,5 W en 8-14 y High en 15-22 y repetidores. El nivel de ~0,5 W es una estimación aún sin medir con vatímetro. GMRS y FRS solo emiten en la Región 2 (América); en España esas frecuencias están reservadas a protección pública (CNAF 2026, nota UN-31) y quedan en solo recepción.
- **TX range > Wide** (*Settings > Zones & region*, apagado de serie): el PTT emite en `137–174` y `420–470 MHz`, el margen del equipo salvo 136–137 MHz, que es banda aeronáutica. Lo que la radio emite por sí sola (APRS, baliza CW, señal de emergencia, SSTV) sigue solo en bandas de aficionado. **Emitir fuera de las bandas de aficionado exige la licencia o autorización correspondiente y es responsabilidad de quien lo activa; el DM-32UV no está homologado como equipo marino ni PMR446.**

La documentación oficial de certificación y los planes de banda se encuentran en [`docs/compliance/`](docs/compliance/).

---

## Documentación técnica (Español / English)

| Documento | Español | English |
|---|---|---|
| **Manual de usuario** | [MANUAL_USUARIO.md](docs/es/MANUAL_USUARIO.md) | [USER_MANUAL.md](docs/en/USER_MANUAL.md) |
| **Guía de APRS** | [GUIA_APRS.md](docs/es/GUIA_APRS.md) | [APRS_GUIDE.md](docs/en/APRS_GUIDE.md) |
| **Funciones en detalle** | [FUNCIONES.md](docs/es/FUNCIONES.md) | [FUNCTIONS.md](docs/en/FUNCTIONS.md) |
| **Especificaciones** | [ESPECIFICACIONES.md](docs/es/ESPECIFICACIONES.md) | [SPECIFICATIONS.md](docs/en/SPECIFICATIONS.md) |
| **Pruebas de emisión con grabaciones I/Q (2026-12-26)** | [PRUEBAS_IQ_2026-12-26.md](docs/es/PRUEBAS_IQ_2026-12-26.md) | [IQ_TESTS_2026-12-26.md](docs/en/IQ_TESTS_2026-12-26.md) |
| **Sensibilidad frente a otros firmwares** (estimación y método) | [SENSIBILIDAD.md](docs/es/SENSIBILIDAD.md) | [SENSITIVITY.md](docs/en/SENSITIVITY.md) |
| **Estudio para liberar flash y RAM** | [ESTUDIO_MEMORIA.md](docs/es/ESTUDIO_MEMORIA.md) | [MEMORY_STUDY.md](docs/en/MEMORY_STUDY.md) |
| **Notas de la versión** | [RELEASE_NOTES.md](docs/RELEASE_NOTES.md) | [RELEASE_NOTES.md](docs/RELEASE_NOTES.md) |
| **Tabla TX/RX de Frecuencias y Modos DM-32UV** | [Markdown](docs/es/TABLA_TXRX_MODOS_DM32.md) · [PDF](docs/es/tabla_txrx_modos_dm32_es.pdf) | [Markdown](docs/en/TXRX_FREQUENCIES_MODES_DM32.md) · [PDF](docs/en/txrx_frequencies_modes_dm32_en.pdf) |
| **Interoperabilidad WAVE-X+ ↔ APRS-LoRa-Plus** | [Markdown](docs/es/INTEROPERABILIDAD_APRS_LORA_PLUS.md) · [PDF](docs/es/interoperabilidad_wavex_aprsloraplus_es.pdf) | [Markdown](docs/en/INTEROPERABILITY_APRS_LORA_PLUS.md) · [PDF](docs/en/interoperability_wavex_aprsloraplus_en.pdf) |
| **Tarjeta QR / ICE, Banda Aérea 8,33 kHz e Idiomas** | [Markdown](docs/es/TARJETA_QR_ICE_E_IDIOMAS.md) | [Markdown](docs/en/QR_ICE_CARD_AND_LANGUAGES.md) |
| **Verificación de Firma Digital (Ed25519 + Sigstore)** | [Markdown](docs/es/VERIFICACION_FIRMA_DIGITAL.md) | [Markdown](docs/en/DIGITAL_SIGNATURE_VERIFICATION.md) |
| **Normativa, Certificaciones CE/FCC y Planes IARU** | [Carpeta `docs/compliance/`](docs/compliance/) | [`docs/compliance/` folder](docs/compliance/) |

---

## Compilación y pruebas locales

```bash
# Ejecutar la suite completa de pruebas en PC (incluye qr_test, card_test y lang_test)
make test

# Fuzzing: lo que llega del aire y del cable (APRS, AX.25/FX.25/IL2P, AIS, DSC, SAME, SSDV, NMEA...), dañado a
# propósito y bajo los sanitizadores de direcciones y de comportamiento indefinido (tests/fuzz_rx.c); y la flash dañada
# (ajustes, canales, bases de datos) con toda la interfaz recorrida encima (tests/fuzz_flash.py); y los modos digitales
# (M17, NXDN, YSF, D-STAR, P25) con tramas dañadas y el cable del modo hotspot (tests/fuzz_dig.c)
make fuzz

# Construir el toolchain csky-elf (Debian/Ubuntu: apt; Fedora: dnf — ver la cabecera del script)
bash tools/build-csky-toolchain.sh

# Compilar firmware para DM-32UV (requiere toolchain csky-elf)
make TC="$HOME/tc/csky-elf/bin/csky-elf-"

# Generar el instalador web offline autocontenido
python3 tools/make_flasher.py "WAVE-X+ 2.0.14"
```

---

## Contribuciones

Las contribuciones son bienvenidas. Gracias a quienes han aportado:

- **Vincent Larkin** — compilación del toolchain en Fedora / GCC 15+ y parada en el primer paso que falla ([#87](https://github.com/EA7JRS/wavexplus/pull/87)).

---

## Copyright y licencia

**WAVE-X+ · Copyright (C) 2026 Manuel - EA7JRS.**

WAVE-X+ se basa en [WaveX DM-32](https://github.com/uv32-wavex/wavex-dm32), de sus autores, y conserva sus avisos. El código de terceros (Codec 2, vocoders MBE / IMBE, símbolos APRS y otros) mantiene el copyright y la licencia de sus autores, indicados en cada archivo.

Distribuido bajo licencia **GNU General Public License v3.0 o posterior (`GPL-3.0-or-later`)**; ver [`LICENSE`](LICENSE). Se entrega sin garantía de ningún tipo.

Si te resulta útil, puedes apoyar el proyecto: [![Donar con PayPal](https://img.shields.io/badge/Donar-PayPal-00457C?logo=paypal)](https://paypal.me/ea7jrs)
