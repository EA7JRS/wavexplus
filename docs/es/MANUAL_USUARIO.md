# WAVE-X+ 2.1.51 para la Baofeng DM-32: manual de usuario

*Firmware WAVE-X+ 2.1.35 (derivado de WaveX). Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[English](../en/USER_MANUAL.md) · [Especificaciones](ESPECIFICACIONES.md) · [Funciones](FUNCIONES.md) · [Guía de APRS](GUIA_APRS.md) · [Índice](../README.md)

> **Antes de empezar.** Haz una copia de seguridad de la radio mientras aún tiene el firmware de Baofeng ([página de copia](https://wavexradio.com/dm32/backup)). La DM-32 siempre puede volver al firmware original. Para emitir necesitas la licencia correspondiente. Usas este firmware bajo tu responsabilidad. La mayoría de las funciones de APRS+ están probadas en el PC pero **aún no en una radio**.

Los menús de la radio están en inglés; en este manual se citan tal cual aparecen en pantalla (*Settings*, *Tools*, *Back*...).

## Índice

1. [Instalación](#1-instalación)
2. [Teclas y pantalla principal](#2-teclas-y-pantalla-principal)
3. [Las apps](#3-las-apps)
4. [Ajustes](#4-ajustes)
5. [APRS](#5-aprs)
6. [Grupo, EAI y alertas](#6-grupo-eai-y-alertas)
7. [GPS, brújula y GO TO](#7-gps-brújula-y-go-to)
8. [Satélites](#8-satélites)
9. [Satélites con el ordenador o con la caja del APRS LoRa+ Rotor (CAT)](#9-satélites-con-el-ordenador-o-con-la-caja-del-aprs-lora-rotor-cat)
10. [Packet, Winlink y D-RATS](#10-packet-winlink-y-d-rats)
11. [Voz digital y reflectores](#11-voz-digital-y-reflectores)
12. [Radiobalizas de 406 MHz](#12-radiobalizas-de-406-mhz)
13. [LSD (DSC) marina](#13-lsd-dsc-marina)
14. [Meteorología](#14-meteorología)
15. [SSTV e imágenes SSDV](#15-sstv-e-imágenes-ssdv)
16. [Herramientas](#16-herramientas)
17. [Límites de emisión](#17-límites-de-emisión)
18. [Solución de problemas](#18-solución-de-problemas)

---

## 1. Instalación

1. Abre el instalador web https://ea7jrs.github.io/wavexplus/ en Chrome o Edge (tienen Web Serial), o descarga `wavexplus-dm32-2.0.12-installer.html` de las [Releases](https://github.com/EA7JRS/wavexplus/releases).
2. Conecta el cable de programación a la radio y al ordenador.
3. Sigue la página. El modo de actualización propio de la radio nunca se escribe, así que siempre se puede volver a poner el firmware de Baofeng.
4. Con la radio ya en WAVE-X+, pulsa una vez **Connect to WAVE-X+** en la misma página (*Settings > Scan & more > Cable* = *PC link*): la página carga en la radio los nombres de los grupos DMR y los **símbolos APRS**, que van en la memoria de datos de la radio y no en el firmware. Solo lo hace si faltan o son de otra versión.

Al encender, la radio muestra la antena y las ondas de WaveX sobre el nombre **WAVE-X+**, *Radio · APRS+ · Data network* y *DM-32*. Una imagen propia puesta desde la página del PC ocupa su lugar.

<img src="../img/boot.png" width="200" alt="Pantalla de arranque: el logo de WAVE-X+">

## 2. Teclas y pantalla principal

| Tecla | Pulsación | Mantener |
|---|---|---|
| PTT | hablar | – |
| SK1 | de canal a VFO FM → **Analógico**: una lista (AM, SSB, CW) → **DV**: una lista de los modos digitales (DMR, D-STAR, C4FM, P25, NXDN 4800, NXDN 9600, M17; el último elegido resaltado; OK o su cifra), y vuelta a los canales | en el VFO: vuelve a los canales |
| SK2 | radio FM comercial (RDS: nombre, tipo de programa, TP/TA, artista - título, hora, AF) | lo que se elija en *Settings > Keys* |
| OK | las apps | – |
| Back | borra una cifra | 1,5 s: bloquea / desbloquea el teclado |
| Up / Down, mando | canal siguiente o un paso del VFO | – |
| P1 / P2 | silenciador menos / más | lo que se elija en *Settings > Keys* |
| 0-9 | número de canal o frecuencia | – |
| `*` | intercambia los lados A y B | 0,8 s: monitor |
| `#` | barrido sí / no | – |

<img src="../img/home.png" width="200" alt="Pantalla principal">

La **barra de estado** de arriba muestra la hora, el GPS (verde con posición), un **sobre** mientras haya un mensaje APRS, un texto o un aviso sin leer, las **barras de señal** con los colores del S-metro (grises cuando un tono o código silencia la señal; barras rojas según la potencia al emitir) y la **batería** en color: verde desde el 50 %, amarillo 30-50 %, naranja 15-30 %, rojo por debajo.

### Lados A y B, doble escucha

La **A** o **B** roja de la pantalla principal es el lado que está en el receptor. `*` cambia de lado. **Cada lado es una radio completa**: su canal o frecuencia del VFO, y del VFO el modo (también CW), el silenciador, el paso, el ancho, el desplazamiento y el ARS, los tonos CTCSS / DCS, el código de color, la ranura y el grupo de DMR, y la potencia. Un ajuste cambiado en un lado se queda en ese lado. La segunda tarjeta muestra el otro lado: su frecuencia, canal y nombre, su modo y lo que escucha (tono o código; código de color, ranura y grupo en DMR).

La **doble escucha** (app *DUAL*, `OK`) escucha también el otro lado. Mientras el lado en uso está en silencio, la radio echa un vistazo breve al otro lado: cada 0,3 s, o cada segundo si el lado en uso es digital, para que su decodificador no pierda la sincronía.

- **Cuando se oye el otro lado**, la radio pasa a él por completo. Usa su propio decodificador, tono o código y silenciador, y su nombre sale arriba en naranja («B: …»). La segunda tarjeta muestra entonces el lado al que volverá.
- **Los modos mezclados funcionan.** Un lado puede estar en FM y el otro en DMR, o cualquier otra combinación. Un lado digital tiene 1,5 s para mostrar una llamada; una portadora sin llamada (la portadora en reposo de un repetidor) se deja 5 s sin mirar.
- ***Dual hold*** (*Settings > Scan & more*): cuánto se queda en el otro lado después de que se calle: *3 s* (de entrada), *5 s*, *10 s*, *Short* (como WaveX: al momento) o *1 s*.
- ***Dual TX*** (*Settings > Scan & more*): el PTT emite en *Side A* (el lado en uso, de entrada) o en el lado oído (*Heard*) mientras esté en el receptor.
- **Cualquier tecla** pulsada mientras el otro lado está en el receptor devuelve primero el lado en uso y actúa en él.

En la app *DUAL*, `Up` / `Down` eligen el canal (o el paso del VFO) del otro lado y `P1` / `P2` su zona. La doble escucha sigue encendida tras apagar la radio.

**Los canales se mantienen.**
- Un grupo elegido en *Contacts*, o tecleado en la app *Call*, estando en un canal DMR se llama **en ese canal** hasta que se elija otro. Antes, la radio pasaba al VFO.
- *Recent calls* elige el canal de la zona en uso con esa frecuencia antes que el VFO. Su lista muestra la hora, el nombre y la frecuencia, y `*` muestra una llamada completa: indicativo y nombre (de la base de IDs), ID DMR, fecha y hora, frecuencia, duración y nivel; `#` devuelve la llamada, `OK` va allí.
- Quien llamó por DMR sigue en la tarjeta de la pantalla principal 5 s después de la llamada («Last: …»), aunque haya sido corta.
- Tu mensaje APRS entregado o no: un aviso en pantalla («Delivered to …» / «Not delivered: …») y un sonido (dos notas subiendo, o una grave), salvo con *Msg window* en *Off* o en silencio.
- Al salir de SSTV, la radio vuelve al canal o VFO en el que estaba.

## 3. Las apps

OK en la pantalla principal. `1`-`9` abren un icono, `0` pasa de página, *Back* vuelve. La fila de abajo: CALL, TEXT, RADIO (inicio) y SETUP (ajustes).

<img src="../img/apps.png" width="200" alt="Apps, página 1"> <img src="../img/air.png" width="200" alt="AIR"> <img src="../img/pmr_gmrs.png" width="200" alt="PMR GMRS">

| Página | Apps |
|---|---|
| 1 | AIR, ALLSTAR (AllStarLink), APRS, BANDS, CHANNELS, COMPASS, CONTACTS, DUAL, DV (P25 trunking, Reflectors, DMR check, DV modes) |
| 2 | FM, GPS, HUNT, IMAGES (SSTV, SSDV), MARINE (LSD, radiobalizas, AIS), MESSAGES, RECENT, REPEAT, SAT |
| 3 | TOOLS, WIRES-X, ZONES |

Orden alfabético de serie; *Settings > Display & sound > App order > Classic* vuelve al orden anterior. SCAN y CLOCK ya no están en esta pantalla (el escaneo: tecla `#` en la pantalla principal). Tampoco PAGER (está en MESSAGES), SIGNALS (*Tools > Measure*), WEATHER ni PMR GMRS. La app SCOPE, el analizador de banda, se quitó para liberar memoria; *HUNT* sigue buscando las señales más fuertes.

**Pantalla principal.** `#` alterna VFO y MR (canales memorizados); mantenida 0,8 s inicia el escaneo de lo que esté en pantalla, y `#`, *Back* o el PTT lo paran. **OK** abre las aplicaciones; mantenida abre *Settings*. En modo CW el PTT no manipula: lo hacen las teclas de paleta (2.0.12). `*` alterna VFO-A y VFO-B (la línea del nombre dice cuál). A la derecha del nombre: el desplazamiento de repetidor (`+` / `-`) y el subtono en uso (T, TSQ, SQL, DCS).

**AIR (banda aérea, solo escucha).** Lista de las partes de la banda aérea de VHF (108–137 MHz, AM) y de sus frecuencias comunes: 121,500 emergencia, 123,100 SAR, 123,450 aire-aire, NAV (VOR / ILS), COM, ACARS y VDL2. `#` elige el paso (25 u 8,33 kHz): de serie 8,33 kHz en la Región 1 y 25 kHz en las demás y en Canarias (recuadro 27–30° N, 13–19° O), y siempre 25 kHz en emergencia, SAR, NAV, ACARS y VDL2 (Reglamento (UE) 2023/1771, art. 3 septies; el pie dice «25k fix»). `*` elige el filtro de AM (1,7 / 2,5 / 3,0 kHz o *Auto*; es el ajuste *AM filter*, y *Auto* pone 3,0 kHz con paso de 25 kHz y 2,5 kHz con el filtro de canal de 6,25 kHz con paso de 8,33 kHz; experimental, sin medir en la radio) y *OK* sintoniza el VFO en AM; las frecuencias de cada aeropuerto se buscan desde ahí con el paso. La radio no emite nunca en esta banda, tampoco con *TX range > Wide* (que empieza en 137 MHz).

**Nombres de canal, uso y 243 MHz en AIR** (desde la 2.1.50).
- **Nombre de canal**: con paso de 8,33 kHz la torre y las cartas dan el nombre del canal, no la frecuencia. AIR muestra el nombre: 132,010 (frecuencia real 132,00833), 132,015 (132,01667); la portadora de 132,000 se llama 132,000 con paso de 25 kHz y 132,005 con paso de 8,33.
- **Teclear un nombre**: en la pantalla principal, `132010` sintoniza 132,00833; `132005`, 132,000 en 8,33; `132015`, 132,01667. En modo aviación el paso sigue al nombre (uno de 25 kHz, como 132,000 o 132,025, pone el paso y el filtro de 25 kHz). Lo que no es nombre de canal (132,020) se sintoniza tal cual.
- **Uso de la frecuencia**: la cabecera dice para qué es lo sintonizado, según el Anexo 10 de la OACI: *Emergency* (121,5), *Emergency guard band* (121,4–121,6), *Aerodrome surface* (121,6–121,9917), *SAR auxiliary* (123,1), *Air to air* (123,45), *National voice*, *ATC voice*, *ACARS data*, *Data link (VDL)* (136,9–136,975), *ILS localizer* (décimas impares de 108–111,975) o *VOR*.
- **243,000 MHz** (*Military guard*, al final de la lista): la frecuencia militar de emergencia, también de radiobalizas, en AM de UHF. La banda militar aérea de 225–400 MHz sigue en modo aviación, con 121,5 vigilada en el lado B. Solo escucha.

**VOR e ILS (en AIR, 108–118 MHz).** Pulsa OK, elige *NAV VOR/ILS* y sintoniza la frecuencia. La tarjeta muestra el Morse recibido y, al oír el ident dos veces (tres si son dos letras), lo pone en grande como *ident confirmed*. Una estación lo repite cada pocos segundos, así que cuenta con hasta un minuto. Se borra al cambiar de frecuencia o tras 60 s sin oírlo. **La guardia de 121.500 se detiene mientras estás en 108–118 MHz** y vuelve al salir. Es solo escucha: no da rumbo y no sirve para navegar.

**VOR cercanos.** <img src="../img/vor_near.png" width="200" alt="Near VOR"> <img src="../img/vor_ident.png" width="200" alt="VOR identificado">

1. En el PC, abre el instalador de VOR desde el configurador web (*Databases from the internet > Open the VOR installer*), en Chrome o Edge.
2. *Download from OurAirports*, elige los países y, si quieres, tu posición y una distancia en km. Caben 1152; si hay más, entran los más cercanos.
3. En la radio, *Settings > Cable port > PC link*; en la página, *Send to radio*. *Remove from radio* la quita.
4. *AIR > OK > Near VOR*: los 100 más cercanos, con distancia y rumbo verdadero desde tu GPS hasta la estación. OK sintoniza.

Al confirmarse el ident, la tarjeta pone el nombre, la distancia y el rumbo. «not in the list» quiere decir que ese ident en esa frecuencia no está en tu lista. El rumbo es hacia la estación, calculado con el GPS: no es el radial del VOR. Los datos pueden tener errores.

**Balizas IBP (NCDXF / IARU).** Sintoniza 18.110, 21.150, 24.930 o 28.200 MHz (la radio no baja a 14.100). Con la hora del GPS, la tarjeta de abajo dice qué baliza de las 18 está emitiendo: indicativo y locator, distancia y rumbo, los segundos que le quedan y cuál viene después. Cada baliza emite 10 s por banda: su indicativo en CW y cuatro rayas de 100 W, 10 W, 1 W y 100 mW; las que oigas dicen cómo está la propagación. Sin hora del GPS dice *No GPS time*.

**PMR GMRS (canales de PMR446, FRS y GMRS).** Tres listas: PMR446 (16 canales), FRS (22) y GMRS (22 y sus 8 pares de repetidor, +5 MHz). `#` cambia de servicio; *OK* sintoniza el VFO con su ancho, paso de 12,5 kHz y límite de potencia. Cada fila muestra la frecuencia, la potencia máxima y el ancho (N estrecho, W ancho). En *BANDS* también están GMRS y FRS.

**Límites de potencia por servicio.** La radio los aplica según la frecuencia, también en los canales memorizados y aunque se pida más potencia:

| Servicio | Límite de la radio |
|---|---|
| Marina, canales 15, 17, 75 y 76 | 1 W (y los que su grupo de canales marca a 1 W: 13, 67, 77... al elegirlos en *Marine CH*) |
| Marina, resto | 5 W, o 1 W con `#` en *Marine CH* |
| PMR446 | ~0,5 W |
| FRS 1-7 y 15-22 | 1 W |
| FRS y GMRS 8-14 | ~0,5 W |
| GMRS 1-7 | 5 W |
| GMRS 15-22 y repetidores | High |

El nivel de **~0,5 W es una estimación sin medir** (el 78 % de la excitación de 1 W, deducido de los puntos de 1 W y 5 W de la calibración); en pantalla lleva `~`. Hasta comprobarlo con un vatímetro puede quedar por encima o por debajo de 0,5 W. Emitir en estos servicios exige *TX range > Wide* y cumplir las normas de cada uno; el DM-32UV no está homologado para PMR446, FRS, GMRS ni el servicio marítimo (PMR446 y FRS exigen además antena fija). **GMRS y FRS solo emiten con la radio en la Región 2 (América)**; en el resto, y si la región no se conoce, son solo de recepción aunque *TX range* esté en Wide: en España 462-467,5 MHz está reservado a protección pública y socorro en catástrofes (CNAF 2026, nota UN-31). Sintonizadas a mano con el VFO, las frecuencias de 462 / 467 MHz se tratan como FRS (1 W).

## 4. Ajustes

OK y luego SETUP (el engranaje). Up/Down eligen fila, OK/P2 el valor siguiente, P1 el anterior, *Back* sale.

| Grupo | Filas (las de APRS+ en **negrita**) |
|---|---|
| Channel | Mode, Squelch, Step, **SSB step** (10 Hz / 100 Hz / 1 kHz), Width, Offset, **ARS**, TX power, **High power** (Full / 5 W; empieza en 5 W), TX limit (en un canal DMR, 3 min como mucho: es el tope de la norma de DMR), **Busy lock** (Off / Carrier / Own code: en DMR solo bloquea una llamada con el código de color del canal, en FM solo el silenciador abierto; ETSI TS 102 361-1, 5.2.1.6) |
| FM | CTCSS, DCS (recepción y emisión por separado), Roger, **Mic TX**, VOX, MDC ID, **DTMF lead-in** |
| DMR & digital | Color code, Timeslot, Talkgroup, Trunking, **Roaming** (Off / On / Keep TG), **Roam below**, **Roam after**, Talk tone, **Mic TX** (digital), **RX AGC**, **RX gain**, Decoders, Call freq, **Share GPS**, **Text format** (Standard / ETSI / Motorola), Send alias, **DG-ID RX** |
| **APRS** | **Toda la configuración de APRS**: abre la lista *APRS setup* (módem, frecuencias, ruta, baliza, símbolo, avisos, emergencia, grupo, KISS...; cada fila, en la [guía de APRS](GUIA_APRS.md)). *Back* guarda y vuelve a *Settings*. La radio no cambia de frecuencia al entrar |
| Display & sound | Theme (**APRS+ auto, light, dark, amber, red, green, blue**), Brightness, Backlight, When idle, **LED** (All), Clock, Time zone, Start-up sound, End beep, **Beep level** (*Mid* de entrada, *Low*, *High*: los pitidos del altavoz; el mando de volumen sigue mandando sobre el altavoz), Pager mode, Page alert, **Msg window** **App order** (A-Z de serie, o Classic: el orden anterior; SCAN y CLOCK ya no salen en la pantalla de apps: Scan sigue en las teclas). |
| Lock & power | Auto lock, Power-on PIN, Auto off, Sleep timer, Battery saver, Watchdog, PTT latch, Battery trim |
| Scan & more | Resume, Scan, Priority ch., **Dual hold**, **Dual TX**, Scan at start, Weather alert, GPS track, Pass alarm, Wide receive, Freq trim, GPS, Text alerts, **Cable**, **KISS on** (APRS / Channel), **NMEA talker** (As sent / GP), **NMEA waypoints** (Off / GPWPL / Kenwood), **AIS alarm** (Off / CPA 0,5, 1, 2 mn) |
| Keys | SK1 key, SK2 key, SK1 hold, SK2 hold, P1 hold, P2 hold (entre sus acciones, **APRS beacon**: envía una baliza ya) |
| Zones & region | WaveX zone, Old zones, Time zone, **Region** (Auto, IARU R1/R2/R3), **TX range** (Ham: solo las bandas de aficionado de tu región; Wide: PTT en 137-174 y 420-470 MHz, solo donde tu licencia lo permita; nunca en el canal DSC marino ni en los de AIS; lo que la radio emite por sí sola sigue en bandas de aficionado). Los ajustes de APRS están todos en la app APRS (`9`: setup) |
| About | versión, CPU, DSP/FPU |

## 5. APRS

<img src="../img/aprs_list.png" width="200" alt="Lista APRS"> <img src="../img/aprs_card.png" width="200" alt="Ficha de una estación"> <img src="../img/aprs_map.png" width="200" alt="Mapa APRS"> <img src="../img/aprs_packet.png" width="200" alt="Último paquete">

**Todo lo de las balizas y cada fila de *APRS setup* está en la [guía de APRS](GUIA_APRS.md).** Lo mínimo:

1. App APRS > `*`: tu indicativo; P1 / P2 cambian el SSID.
2. *Settings > APRS* (la lista *APRS setup*): **Modem** en *AFSK 1200* y **AFSK 1200** en la frecuencia de tu país (144.800 en Europa, 144.390 en Norteamérica).
3. **Beacon**: viene en *Off*; pon *Smart* o un ritmo fijo.
4. Para enviar una a mano: **P2** en la lista, o una tecla con **APRS beacon** en *Settings > Keys* desde la pantalla principal.
5. **Ancho**: APRS emite y escucha con el *Settings > Width* del VFO (desde la 2.1.29). En la Región 1 de la IARU, 144.800 es un canal de 12,5 kHz: deja *Width* en estrecho (baliza con 1,65–2,0 kHz de desviación de pico, medido); en ancho sale con ~2,85 kHz.

**En la lista**

| Tecla | Hace |
|---|---|
| OK | la ficha de la estación |
| `*` | tu indicativo |
| `#` | modo de baliza |
| P2 | enviar una baliza ya |
| 1 | mensajes |
| 2 | *My beacon*: si sale tu baliza, por qué no, y quién la repitió |
| 3 | filtro: todas, en movimiento, meteorológicas, digipetidores, objetos, barcos AIS |
| 4 | orden: reciente, cercana, emergencias y AIS primero |
| 5 | la página del grupo |
| 9 | *Setup* |
| 0 | el mapa |

**En la ficha de una estación**: `2` su **último paquete**: la trama tal como llegó, lo que dice (tipo, símbolo, significado del SSID, radio) y cómo llegó (quién la envió, cada digipetidor que la repitió y el alias que usó, a quién se la oíste; se guardan las 6 últimas estaciones); OK mensaje; `0` **QSY** (lleva el VFO a la frecuencia que anuncia la estación, con desplazamiento y tonos); `#` GO TO; `*` añadir al grupo / quitar; Up/Down la estación siguiente.

**Baliza y lista (2.0.12).** En la lista APRS, `#` pasa por los modos de baliza: Off, 30 s, 1, 2, 3, 5, 10, 15, 20, 30 y 60 min, After TX y Smart. En la ficha de una estación, `2` muestra su último paquete y `9` la quita de la lista. La ficha de una estación meteorológica da también la racha («G») y la lluvia de la última hora.

**Mensajes**: las cifras escriben (como en un móvil), `#` borra, `*` a quién, Up/Down las estaciones que admiten mensajes, P1/P2 textos rápidos, OK envía. Los mensajes para ti se confirman; los tuyos se repiten a los 30 s, 1, 2 y 5 min hasta que llega la confirmación (y se espera 15 min más por una tardía). A un grupo (ALL, QST, CQ, BLNn...) sale una vez, sin número ni confirmación; los mensajes de grupo y boletines oídos (BLN, NWS, SKY, ALL, QST, CQ) se muestran y nunca se confirman. Una estación -12 (baliza de un solo sentido) no se ofrece para mensajes.

**Emergencia**: *Setup > Emergency*, OK dos veces: balizas Mic-E Emergency cada minuto; OK las detiene.

**La lista va por la última oída**: una estación oída otra vez sube arriba, así que la primera fila es siempre la más reciente. La fila en la que estás (y la ficha que tengas abierta) siguen en su estación aunque la lista se mueva. Con la app APRS cerrada, una estación oída muestra una **tarjeta en el centro de la pantalla**, bajo la frecuencia: su símbolo y tipo, indicativo, distancia y dirección, velocidad, rumbo y altitud (o el tiempo, si es una estación meteorológica), cómo llegó (directa o por qué digipetidor) y su texto. **OK** abre la ficha de la estación, **Back** la cierra y cualquier otra tecla la cierra y hace su función.

![Tarjeta de estación oída](../img/aprs_heard.png)

 *Settings > APRS* > **Heard**: *All* (de serie: cada una, la misma como mucho una vez por minuto), *New stations* (solo las nuevas) u *Off*. No sale encima de otro aviso, de una alerta ni mientras transmites.

**FSK 4800 con los trackers APRS LoRa+** (UHF, 420–450 MHz). *Settings > APRS* > **Modem**: *AFSK 1200* (el APRS de siempre, con cualquier emisora), *FSK 4800* u *Off* (módem APRS apagado: no se oye ni se envía nada de APRS). FSK 4800 es FSK de dos tonos a 4800 bit/s, desviación de 1,2 kHz, con el mismo aleatorizador y NRZI que G3RUH 9600, así que es lo que envía y oye un tracker APRS LoRa+ con su perfil FSK en **4,8 kbps, desviación 1,2 kHz, filtrado BT 0,5** en la misma frecuencia. Su frecuencia es la fila **FSK 4800** de debajo (la pide la primera vez que lo eliges), según el plan de bandas de 70 cm de la IARU de tu región: **432,500 MHz** en las regiones 1 y 3 (la frecuencia APRS de la región 1 en su segmento de todos los modos, como los iGates APRS LoRa+), 433,025 MHz en la región 2 (su segmento de datos); se guarda. Deja el FSK fuera de 433,775, el canal de APRS LoRa. La app APRS baliza y envía sus mensajes ahí; para oír, pon el VFO o un canal FM en esa frecuencia (la lista dice «Listening on 432.500 FSK»). El FEC de APRS setup vale (AX.25, FX.25, IL2P). Las emisoras comerciales (Yaesu, Kenwood) no oyen este modo: para ellas, AFSK 1200. La radio no puede enviar 9600 bit/s.

**Símbolos**: los dibujos APRS estándar, el juego de aprs.fi de Heikki Hannikainen OH7LZB (github.com/hessu/aprs-symbols) que usan la mayoría de programas y mapas APRS, las dos tablas y los caracteres superpuestos dibujados sobre el símbolo; los nombres, de su índice de símbolos APRS. Los tres logotipos de marcas del juego (Apple, Windows, Kenwood) se quedan fuera: la radio muestra su código sobre un disco gris. Los dibujos van en la memoria de datos de la radio: los escribe el instalador web al conectar (apartado 1). Una radio que aún no los tiene muestra las listas y el mapa sin símbolo y lo avisa al abrir APRS (*Symbols missing: web installer*); todo lo demás funciona igual.

**Como el menú APRS del Yaesu FT5DE** (*Settings > APRS*):
- **My position**: *GPS*, *Typed* o una memoria *P1-P10*; **Positions** las guarda (OK teclea la latitud y luego la longitud en grados, 3653000 = 36,53000, `#` N/S o E/O; `#` en la lista guarda ahí la posición del GPS, `*` usa esa, `0` la borra). Con una posición tecleada las balizas salen sin GPS y las distancias se calculan desde ella.
- **Ambiguity** (Off, 1-4 cifras en blanco: 36°31,8' queda 36°31,' con 1, 36°3 ,' con 3) y **Speed/course** (On / Off) en la baliza. El formato comprimido sale normal con ambigüedad.
- **Notice kinds**, **Sound kinds** y **List kinds**: el aviso de estación oída, un sonido corto y lo que se guarda en la lista, por tipo de paquete (Mic-E, posición, meteo, objeto, ítem, estado, otros; y en el sonido: mensajes, mensajes de grupo, boletines, ACK/REJ, tu baliza, tu mensaje).
- **SB custom**: velocidad baja y alta, ritmo lento y rápido, ángulo, pendiente y tiempo de giro del perfil *Custom*.
- **Own paths**: hasta 4 rutas tecleadas (`WIDE1-1,WIDE2-2`, hasta 8 digipetidores), elegidas en **Path** como *Own 1-4*.
- **Status sent** (#1-#5) y **Status 2-5**: cinco textos de estado, se envía uno. **Std messages**: 8 textos que `P1` / `P2` ponen en el mensaje que escribes. **Msg groups**: G1-G5 (se muestra un mensaje dirigido a uno de ellos: ALL, CQ, QST o tu propio grupo, p. ej. REMER; se envía una vez, sin número) y B1-B3 (boletines que empiezan así: BLN, NWS, SKY).
- **Units** (métricas, náuticas, imperiales) y **Coordinates** (DD.ddddd, DD MM.mmm, DD MM SS), las mismas que en la pantalla GPS.

## 6. Grupo, EAI y alertas

**Grupo**: en la ficha de una estación, `*` la añade (hasta cinco). La página del grupo (`5` en la lista) muestra a cada miembro IN u OUT de alcance con distancia, rumbo y antigüedad. OK ficha, `#` radar, `*` ping a uno (contestan `pong, 73!`), `0` ping a todos, P1/P2 un texto rápido a todos los que están en alcance.

**EAI**: un miembro del grupo puede iniciar tu emergencia con un mensaje `EAI <código>`. Mientras dura, la radio emite pitidos o abre el micrófono en el canal y envía balizas APRS. **Hombre caído** la inicia tras unos minutos sin pulsar ninguna tecla.

**Ventana de alerta**: una emergencia oída (emergencia APRS, radiobaliza de 406 MHz, socorro LSD o llamada LSD a tu MMSI) se abre sobre cualquier pantalla.

<img src="../img/alert.png" width="200" alt="Alerta de emergencia APRS">

OK: GO TO. `*`: la ficha. *Back*: cerrar. Suena cada 10 s durante un minuto; la misma, una vez cerrada, calla 10 minutos.

## 7. GPS, brújula y GO TO

<img src="../img/gps.png" width="200" alt="GPS"> <img src="../img/compass.png" width="200" alt="Brújula">

App GPS: posición, latitud, longitud, locator, altitud, velocidad, rumbo y satélites por sistema. La **brújula** es una app aparte, **COMPASS**, en la pantalla de apps. Rumbo arriba (`#`: norte arriba, `0`: verdadero / magnético). Con un destino (GO TO desde una ficha APRS, un waypoint, una radiobaliza o una llamada LSD) la flecha lo señala, con distancia, demora, cuánto girar y el tiempo que falta. La radio no tiene magnetómetro: parado, el rumbo es el de tu último movimiento.

**Cuánto fiarse.** Por debajo de 10 km/h el rumbo que da el propio módulo GPS baila 20 grados y más, así que andando el rumbo se toma de los últimos 15 m o más recorridos, y se suaviza; desde 10 km/h es el rumbo del GPS. La fila Heading de la brújula dice cuál: *GPS course, +-5* (verde), *slow, +-15*, o *last movement* (parado); la pantalla GPS marca el lento con `~`. La esquina muestra **ERR**: el error probable de la posición en metros (pies), HDOP x 5 m. Parado, las posiciones se promedian (hasta 10 minutos): la pantalla GPS muestra esa posición, ERR baja (a un tercio tras unas 90; «avg» en verde), y un waypoint guardado «aquí» y tu baliza APRS la usan. Al moverte 50 m el promedio vuelve a empezar. Una posición que salta más de lo que permite tu velocidad (un rebote en edificios, un fallo) se descarta; tres seguidas se aceptan, porque te has movido de verdad.

**El módulo GPS (experimental).** Ajustes > Scan & more > *GPS systems*: As is (como viene), GPS + BeiDou, o GPS only (el módulo, un ATGM336H-5N31, no tiene GLONASS). En la app GPS, la tecla 0 reinicia el módulo (arranque en frío), y sale «Antenna open» o «Antenna short» cuando el módulo lo dice. *GPS motion*: As is, Walk (a pie), Car (coche), Sea (mar) (el modelo de movimiento del módulo, cuánto suaviza). Se envía al módulo (un ATGM336H, órdenes CASIC `$PCAS04` / `$PCAS11`) cuando empieza a hablar tras encenderlo. «As is» no envía nada. La línea del GPS de la DM-32 solo se leía: si la patilla de recepción del módulo no está conectada, esto no hace nada y no cambia nada más. Dinos si notas diferencia.

### 7.1 A un plotter, un navegador GPS o un programa de mapas (NMEA out)

1. *Settings > Scan & more > **Cable = NMEA out***. En el plotter o el programa: NMEA 0183 por el puerto serie a **115200** baudios (pon el puerto del plotter a esa velocidad, o usa un conversor).
2. ***NMEA talker***: *GP* si el programa solo lee `$GPRMC` / `$GPGGA`; si no, *As sent*.
3. ***NMEA waypoints***: *GPWPL* (cualquier plotter), *Kenwood* (`$PKWDWPL`, con símbolo, velocidad, rumbo y altitud: navegadores Garmin y programas que leen radios APRS de Kenwood) u *Off*.

Lo que recibe el plotter además de tu posición:

| Muestra | Desde |
|---|---|
| Estaciones y objetos APRS como waypoints, con su indicativo | la lista de la app APRS (incluidos barcos LSD y estaciones DMR / D-STAR / C4FM) |
| Radiobalizas de 406 MHz como waypoints `406xxxxxx` | decodificador de fondo; la alerta abre la tarjeta de la baliza (no las autopruebas) |
| Llamadas LSD (`$CDDSC`), como desde una VHF marina | decodificador de fondo del canal 70; la llamada abre su tarjeta |
| El destino de GO TO (`$GPRMB`): distancia, demora, velocidad de aproximación | GO TO desde una ficha, un waypoint, una radiobaliza o una llamada LSD |

Los waypoints salen cuando se oye una estación con una posición nueva, y todos otra vez cada 5 minutos. Una línea estropeada por el módulo GPS no se reenvía.

### 7.2 AIS de un receptor en el cable

La radio no puede recibir AIS por el aire, pero lee lo que un **receptor AIS** manda por el cable (sentencias `!AIVDM`): un dAISy, el transpondedor APRS LoRa+ MAPRS, o la salida AIS de un plotter a través de un ordenador, una Raspberry Pi o un multiplexor NMEA.

1. *Settings > Scan & more > **Cable = NMEA out*** (el mismo cable recibe el AIS y da la salida NMEA).
2. La salida NMEA del receptor a **115200** baudios en el cable.
3. *Settings > Scan & more > **AIS alarm***: *Off*, o la distancia mínima de paso que dispara la alarma de abordaje (CPA 0,5, 1 o 2 mn en menos de 20 minutos).

<img src="../img/ais_collision.png" width="200" alt="Riesgo de abordaje AIS"> <img src="../img/ais_alert.png" width="200" alt="AIS-SART activo"> <img src="../img/ais_card.png" width="200" alt="Ficha de un barco">

- Los barcos aparecen en la **lista y el mapa de APRS** por su MMSI, con su nombre (cuando llega su mensaje estático), velocidad y rumbo; GO TO apunta la brújula hacia ellos. Se quedan los 8 más cercanos.
- Un **AIS-SART, MOB o EPIRB-AIS** activo abre la ventana de alerta en rojo.
- **AIS COLLISION RISK** (naranja): un barco cuyo punto de máxima aproximación queda por debajo de tu *AIS alarm* en menos de 20 minutos, con tu rumbo y velocidad del GPS y los suyos. Necesita posición GPS.

## 8. Satélites

<img src="../img/sat.png" width="200" alt="Satélites"> <img src="../img/sat_pass.png" width="200" alt="Un pase"> <img src="../img/sat_sky.png" width="200" alt="Cielo">

Carga las órbitas desde la [página de satélites](https://wavexradio.com/dm32/satellites) de WaveX. La app SAT lista los satélites por su próximo pase.

1. OK sobre un satélite: el pase (azimut, elevación, distancia, velocidad radial, RX y TX con Doppler, AOS, elevación máxima).
2. Up/Down: la página del **cielo** y la de **apuntado** (la esfera de APRS LoRa+).
3. **OK: sintoniza la radio**. La bajada y la subida se corrigen cada una por su lado.
4. `*` / `#`: ajuste de ±5 kHz si el satélite o la radio están desviados. `0`: el tono de 74,4 Hz que activa el SO-50.

*Settings > Scan & more > **Pass alarm***: aviso 5 o 10 minutos antes.

## 9. Satélites con el ordenador o con la caja del APRS LoRa+ Rotor (CAT)

Un programa o la caja del APRS LoRa+ Rotor pueden sintonizar la radio con **split** (recibe por el VFO A y emite por el VFO B), **CTCSS** y **modo**, y corregir el Doppler cada uno o dos segundos.

**Por el cable (CAT del Kenwood TS-2000)**

1. *Settings > Scan & more > **Cable = CAT***.
2. En el programa: radio **Kenwood TS-2000** (modelo 2014 de hamlib), 115200 baudios, 8N1, sin control de flujo.
   - Caja del APRS LoRa+ Rotor: *Radio (CAT)* > protocolo **Kenwood / Elecraft**, 115200 baudios. En la caja con Raspberry Pi: modelo 2014 de Hamlib.
   - Otros programas (a través de `rigctld -m 2014 -r /dev/ttyUSB0 -s 115200`, o directamente al puerto) funcionan si usan **split**: bajada en el VFO A, subida como frecuencia de split (`FB` / `I`) y split activado (`FR0;FT1;` / `S 1 VFOB`).
3. Elige el satélite en el programa o en la caja: manda la bajada al VFO A, la subida al VFO B, el split, el modo y el tono de subida.

> **Gpredict.** Su tipo *Duplex TRX* conmuta entre el VFO A y el B (`V`) en vez de usar split, como en las radios con dos receptores; con un solo receptor la DM-32 se quedaría escuchando la subida. Su tipo *Simplex TRX* cambia la frecuencia mientras se emite, y la DM-32 solo la aplica al soltar el PTT. Ninguno de los dos se ha probado: usa un programa que trabaje con split, o la caja del rotor.

**Por la red (rigctld dentro de la radio)**

1. *Settings > Scan & more > **Cable = Network***; el ordenador (o la Raspberry Pi) levanta PPP por el cable: la radio queda en **10.73.0.1**.
2. En el programa: **NET rigctl** de hamlib (modelo 2) en `10.73.0.1:4532`. En la caja del rotor: protocolo **rigctl**, equipo 10.73.0.1, puerto 4532.

**Qué funciona**

| Función | Kenwood | rigctl |
|---|---|---|
| Frecuencia de bajada | `FA` | `F` |
| Frecuencia de subida | `FB` | `I` |
| Split | `FR0;FT1;` | `S 1 VFOB` |
| Modo | `MD4` FM, `MD2` USB, `MD5` AM | `M FM`, `M USB`, `M AM` |
| CTCSS de subida | `TN01;TO1;` (01 = 67,0 Hz) | `C 670`, `U TONE 1` |
| Silenciador por tono | `CN..;CT1;` | `U TSQL 1` |
| PTT | `TX;` / `RX;` | `T 1` / `T 0` |

Notas: la BLU solo se recibe en USB (LSB se rechaza). Los límites de emisión de la radio también se aplican al PTT del ordenador. Un cambio de frecuencia que llega mientras se emite se aplica al soltar el PTT. La frecuencia se guarda 20 s después del último cambio, para no escribir la flash en cada paso de Doppler.

> La DM-32 no gobierna un rotor: es la caja del rotor la que gobierna la radio.

## 10. Packet, Winlink y D-RATS

**KISS TNC (programas de APRS)**: *Settings > Scan & more > **Cable = KISS TNC***, *KISS on* = **APRS**. En el programa: KISS por el puerto serie, 115200. Puerto KISS 0 según el *Setup* de APRS, 1 AX.25, 2 FX.25, 3 IL2P.

**Winlink (Pat, Winlink Express)**

1. Sintoniza un canal FM o el VFO en la frecuencia de la pasarela RMS de packet.
2. *Settings > Scan & more > **Cable = KISS TNC*** y ***KISS on = Channel***.
3. En Pat o Winlink Express: Packet, KISS TNC por el puerto serie, 115200, 1200 baudios. Usa el puerto KISS 0/1 (AX.25) o 2 (FX.25): las pasarelas RMS no leen IL2P.
4. Conecta con la pasarela. Las tramas salen cuando el canal está libre, con el TXDELAY, P y SlotTime del programa.

**D-RATS**

1. Sintoniza un canal D-STAR.
2. *Settings > Scan & more > **Cable = D-RATS***.
3. En D-RATS: el puerto serie de la radio, 115200, como una radio ICOM. Los datos abren la emisión solos cuando el canal está libre y la cierran 0,6 s después del último byte. Unos 700 bit/s netos: chat, formularios, correos cortos, archivos pequeños.

## 11. Voz digital y reflectores

- **Roaming DMR**: *Settings > DMR & digital > Roaming* = On o **Keep TG** (tu grupo y slot te siguen). *Roam below* / *Roam after* deciden cuándo cambiar. SK2 (si se asigna) o una tecla: *Roam now*.
- **Textos DMR**: *Settings > DMR & digital > **Text format***: Standard, ETSI o **Motorola** (TMS, para radios MOTOTRBO y BrandMeister).
- **C4FM**: *DG-ID RX* filtra por DG-ID (*All* = 00). **Cada canal YSF puede tener su propio DG-ID** (*Edit channel > DG-ID*, 01-99; el campo TG / ID de la web): al elegir el canal se transmite con él, como el grupo de conversación de un canal DMR. Un DG-ID escrito en *Tools > Reflectors > YSF* manda en ese canal hasta que cambies de canal; un canal sin él (*Radio's*) envía el de Reflectors, o el oído. Las órdenes WIRES-X y DTMF salen con DG-ID 00 en un canal con DG-ID propio, porque DGIdGateway (YSFClients) tiene YSFGateway en el 00. La pantalla Reflectors muestra el DG-ID que se envía y «(channel)» cuando es el del canal.
- **Share GPS**: tu posición en las llamadas DMR (GPS Info), en las emisiones D-STAR (D-PRS), en las M17 (GNSS en la LSF) y en las C4FM (en el canal de datos DN, como la envía un Yaesu: un FT5D, FTM-400 o WIRES-X ve dónde estás). La posición de quien habla en C4FM sale en la pantalla principal (distancia y dirección), y en la brújula `5` sigue al último que habló con posición (C4FM, D-STAR, DMR, M17), como la navegación en tiempo real del FT5DE.
- **Frecuencia APRS**: *Settings > APRS > AFSK 1200*: las predefinidas, o **Custom** para teclear cualquier frecuencia de 2 m en kHz (144630 = 144,630 MHz, como en la India); la fila la muestra.
- **Audio**: las tramas perdidas se rellenan con la última buena, cada vez más baja (DMR, M17, P25, NXDN, C4FM, D-STAR); la voz se filtra de 250 Hz a 3,5 kHz y se lleva a un nivel parejo; tras un corte en una llamada la radio espera un poco más antes de sonar (*Radio check* muestra *gaps* y el margen aprendido).
- **P25 fase 2 (TDMA)**: con *DV > P25 trunking* activo, una llamada concedida en un canal de dos slots se sigue como las de fase 1: la radio va a su portadora y a su slot, y la pantalla muestra el grupo y quién llama. La voz sale por el códec de Baofeng (el de DMR); sin él instalado la llamada no se sigue y la pantalla dice *Phase 2: can't follow*. Solo recepción y sin claves: una llamada cifrada no se oye. Comprobado con una señal modelada en el PC; aún no con una red real.
- **MESSAGES** (icono de sobre, con un círculo rojo con los nuevos): ***Inbox*** (todo lo recibido como texto, lo más nuevo arriba: mensajes y boletines APRS, páginas POCSAG y FLEX, textos DMR, textos WaveX, mensajes de texto de D-STAR y M17; OK lo lee con su fecha y hora, # lo abre en su app; se guardan los 16 últimos, también al apagar, leídos o no), *APRS messages*, *Pager RX* (POCSAG y FLEX, solo escucha), *Text* (textos DMR y WaveX) y *Chats* (los textos DMR como conversaciones, una por persona o grupo de conversación: burbujas con *Sending* / *Sent* / *Not sent*, *+ New message* para elegir destino tecleando el número; se guardan en RAM). *Back* vuelve a MESSAGES.
- **Tipos de mensajería** (resumen). **Texto**: APRS (mensajes con confirmación y reintentos, boletines BLN, mensajes de grupo G1-G5 enviados una vez sin confirmar, 8 textos estándar, EAI de emergencia, escucha D-PRS); DMR TMS (privados y de grupo, como conversaciones en *Chats*, en formato Standard, ETSI o Motorola TMS, más radio check, call alert y petición de llamada privada); textos WaveX (FSK 450 bit/s con radios WaveX UV-32 / AR-5RM). **Imagen**: SSDV y SSTV (enviar con `#` y recibir; ver §15). **Posición**: DMR GPS y balizas APRS. **Buscapersonas (solo recepción)**: POCSAG y FLEX. En **M17** solo se muestra el texto META de la llamada recibida (no compone textos).
- **Ventana de mensajes y llamadas perdidas**: un texto DMR abre una ventana sobre cualquier pantalla y la enciende. Muestra quién lo manda (indicativo de la base de IDs, y el ID) y el texto, y se queda hasta pulsar una tecla: **OK** lo lee en *Inbox*, **#** devuelve la llamada (app *Call*), **Back** la cierra. Una **llamada privada DMR a tu ID** abre una ventana «PRIVATE CALL». Si no hablas en los 30 s siguientes a que termine, pasa a **MISSED CALL**: queda en *Inbox* con su hora (tipo «Call»), con la cuenta de llamadas perdidas, y # devuelve la llamada. *Settings > Display & sound > **Msg window***: *DMR, calls* (de entrada), *All* (todo lo que entra en *Inbox*: APRS, buscapersonas, WaveX, D-STAR, M17), *Off*, o cualquiera de las dos primeras en silencio (*silent*, sin aviso sonoro). El sobre de la barra de estado y el círculo rojo de MESSAGES siguen hasta leer los mensajes.
- En SSB (USB/LSB; **SK2** recorre DSB/USB/LSB), *Settings > **SSB offset*** fija el desplazamiento de portadora (1500/1200/1000/800/500/0 Hz; **0 Hz** deja la portadora en el dial). **Recepción analógica** (experimental): *Settings > Channel > **SSB filter*** y ***AM filter*** (1,7 kHz como antes, 2,5 o 3,0 kHz: voz más llena), *Settings > FM > **FM narrow*** (6,25 kHz para canales apretados o débiles) y ***RX DSP***: *Off* (como antes), *Clean* (filtro de voz y nivel parejo; en CW un filtro estrecho de 700 Hz), *+ Notch* (fuera silbidos fijos), *+ NR* (menos soplido), *Notch+NR*. Con RX DSP el audio llega unos 80 ms más tarde.
- **Más DSP** (con *RX DSP* encendido; experimental, medido solo con señales generadas en el PC): *RX DSP > **+ NR2*** y ***Notch+NR2***, reducción de ruido espectral (cada frecuencia baja según lo que sobresale del ruido estimado en ella; en la prueba, ruido solo 15 dB abajo y una voz simulada 6 dB más limpia; retrasa el audio 32 ms y toma una nota fija por ruido); *Settings > CW > **CW filter*** (50, 100, 150, 250, 350 o 500 Hz; por defecto 250) y ***CW pitch*** (300 a 1000 Hz en pasos de 50, por defecto 700; cambia también el desplazamiento de recepción en CW); *Settings > FM > **DSP AGC*** (en AM, SSB y CW iguala estaciones débiles y fuertes, de x0,25 a x16) y ***Blanker*** (quita chasquidos e impulsos de encendido de hasta 1,5 ms). En AM con paso de 8,33 kHz el filtro de voz pasa a 300–2500 Hz. El ajuste *RX AGC* ya existente sigue actuando después.
- **Posiciones M17**: una radio M17 que envía su GNSS (OpenRTX) aparece en la lista APRS como oída por M17, con su mensaje de texto como comentario.

<img src="../img/reflectors.png" width="200" alt="Reflectores">

***DV > Reflectors*** en un canal digital:

| Modo | Cómo |
|---|---|
| D-STAR | P1/P2 REF / XRF / DCS, las cifras el número (los de letras, DCSCAT, REFJPN..., tras el 999), OK enlaza; desenlazar, info, eco. La lista une la de DStarGateway y la de PA7LIM (BlueDV) |
| M17 | P1/P2 M17- / URF, escribir, OK enlaza; UNLINK, INFO, ECHO. Ojo: el firmware de módem MMDVM de G4KLX (el de las placas de repetidor) ya no lleva M17 desde agosto de 2025; un repetidor o punto de acceso actualizado con él no pasa M17 |
| YSF | salas WIRES-X (icono **WIRES-X** de la pantalla de apps): P1 todas las salas, P2 salas FCS, OK conecta; o tres cifras y `#` para una sala FCS (290 → FCS00290, enviada en DTMF), cinco cifras y `#` una sala por su ID, `*` desconecta |
| P25 / NXDN | el grupo de conversación es el reflector; 9999 desenlaza, 10 loro |
| DMR | Como lo espera DMRGateway de G4KLX (Pi-Star). **BrandMeister / TGIF**: *Unlink TGs* (llamada privada a 4000), *TG status* (5000), *Parrot* (9990). **DMR+**: escribe 4001-4999, OK enlaza; *DMR+ status*, *DMR+ unlink*; *Gateway prefix* (el PCRewrite de DMRGateway: 8 envía 84370). Se habla en **TG9, TS2**. **XLX** (el [XLX Network] de DMRGateway, Base 64000): *XLX reflector* (escribe 950: llamada privada a 68950), luego *XLX module* (A-Z: 64001-64026), *XLX status* (65000, un mensaje de voz), *XLX unlink* (64000). Se habla en **TG 6**, en el slot XLX de la pasarela (TS1 en su .ini; un hotspot símplex trabaja en TS2) |

**NXDN (2.0.7).** Sin el ID propio de NXDN (*Contacts*) la radio no emite en NXDN: «Set your NXDN ID (Contacts)». Cada canal NXDN lleva su grupo (*Talk group*, 1 a 65535; 0: el de la radio) y su **RAN** (la fila que en DMR es *Color code*; 1 a 63): es el que se emite y el único que abre el altavoz; una llamada con otro RAN se muestra «(not ours)» y no suena. Con RAN 0 («Radio's») se emite el de la radio y se oye cualquiera. En el VFO, el grupo y el RAN de la radio.

**70 cm, Región 1 (2.0.7).** Con *ARS* el VFO pone −1,6 MHz en las salidas de repetidor de 434,600–434,9875 (además de −7,6 MHz en 438,650–439,425 y +1,6 MHz en 430,025–430,375); un repetidor de −2 MHz, con *Offset > Custom*. Sin límite de ancho en 70 cm (2.0.9; la 2.0.7 y la 2.0.8 lo ponían en 12 kHz por error).

## 12. Radiobalizas de 406 MHz

<img src="../img/b406_list.png" width="200" alt="Radiobalizas de 406 MHz"> <img src="../img/b406_card.png" width="200" alt="Ficha de una baliza">

**Radiobalizas de socorro (406 MHz).** El decodificador corre de fondo en 406,031 MHz (P1/P2: 406,025 / 406,037). Una alerta abre su tarjeta (en rojo; las autopruebas en gris): OK la ficha de la baliza (Hex ID, protocolo, MMSI, posición, distancia y demora); OK otra vez GO TO; `*` la **radiogoniometría en 121,5 MHz** con una barra de señal grande y su pico (`0` reinicia el pico). Una alerta real abre además la ventana de alerta. Solo recepción.

> Si oyes una radiobaliza de socorro real, avisa a salvamento (MRCC / JRCC, 112). No confíes la seguridad a este receptor.

## 13. LSD (DSC) marina

<img src="../img/dsc_list.png" width="200" alt="Lista LSD"> <img src="../img/dsc_card.png" width="200" alt="Una llamada LSD"> <img src="../img/dsc_alert.png" width="200" alt="Alerta de socorro LSD">

**LSD (DSC) marina.** El decodificador del canal 70 (156,525 MHz) corre de fondo; una llamada abre su tarjeta (socorro en rojo, urgencia en naranja, seguridad en amarillo) con el registro de llamadas.

| Tecla | Hace |
|---|---|
| OK | la ficha de la llamada |
| `#` en la lista | tus MMSI (dos; OK guarda y pasa al segundo) |
| `#` en una llamada o alerta | escuchar en el canal propuesto (el 16 para socorro / urgencia sin canal) |
| `*` | *Auto channel* On / Off |
| *Back* en un canal | volver al canal 70 |

Una llamada a tu MMSI, o una llamada de zona que te incluye, abre *DSC CALL FOR YOU*. Con *Auto channel* activado, la radio va sola al canal propuesto con una llamada para ti o un socorro; tras 5 minutos sin señal vuelve al canal 70.

**Solo recepción.** El PTT no hace nada en el canal 70 ni en el canal que escuchas: la DM-32 no es una radio marina homologada. No la uses nunca en lugar de la radio LSD del barco.

### Marine CH: los canales marinos

La app **MARINE** abre **directamente** en el modo marítimo (sea-walkie) en el canal 16, con la vigilancia DSC/EPIRB en el lado B; ya no hay submenú. En la pantalla principal (como la vista previa aprobada): el canal grande con su rol y frecuencia, el grupo · VFO · potencia arriba, el panel **B WATCH** de la guardia y el S-meter nativo. **Arriba / Abajo** pasan de canal en canal, **✱** cicla la vigilancia del lado B (CH 16 / DSC 70 / EPIRB 406 / AIS / tri), **P1 / P2** ajustan el squelch (con aviso en pantalla; P1 hasta 0 = abierto) y **OK** abre la lista de canales con su uso (Port, Bridge, On board, SAR, Ship-Ship, Guard 1W), su frecuencia y la selección de grupo (INT / USA / CAN) y guardia. Los decodificadores **DSC** (canal 70) y de **radiobalizas 406 MHz** corren de fondo y el socorro abre su tarjeta solo; el **AIS** va en la lista APRS. Igual la app **AIR** (modo aeronáutico): abre en la pantalla de cabina, **✱** selecciona el paso 8,33 / 25 kHz, P1/P2 el squelch y OK abre la lista de categorías. OK mantenido sigue abriendo *Settings*; **Back** (dos veces) sale del modo soltando la guardia, y al salir la **VFO B vuelve a como estaba** antes de abrir la app.

| Tecla | Qué hace |
|---|---|
| `0` | Grupo de canales: **INT** (Apéndice 18 de la UIT, con 1019 / 2019, 1020 / 2020, 1078 / 2078, 1079 / 2079 y M1 / M2 de las marinas británicas), **USA** y **CAN** (con sus canales símplex 10xx y WX 8 a 10). De serie, USA en la Región 2 e INT en el resto |
| `*`, P1, P2 | Vigilancia del lado B: CH 16, DSC 70, EPIRB 406, AIS/SART o **TRI 16+09** (canal 16 y canal 9 por turno: tri-watch) |
| `#` | 5 W o 1 W |
| `5` | Marca o quita el canal como **favorito** (`*` en la lista); se guarda |
| `9` | **Escaneo de favoritos** en el lado A con el canal 16 vigilado en el B: salta cada 0,3 s si no hay señal y 3 s después de que una se vaya. Cualquier tecla lo para |

En los canales dúplex la radio escucha la frecuencia de la estación costera y, si la emisión está abierta, emite en la del barco (4,6 MHz más abajo). Los canales 11, 12, 14, 87 y 88 son símplex. Los canales 2xxx (frecuencia de costera), los WX y el 70 son de solo recepción: el PTT avisa «Receive only channel» o «CH 70: DSC only».

<img src="../img/marine_ch.png" width="200" alt="Marine CH"> <img src="../img/dv_modes.png" width="200" alt="DV modes">

## 14. Meteorología

<img src="../img/weather.png" width="200" alt="Zona de avisos">

Desde la 2.1.10 la meteorología ya no es una app de la rejilla. *Settings > Scan & more > **Weather alert*** (On) vigila los canales meteorológicos NOAA en segundo plano: cada 5 segundos la radio comprueba el canal NOAA más fuerte en busca del tono de alerta de 1050 Hz y de una cabecera SAME, y un aviso abre la pantalla de alerta por sí solo, encima de lo que haya en pantalla.

- **Zona de avisos** (*Weather alert* > OK): hasta cuatro códigos de condado SAME; con alguno puesto, solo suenan sus avisos. Un código acabado en 000 (036000) vale para todo el estado; un mensaje enviado para 000000 vale para cualquier zona. Un código de evento nuevo que la radio no conoce se muestra por su tipo (*XYW: New Warning*, Watch, Emergency, Statement) y suena igual. 0-9 teclea, `*` borra, `#` lo vacía todo.
- **Escuchar los canales NOAA**: NOAA 1 a 7 están en la zona WaveX (zona 0) de canales, o se sintonizan en el VFO (162,400–162,550 MHz).
- **Estaciones meteorológicas APRS**: en la app APRS, tecla `3` (filtro) hasta *APRS weather*, la más cercana primero (funciona en cualquier país).

## 15. SSTV e imágenes SSDV

App **SSTV**: Martin M1, Scottie S1, Robot 36, PD 120. Sintoniza la frecuencia y abre la app; la radio se queda en FM mientras está abierta.

***IMAGES > SSDV***: imágenes del tracker o de la app APRS LoRa+ (por ejemplo, una eQSL).

<img src="../img/ssdv.png" width="200" alt="SSDV"> <img src="../../screenshots/aprsplus-eqsl-ssdv.png" width="320" alt="eQSL por SSDV">

P1/P2: la frecuencia (434,000 MHz o el canal en que estés). `*`: 4800 / 2400 Bd. `0`: borra la imagen. La imagen se dibuja según llegan los paquetes y se guarda en flash.

## 16. Herramientas

**Tools por grupos** (EA7JRS): la lista *Tools* va ordenada en cinco grupos (Repeater, Measure, GPS, Send, System); el pie dice el grupo de la fila y `#` / `*` saltan al siguiente o al anterior. *Tools > **DSP now*** enseña en una pantalla lo que el receptor hace ahora: modo, RX DSP, reducción de ruido, Notch, DSP AGC, Blanker, filtros de AM (con lo que da *Auto*), SSB y CW, y FM narrow; entre paréntesis lo que no actúa en este modo.

**CW.** Todos los ajustes de CW están en su propio grupo *Settings > **CW*** (ya no en *Channel*): **CW keyer** (Straight, Iambic A, Iambic B), **CW speed** (10 a 30 PPM), **CW paddles** (P1/P2 o SK1/SK2, normales o invertidas; apretadas las dos a la vez se leen las dos), **CW weight** (relación raya/punto 2.5 a 4.5, por defecto 3.0), **CW auto space** (ACS: retiene un carácter nuevo hasta completar el espacio de 3 puntos, limpiando el espaciado; los elementos en squeeze dentro de un carácter no se tocan), **CW break-in** (0,5 a 2 s), **CW sidetone** (Off, Low, Mid, High: el manipulador en el altavoz mientras se emite, con la nota de *CW pitch*), **CW practice** (el PTT y las palas solo suenan, no se emite), **CW filter**, **CW pitch**, **CW offset** (ajusta el tono CW recibido a tu pitch; el decodificador sigue al pitch) y **External key**. El primer punto o raya sale entero. Arriba del grupo, **CW keyer** abre el manipulador de memorias (ver abajo).

**Manipulador de memorias (CW keyer).** *Settings > CW > **CW keyer***: **4 memorias de mensaje** guardadas en flash. En modo CW, las teclas **1–4 envían** cada memoria al aire; **OK** edita la elegida (teclado T9, `*` inserta `{CALL}`), y `{CALL}` / `{LOC}` / `{VBAT}` se expanden al enviar (indicativo, locator del GPS, batería), como en la baliza. **Down** abre la baliza CW, el zorro y ARTS (su texto 6 es «Memory n», la memoria elegida). Antes era la herramienta *Morse*; ahora vive en el grupo CW y ya no está en *Tools*.

**Zero-beat (SPOT y ZIN)** y **acciones de tecla:** en *Settings > Keys* se pueden asignar a SK1/SK2/P1/P2 (pulsación o mantenida) dos acciones nuevas: **CW SPOT** suena un tono de referencia al *CW pitch* para batir cero de oído, y **CW ZIN**, con el VFO en modo CW, mide el tono recibido y mueve el dial para dejarlo justo en el pitch (necesita el filtro DSP de CW encendido y señal presente).

**Modo CW (A1A)**, experimental: SK1 desde FM y 3 en la lista *Analog mode*, o *Settings > Mode = CW*. La radio recibe como SSB 700 Hz por debajo del dial, así que una portadora en el dial da una nota de 700 Hz; el decodificador Morse la lee y la tarjeta de inicio muestra el texto y la velocidad. **El PTT es un manipulador vertical**: la portadora sale mientras lo mantienes (flancos suaves de 5 ms) y sigue arriba 0,8 s tras el último elemento; luego la radio vuelve a escuchar. Con *External key = Straight* (Settings > CW), el **PTT del accesorio** manipula también en CW: el PTT de un microauricular, o una llave cableada PTT↔masa en el conector K1 (el jack de 3,5 mm es Mic/PTT y la masa está en el de 2,5 mm). Se lee la línea PTT en bruto; un microauricular que transmita en FM manipulará aquí. El manipulador de memorias (*Settings > CW > CW keyer*), la baliza CW y el zorro también emiten en A1A. Solo emite donde el plan de banda de la IARU tiene CW (Región 1: 144,000 – 144,400 y 432,000 – 432,400 MHz, fuera de los tramos de balizas; la baliza CW y el zorro son automáticos, así que tampoco ahí). ARTS sigue en FM. En banco antes de salir al aire: cuánta portadora queda con el manipulador arriba, el espectro de los flancos, la frecuencia (*Settings > trim*). El receptor no tiene filtro de banda lateral: una señal a 1,4 kHz da la misma nota.


<img src="../img/tools.png" width="200" alt="Tools"> <img src="../img/dsp_now.png" width="200" alt="DSP now"> <img src="../img/allstarlink.png" width="200" alt="AllStarLink">

| Herramienta | Uso |
|---|---|
| Signal graph | dBm de los últimos 20 s |
| **Tone scan** | encuentra el CTCSS / DCS de una señal en 1-2 s; OK lo guarda para recepción y emisión; `#` DCS invertido. Abajo: **Pager (2 tones)**, el buscapersonas de dos tonos CTCSS de Yaesu (EPCS): tu código y el que llamas (dos de los 50 tonos, 05 47 de serie); `#` llama, `*` contesta con el tuyo; con la página abierta, tu código oído suena (alternados cada cuarto de segundo o más lento; Yaesu no publica a qué ritmo los alterna: sin probar con uno) |
| Reverse, Talkaround | en un canal de repetidor |
| Waypoints | tres lugares, GO TO |
| DTMF dialer | Arriba / Abajo: 10 memorias (lo que tecleas en una se guarda), OK envía |
| **SELCALL 5-tone** | llamada selectiva secuencial de 5 tonos. **Arriba / Abajo** eligen el estándar (CCIR, EEA, ZVEI1, ZVEI2, EIA, CCITT, EURO); teclea los dígitos (0-9) y **OK** los emite en FM. Las secuencias que llegan se decodifican y aparecen en «Last received». Las frecuencias 0-9 son las estándar; las letras A-F y el tono de repetición varían entre equipos (a verificar en el aire) |
| Network | la radio en la red del ordenador |
| Freq counter | el transmisor más fuerte cercano |
| Find channel, Save VFO, Clone to radio, Radio check, About | |

**AllStarLink** (icono **ALLSTAR** de la pantalla de apps; en la 2.1.48 estaba en *Tools*). AllStarLink es una red de nodos y repetidores de FM enlazados por internet; cada nodo tiene un número. La radio no entra en la red por sí sola: hablas por FM con un nodo que tengas al alcance y le mandas órdenes en DTMF.

1. Pon un canal de FM (o el VFO) en la frecuencia del nodo, con su subtono y su desplazamiento si es un repetidor. La lista de nodos con su frecuencia está en allstarlink.org (*Node list*).
2. Abre el icono **ALLSTAR**. Teclea el número del nodo con el que quieres enlazar (no el del nodo por el que entras).
3. **Arriba / Abajo** eligen la orden; abajo se ve el texto DTMF que va a salir. **OK** lo emite.
4. Para terminar: *Disconnect* con ese mismo nodo, o *Disconnect all*.

| Orden | DTMF | Qué hace el nodo |
|---|---|---|
| Connect | `*3` + nodo | enlaza: hablas y escuchas |
| Monitor (listen) | `*2` + nodo | enlaza solo para escuchar |
| Disconnect | `*1` + nodo | corta ese enlace |
| Status | `*70` | dice con qué nodos está enlazado |
| Say the time | `*81` | dice la hora (sirve para comprobar que te oye) |
| Disconnect all | `*71` | corta todos los enlaces |

- **P1 / P2** recorren los 8 últimos nodos a los que mandaste una orden; se guardan al apagar. Teclear una cifra empieza un número nuevo; **Back** borra.
- **`#`** abre *AllStarLink codes*: la cifra tras el asterisco de *Connect*, *Monitor* y *Disconnect*. Cámbiala solo si el dueño del nodo usa otras (**Arriba / Abajo** eligen cuál, una cifra la pone, `*` vuelve a la estándar).
- Si el nodo no obedece: sube *Settings > FM > DTMF lead-in* (la portadora antes de la primera cifra), comprueba el subtono, y ten en cuenta que *Status*, *Say the time* y *Disconnect all* pueden estar desactivadas o cambiadas en ese nodo.
- En un canal digital la pantalla avisa *DTMF needs an FM channel* y no emite.

*Reflectors* y *DMR check* están en el icono **DV** (ver 11); *WIRES-X* tiene su propio icono.

<img src="../img/tone.png" width="200" alt="Tono"> <img src="../img/morse_beacon.png" width="200" alt="Baliza CW">

**Baliza CW, zorro y ARTS** (CW keyer, Down): Up/Down fila, OK/P1/P2 cambian. La fila *Mode* solo **elige** el modo: la radio no emite sola hasta que se **arranca con `*`** y se confirma con OK la pregunta *Start ...?*. `*` otra vez lo para, y cambiar de modo también. Mientras está en marcha, la barra de estado muestra **BCN**, **FOX** o **ARTS** en naranja. **Solo funciona con la app Morse abierta**: al salir de ella se para (y lo dice), y la radio se enciende siempre con ella parada. `#` envía una vez; cualquier tecla detiene una emisión.

- **Baliza**: un texto cada 1-60 minutos con `{CALL}`, `{LOC}` (locator de 6 caracteres) y `{VBAT}`; rayas a potencia escalonada si se eligen. `VVV DE <indicativo> <locator>` es lo que leen el tracker y la caja del rotor APRS LoRa+.
- **Zorro** (ARDF): MOE, MOI, MOS, MOH o MO5 en su minuto de cada cinco; MO de búsqueda final.
- **ARTS**: las dos radios con el mismo DCS; IN RANGE / OUT OF RANGE.

Emite un tono de 700 Hz en FM, espera a que el canal esté libre y solo en las bandas de aficionado de tu región.

**Reloj**: OK marcha / paro, `*` puesta a cero, `#` temporizador; Down pone la hora a mano (sin GPS también puede venir de APRS).

## 17. Límites de emisión

### Márgenes de recepción y de emisión

La DM-32 recibe mucho más de lo que puede emitir. Su amplificador de potencia solo cubre dos bandas y, dentro de ellas, la radio emite solo donde lo permiten la instalación y tu región IARU. Las dos secciones de RF (A, FD6818, y B, FD6818B) hacen exactamente las mismas comprobaciones, siempre sobre la frecuencia de **emisión** (con desplazamiento de repetidor o *split* se comprueba la de emisión, no la que escuchas).

| Frecuencia | Recepción | Emisión |
|---|---|---|
| 16 – 136 MHz (HF, CB 27 MHz, 10 m, 6 m, banda aérea) | sí | **no**: la radio no tiene transmisor ahí (hardware) |
| 136 – 174 MHz | sí | solo la banda de aficionado de tu región (2 m) |
| 156,000 – 162,025 MHz (VHF marina) | sí | **no** de serie (*TX range > Ham*): no es una radio marina homologada. Con *TX range > Wide* el PTT queda abierto bajo tu responsabilidad y tu licencia; nunca voz en el canal 70 ni en los canales de solo recepción |
| 174 – 400 MHz | sí | **no** (hardware) |
| 400 – 470 MHz | sí | solo la banda de aficionado de tu región (70 cm) |
| 406,0 – 406,1 MHz (radiobalizas) | sí | **nunca**, con cualquier instalación |
| 446,0 – 446,2 MHz (PMR446) | sí | **nunca** en Europa (no es de aficionado) |
| 470 – 740 MHz (1300 con *Wide receive*) | sí, salvo 824 – 849 y 869 – 894 MHz (telefonía móvil: cerradas) | **no** (hardware) |

Bandas de aficionado por región IARU: Región 1 144 – 146 y 430 – 440 MHz; Región 2 144 – 148 y 420 – 450 MHz; Región 3 144 – 148 y 430 – 440 MHz. La región sale de *Settings > Zones & region > Region*, o de *Auto* (GPS, última posición, zona horaria). Dentro de esas bandas, el plan de bandas de la IARU aún puede rechazar un modo en un segmento («Band plan: …»).

### Por qué la radio no emite

El PTT se rechaza con un mensaje que nombra la causa. Queda en pantalla; la mayoría tiene dos líneas.

| Mensaje | Causa | Qué hacer |
|---|---|---|
| No transmitter below 136 MHz / TX: 136-174, 400-470 MHz | CB, HF, 6 m, banda aérea: fuera del amplificador | Nada: límite del hardware, solo recepción |
| No transmitter on this frequency / TX: 136-174, 400-470 MHz | 174 – 400 MHz o por encima de 470 MHz | Nada: límite del hardware |
| 406.0-406.1 MHz: distress beacons, never transmitted | La banda de Cospas-Sarsat | Nada: no se emite nunca, con ninguna instalación |
| Marine VHF: receive only (not a type-approved marine radio) | 156,000 – 162,025 MHz | Usa la radio marina del barco |
| PMR446: receive only (not an amateur band) | 446,0 – 446,2 MHz | Usa una radio PMR446 |
| Not amateur in Region n / TX: … | Fuera de las bandas de aficionado de tu región (la segunda línea las dice) | Revisa *Settings > Zones & region > Region* |
| Not an amateur band / TX: 144-148, 420-450 MHz | Región aún desconocida y fuera de las dos bandas | Pon la región o espera al GPS |
| Listen-only install (chosen in the installer) | El firmware se instaló solo para escuchar | Reinstala permitiendo emitir |
| Receive-only channel (no TX frequency set) | El canal del codeplug no tiene frecuencia de emisión | Dale una en el CPS |
| AM is receive only / SSB is receive only | Ese modo no tiene transmisor | Cambia de modo |
| Band plan: … | El modo no cabe en el segmento IARU | Muévete a un segmento de ese modo |
| TX synthesizer did not lock / Try again | El sintetizador no enganchó al pulsar | Pulsa otra vez el PTT; si se repite, *Tools > Radio check* lo cuenta |
| Radio chip not locked | La sección de RF no arrancó | Apaga y enciende la radio |

**Solo el APRS emite por su cuenta.** Cuando la radio envía una trama APRS (baliza, acuse, trama repetida), el LED se pone en rojo y la pantalla de inicio muestra **TX APRS** con la frecuencia por la que sale; en las demás pantallas, el icono de señal de la barra de estado pasa a rojo. *Tools > Radio check* dice en su última línea (**Auto TX**) cuál fue la última emisión que la radio hizo sin el PTT, dónde y hace cuánto: en verde si fue APRS, en naranja cualquier otra (baliza CW, zorro, ARTS, señales de la emergencia EAI, PTT o tramas desde el PC).

Las emisiones automáticas (balizas, digipeater, baliza CW, *fox*, ARTS, *hotspot*) además esperan mientras los últimos 6 minutos sumen 3 minutos en el aire (ciclo de trabajo del 50 %); el PTT y las emergencias nunca esperan.

*High* da 5 W; *Settings > Channel > High power > Full* para el máximo del amplificador.

## 18. Solución de problemas

| Problema | Prueba |
|---|---|
| El programa no habla con la radio por CAT | *Cable = CAT*, 115200 8N1, TS-2000 (modelo 2014); cierra la página de PC (usa el mismo puerto) |
| El split no funciona | manda `FR0;FT1;` (Kenwood) o `S 1 VFOB` (rigctl) después de fijar las dos frecuencias |
| `?;` a `MD1;` | LSB no está disponible; usa USB (`MD2;`) |
| Winlink no conecta | *KISS on = Channel*; canal FM en la frecuencia de la pasarela; puerto KISS 0/1 (no IL2P); comprueba que el plan de bandas admite datos allí |
| No sale la baliza APRS | indicativo puesto, *Beacon On*, posición GPS, frecuencia APRS dentro de un segmento de datos de tu región |
| D-RATS no envía | canal D-STAR, *Cable = D-RATS*, canal libre |
| La radio tarda en seguir el Doppler | es normal: solo resintoniza cuando cambia la frecuencia; el programa debe mandarla cada 1-2 s |
| No salen barcos AIS | *Cable = NMEA out*; el receptor a 115200 en el cable; las sentencias empiezan por `!AIVDM` |
| El plotter no muestra nada | *Cable = NMEA out*; el puerto del plotter a 115200; *NMEA talker = GP* para programas antiguos; *NMEA waypoints* distinto de *Off* para las estaciones |
| Hace falta un registro para informar de un fallo | *Cable = Debug log* y `py tools\traza.py COM3` (guarda la traza y hace el resumen), o cualquier terminal serie a 115200 |
| Quiero comprobar el receptor, el silenciador y el GPS sin instrumentos | *Cable = Debug log* y `py tools\traza.py COM15`, por tramos con una nota cada uno: [Sensibilidad §3.4](SENSIBILIDAD.md#34-chequeo-general-con-el-cable-sin-instrumentos) |

---

[![PayPal](https://img.shields.io/badge/PayPal-donar-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs) APRS+ es gratuito; un donativo a EA7JRS ayuda a comprar radios de prueba.
