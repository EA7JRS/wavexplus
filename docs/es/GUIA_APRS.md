# WAVE-X+ 2.1.53: guía de APRS (uso, funcionamiento y ajustes)

*Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[English](../en/APRS_GUIDE.md) · [Manual de usuario](MANUAL_USUARIO.md) · [Funciones](FUNCIONES.md) · [Índice](../README.md)

Todo está en la app **APRS**. Los menús se citan en inglés, como salen en pantalla. Para emitir hace falta licencia.

1. [Empezar](#1-empezar)
2. [Enviar una baliza a mano](#2-enviar-una-baliza-a-mano)
3. [Balizas automáticas](#3-balizas-automáticas)
4. [Comprobar que sale](#4-comprobar-que-sale)
5. [Teclas](#5-teclas)
6. [Todos los ajustes](#6-todos-los-ajustes)
7. [Problemas](#7-problemas)

## 1. Empezar

1. App APRS > `*`: escribe tu indicativo. P1 / P2 cambian el SSID (-7 portátil, -9 coche, -8 barco).
2. *Settings > APRS* (la lista *APRS setup*; la tecla `9` de la app ya no la abre): **Modem** en *AFSK 1200* y **AFSK 1200** en la frecuencia de tu zona (144.800 en Europa).
3. **Beacon**: viene en *Off*. *Smart* si te mueves; 10, 15 o 30 min si estás fijo.
4. *Back* guarda. Espera a que el GPS tenga posición.

Lo demás funciona como viene de serie.

## 2. Enviar una baliza a mano

**Con una tecla, desde la pantalla principal** (desde la 2.1.16): *Settings > Keys* y pon **APRS beacon** en la tecla que quieras.

| Ajuste | Cómo se pulsa | Dónde funciona |
|---|---|---|
| SK1 key | pulsación corta | pantalla principal |
| SK2 key | pulsación corta | pantalla principal y la mayoría de las apps |
| SK1 hold, SK2 hold | mantenida | cualquier pantalla que no use esa tecla |
| P1 hold, P2 hold | mantenida | pantalla principal |

*P2 hold* es cómoda: la pulsación corta de P2 sigue igual y no se envía nada por error.

**Desde la app APRS:** **P2** en la lista o en *My beacon*.

<img src="../img/aprs_key.png" width="200" alt="Baliza enviada con una tecla desde la pantalla principal">

La radio pasa a la frecuencia APRS, envía y vuelve a donde estaba. El aviso dice «Beacon sent» o por qué no salió. Se puede enviar a mano aunque **Beacon** esté en *Off*. Sin GPS usa la última posición conocida y lo dice («last known position»).

**En un canal DMR** la posición no sale por APRS en RF: va a la pasarela APRS de BrandMeister («Position sent over DMR»).

## 3. Balizas automáticas

`#` en la lista, o *Setup > Beacon*:

- **30 s, 1, 2, 3, 5, 10, 15, 20, 30 y 60 min**: ritmo fijo. Los más cortos cargan el canal: solo para pruebas.
- **After TX**: al soltar el PTT, como mucho una por minuto.
- **Smart**: según cómo te mueves. Despacio o parado, ritmo lento; deprisa, ritmo rápido; y otra al girar. Con la posición tecleada cuenta como parado.

| Smart profile | Lento: por debajo de / cada | Rápido: por encima de / cada | Entre giros |
|---|---|---|---|
| Standard | 5 km/h / 30 min | 100 km/h / 90 s | 15 s |
| Walking | 2 km/h / 30 min | 10 km/h / 3 min | 30 s |
| Cycling | 4 km/h / 30 min | 30 km/h / 2 min | 20 s |
| Driving | 10 km/h / 30 min | 100 km/h / 90 s | 15 s |
| Sailing | 2 km/h / 30 min | 25 km/h / 5 min | 30 s |
| Custom | lo que pongas en *SB custom* | | |

La primera sale en cuanto el GPS tiene posición. Las automáticas esperan a una posición buena (HDOP de 5 o menos). Si el canal está ocupado, se reintenta a los 5 s.

## 4. Comprobar que sale

`2` en la lista abre **My beacon**:

<img src="../img/aprs_beacon.png" width="200" alt="My beacon">

| Línea | Qué dice |
|---|---|
| Beacon | el modo de baliza |
| Goes out | por dónde sale: la frecuencia APRS, o «DMR, to BrandMeister» |
| GPS | la posición y su calidad |
| Last sent / Last try | la última enviada; si la última falló, por qué |
| Repeated | el digipetidor que la repitió, si se ha oído |
| Next | cuánto falta, o qué la retiene |

Si pasa por un iGate, saldrá también en aprs.fi.

## 5. Teclas

| Tecla en la lista | Hace |
|---|---|
| OK | ficha de la estación |
| `*` | indicativo y SSID |
| `#` | modo de baliza |
| P2 | enviar una baliza ya |
| `1` | mensajes |
| `2` | *My beacon* |
| `3` | filtro: todas, en movimiento, meteorológicas, digipetidores, objetos, barcos AIS |
| `4` | orden: reciente, cercana, emergencias y AIS primero |
| `5` | el grupo |
| `0` | mapa |

## 6. Todos los ajustes

*Settings > APRS*. OK o P2: valor siguiente; P1: anterior; *Back*: guarda. En el orden del menú:

<img src="../img/aprs_setup.png" width="200" alt="APRS setup">

**Canal y ruta**

| Fila | De serie | Qué es |
|---|---|---|
| Modem | AFSK 1200 | *AFSK 1200*, el APRS de siempre; *FSK 4800*, para trackers APRS LoRa+; *Off* |
| AFSK 1200 | según la región | la frecuencia; *Custom* para teclearla. En 145.825 (ISS) la ruta es `ARISS,WIDE2-1` |
| FSK 4800 | 432.500 (R1) | la de FSK 4800 |
| (Width) | la del VFO | APRS emite y escucha con el *Settings > Width* del VFO: estrecho (12,5 kHz, ~2 kHz de pico), como pide 144.800 en la Región 1 de la IARU, o ancho (~2,85 kHz de pico) |
| Path | WIDE1,2 | la ruta. WIDE2-1 donde hay mucho tráfico |
| Own paths | – | cuatro rutas tuyas, que luego se eligen en *Path* |

**Estaciones oídas**

| Fila | De serie | Qué es |
|---|---|---|
| Heard | All | tarjeta de estación oída: todas, solo las nuevas (*New stations*) u *Off* |
| Notice kinds | todos | de qué tipos de paquete avisa |
| Notice lasts | Default | cuánto dura el aviso |
| Sound kinds | mensajes | qué tipos suenan |
| List kinds | todos menos *Other* | qué se guarda en la lista |
| Voice Alert | Off | la baliza sale con el subtono CTCSS de la región y avisa (**VOICE ALERT**) de las estaciones oídas con ese tono: están en alcance simplex de voz. R1 136,5 Hz, R2 100,0 Hz, R3 a elegir. Encendido, la voz en FM sale también en la frecuencia de APRS (desde la 2.1.53); pon el subtono de Voice Alert en emisión del canal para que te oigan. En 144,800 MHz en la Región 1 |
| Voice Alert tone | 136.5 Hz | el subtono propio de la Región 3 (en R1 y R2 es fijo) |
| Range ringer | Off | avisa (**STATION IN RANGE**) cuando cualquier estación entra en el radio en km elegido; el aviso de favoritos lo da la vigilancia de grupo |

La tarjeta de estación oída se colorea por la clase del paquete: posición en verde, objeto o ítem en ámbar, estación meteorológica en cian, emergencia en rojo.

**Posición**

| Fila | De serie | Qué es |
|---|---|---|
| My position | GPS | *GPS*, *Typed* o una memoria P1-P10 |
| Positions | – | las memorias: OK teclea, `#` guarda la del GPS, `*` usa esa, `0` borra |
| Ambiguity | Off | cifras ocultas, para no dar la posición exacta |
| Speed/course | On | envía rumbo y velocidad |
| Units, Coordinates | métricas | cómo se muestran en la radio |

**Baliza**

| Fila | De serie | Qué es |
|---|---|---|
| Beacon | **Off** | el ritmo (apartado 3) |
| Smart profile, SB custom | Standard | el perfil de *Smart* y los valores de *Custom* |
| Format | Plain | *Plain*, *Compressed* (más corta) o *Mic-E* (la más corta) |
| FEC | AX.25 | *AX.25* la lee todo el mundo; *FX.25* añade corrección y la siguen leyendo; *IL2P+CRC* solo la leen equipos IL2P, y es la que más ruido aguanta por byte emitido (sale con su corrección al máximo, 16 bytes de control por bloque). Al recibir, una trama AX.25 con uno o dos tonos dudosos se arregla sola (a 1200 y 4800) |
| Symbol | según el SSID | tu dibujo en el mapa |
| Altitude | On | envía la altitud |
| DAO precision | On | más precisión en la posición |
| Mic-E status | En Route | solo con formato Mic-E |
| Digipeater | Off | *WIDE1-1*: tu radio repite a otros. Solo si hace falta en tu zona |
| Status beacon | Off | envía el texto de estado con cada baliza, 1 de cada 3 o 1 de cada 6 |
| Answer queries | Off | contesta a `?APRS?` y a los `ping` |
| Message chime | On | sonido al llegar un mensaje |
| Packet sound | On | oír los paquetes por el altavoz |
| TX delay | 250 ms | 150, 250, 350 o 500; súbelo si no te decodifican |
| Comment | WaveX DM-32 | el texto de la baliza |
| QSY in beacon | Off | anuncia la frecuencia de voz de tu canal |
| Status text, Status sent, Status 2-5 | (WaveX), #1 | los cinco textos de estado y cuál se envía |

**Mensajes e indicativo**

| Fila | De serie | Qué es |
|---|---|---|
| Std messages | ocho textos | los textos rápidos de P1 / P2 |
| Msg groups | – | los grupos y boletines que se muestran |
| Callsign | – | tu indicativo y SSID |

**Emergencia y grupo** (más en el [manual, apartado 6](MANUAL_USUARIO.md#6-grupo-eai-y-alertas))

| Fila | De serie | Qué es |
|---|---|---|
| Emergency | Off | OK dos veces: balizas de emergencia cada minuto. **Solo para una emergencia real** |
| Emerg. signal | Off | además, pitidos o micrófono abierto en tu canal |
| Man down | Off | la inicia tras 5, 10, 20 o 30 min sin tocar una tecla |
| EAI by message, EAI code | Off | deja que alguien del grupo la inicie con un código |
| Emerg. lasts | 10 min | cuánto dura |
| Group: OUT after, max dist., poll | 10 min, Any, Off | cuándo se da por perdido a un miembro y si se le pregunta |

## 7. APRS por satélite

La ISS y otros satélites llevan un digipetidor APRS en 145.825 MHz (AFSK 1200). Con una antena direccional de mano llega un walkie.

1. En el instalador web, *Satellites*: marca **ISS APRS** (y *SONATE-2* o *NO-44* si quieres) y escribe la lista en la radio.
2. *APRS setup > Modem* en **AFSK 1200**.
3. App **SAT**: elige *ISS APRS* y mira cuándo pasa. Durante el pase pulsa **OK**: la radio sigue al satélite con su Doppler y el APRS pasa a ir por él.
4. **P2** envía tu baliza hacia el satélite, con la ruta `ARISS,WIDE2-1`. Lo que el satélite repite se decodifica y sale como cualquier estación oída: si ves tu indicativo «via RS0ISS», has entrado.

Mientras la radio sigue al satélite, también los mensajes y las balizas automáticas van por él. Al acabar el pase, o al pulsar OK otra vez, el APRS vuelve a tu frecuencia de siempre. Con *Back* sales a la pantalla principal sin dejar de seguirlo.

### APRS en onda corta (HF)

La DM-32 es de **VHF/UHF**: no recibe HF, así que no hace APRS de onda corta (300 bd en banda lateral). Para eso están otros equipos del ecosistema con receptor de HF (el RT-880G con su SI4732, o S.A.T.-APRS+ con un KiwiSDR). Las frecuencias de HF APRS son las mismas en todo el ecosistema; el plan canónico está en `aprs-core` (`docs/HF_APRS.md`): **30 m 10,1476 USB** el canal principal, 40 m 7,0476, 20 m 14,0996 (= 14,103 LSB), y 17-10 m experimentales.

## 8. Problemas

| Aviso | Qué hacer |
|---|---|
| Set your callsign first | pon tu indicativo con `*` |
| No GPS fix yet | sal a cielo abierto o usa *My position > Typed* |
| Poor fix (HDOP over 5) | espera; a mano con P2 sale igual |
| Channel busy | hay un paquete en el aire, o el squelch se acaba de abrir (cuenta 3 s): repite |
| APRS modem off | *Setup > Modem* en *AFSK 1200* |
| Duty cycle... waits | la radio ha emitido 3 minutos de los últimos 6: espera |
| Position sent over DMR | estás en un canal DMR: pasa a FM para enviarla por APRS |

**Sale, pero nadie te oye:** *FEC* en *AX.25*, *TX delay* a 350 ms y mira la potencia. En *My beacon*, *Repeated* dice si te ha repetido alguien.

**Con los trackers APRS LoRa+:** esta radio no transmite LoRa. Se entienden por FSK: aquí *Modem* en *FSK 4800* y, en el tracker, su perfil FSK a 4,8 kbps, desviación de 1,2 kHz y BT 0,5, en la misma frecuencia.
