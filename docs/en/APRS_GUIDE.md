# WAVE-X+ 2.1.53: APRS guide (use, how it works and settings)

*Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[Español](../es/GUIA_APRS.md) · [User manual](USER_MANUAL.md) · [Functions](FUNCTIONS.md) · [Index](../README.md)

Everything is in the **APRS** app. You need a licence to transmit.

1. [Start](#1-start)
2. [Send a beacon by hand](#2-send-a-beacon-by-hand)
3. [Automatic beacons](#3-automatic-beacons)
4. [Check that it goes out](#4-check-that-it-goes-out)
5. [Keys](#5-keys)
6. [Every setting](#6-every-setting)
7. [Problems](#7-problems)

## 1. Start

1. APRS app > `*`: type your callsign. P1 / P2 change the SSID (-7 handheld, -9 car, -8 boat).
2. *Settings > APRS* (the *APRS setup* list; the app's key `9` no longer opens it): **Modem** on *AFSK 1200* and **AFSK 1200** on your area's frequency (144.800 in Europe, 144.390 in North America).
3. **Beacon** comes *Off*. *Smart* if you move; 10, 15 or 30 min if you stay put.
4. *Back* saves. Wait for the GPS to have a position.

The rest works as it comes.

## 2. Send a beacon by hand

**With one key, from the home screen** (since 2.1.16): *Settings > Keys*, and put **APRS beacon** on the key you like.

| Setting | How it is pressed | Where it works |
|---|---|---|
| SK1 key | short press | home screen |
| SK2 key | short press | home screen and most apps |
| SK1 hold, SK2 hold | held | any screen that does not use that key |
| P1 hold, P2 hold | held | home screen |

*P2 hold* is handy: a short press of P2 stays as it was and nothing goes out by mistake.

**From the APRS app:** **P2** in the list or in *My beacon*.

<img src="../img/aprs_key.png" width="200" alt="A beacon sent with one key from the home screen">

The radio goes to the APRS frequency, sends and comes back to where it was. The notice says "Beacon sent", or why it did not go. It can be sent by hand with **Beacon** *Off*. With no GPS it uses the last position known and says so ("last known position").

**On a DMR channel** the position does not go out as APRS on RF: it goes to BrandMeister's APRS gateway ("Position sent over DMR").

## 3. Automatic beacons

`#` in the list, or *Setup > Beacon*:

- **30 s, 1, 2, 3, 5, 10, 15, 20, 30 and 60 min**: a fixed rate. The shortest load the channel: for tests only.
- **After TX**: when you let the PTT go, at most one a minute.
- **Smart**: by how you move. Slow or still, the slow rate; fast, the fast rate; and one more on a turn. A typed position counts as standing still.

| Smart profile | Slow: under / every | Fast: over / every | Between turns |
|---|---|---|---|
| Standard | 5 km/h / 30 min | 100 km/h / 90 s | 15 s |
| Walking | 2 km/h / 30 min | 10 km/h / 3 min | 30 s |
| Cycling | 4 km/h / 30 min | 30 km/h / 2 min | 20 s |
| Driving | 10 km/h / 30 min | 100 km/h / 90 s | 15 s |
| Sailing | 2 km/h / 30 min | 25 km/h / 5 min | 30 s |
| Custom | what you set in *SB custom* | | |

The first one goes as soon as the GPS has a position. The automatic ones wait for a good position (HDOP 5 or less). With the channel busy it tries again in 5 s.

## 4. Check that it goes out

`2` in the list opens **My beacon**:

<img src="../img/aprs_beacon.png" width="200" alt="My beacon">

| Line | What it says |
|---|---|
| Beacon | the beacon mode |
| Goes out | where: the APRS frequency, or "DMR, to BrandMeister" |
| GPS | the position and how good it is |
| Last sent / Last try | the last one sent; if the last try failed, why |
| Repeated | the digipeater that repeated it, if heard |
| Next | how long to go, or what holds it |

If an iGate takes it, it shows on aprs.fi too.

## 5. Keys

| Key in the list | Does |
|---|---|
| OK | the station's card |
| `*` | callsign and SSID |
| `#` | beacon mode |
| P2 | send a beacon now |
| `1` | messages |
| `2` | *My beacon* |
| `3` | filter: all, moving, weather, digipeaters, objects, AIS vessels |
| `4` | order: recent, nearest, emergencies and AIS first |
| `5` | the group |
| `0` | map |

## 6. Every setting

*Settings > APRS*. OK or P2: next value; P1: back; *Back*: saves. In the menu's order:

<img src="../img/aprs_setup.png" width="200" alt="APRS setup">

**Channel and path**

| Row | As it comes | What it is |
|---|---|---|
| Modem | AFSK 1200 | *AFSK 1200*, the usual APRS; *FSK 4800*, for APRS LoRa+ trackers; *Off* |
| AFSK 1200 | by region | the frequency; *Custom* to type it. On 145.825 (ISS) the path is `ARISS,WIDE2-1` |
| FSK 4800 | 432.500 (R1) | the one for FSK 4800 |
| (Width) | VFO's | APRS sends and listens with the VFO's *Settings > Width*: narrow (12.5 kHz, ~2 kHz peak) as 144.800 asks in IARU Region 1, or wide (~2.85 kHz peak) |
| Path | WIDE1,2 | the path. WIDE2-1 where there is a lot of traffic |
| Own paths | – | four of your own, then chosen in *Path* |

**Stations heard**

| Row | As it comes | What it is |
|---|---|---|
| Heard | All | the card of a station heard: all, *New stations* only or *Off* |
| Notice kinds | all | for which kinds of packet |
| Notice lasts | Default | how long it stays |
| Sound kinds | messages | which kinds sound |
| List kinds | all but *Other* | what is kept in the list |
| Voice Alert | Off | the beacon carries the region's CTCSS and stations heard with that tone are rung (**VOICE ALERT**): they are in simplex voice range. R1 136.5 Hz, R2 100.0 Hz, R3 a chosen tone. On, FM voice also goes out on the APRS frequency (since 2.1.53); set the Voice Alert sub-tone on the channel's transmit so you are heard. On 144.800 MHz in Region 1 |
| Voice Alert tone | 136.5 Hz | the Region-3 sub-tone (R1 and R2 are fixed) |
| Range ringer | Off | rings (**STATION IN RANGE**) when any station comes within the chosen distance in km; the group watch rings named calls |

The heard-station card is coloured by the packet's class: a position green, an object or item amber, a weather station cyan, an emergency red.

**Position**

| Row | As it comes | What it is |
|---|---|---|
| My position | GPS | *GPS*, *Typed* or a memory P1-P10 |
| Positions | – | the memories: OK types, `#` keeps the GPS's, `*` uses it, `0` clears |
| Ambiguity | Off | digits left blank, so as not to give the exact place |
| Speed/course | On | sends course and speed |
| Units, Coordinates | metric | how the radio shows them |

**Beacon**

| Row | As it comes | What it is |
|---|---|---|
| Beacon | **Off** | the rate (section 3) |
| Smart profile, SB custom | Standard | *Smart*'s profile and *Custom*'s values |
| Format | Plain | *Plain*, *Compressed* (shorter) or *Mic-E* (the shortest) |
| FEC | AX.25 | *AX.25*: everyone reads it; *FX.25* adds correction and they still read it; *IL2P+CRC*: IL2P stations only, and the one that stands most noise for each byte sent (it goes out with its correction at the maximum, 16 check bytes a block). On receive, an AX.25 frame with one or two unsure tones is put right by itself (at 1200 and 4800) |
| Symbol | by the SSID | your picture on the map |
| Altitude | On | sends the altitude |
| DAO precision | On | a finer position |
| Mic-E status | En Route | with the Mic-E format only |
| Digipeater | Off | *WIDE1-1*: your radio repeats others. Only if your area needs it |
| Status beacon | Off | the status text with each beacon, 1 in 3 or 1 in 6 |
| Answer queries | Off | answers `?APRS?` and `ping` |
| Message chime | On | a sound when a message comes |
| Packet sound | On | packets heard on the speaker |
| TX delay | 250 ms | 150, 250, 350 or 500; raise it if you are not decoded |
| Comment | WaveX DM-32 | the beacon's text |
| QSY in beacon | Off | announces your channel's voice frequency |
| Status text, Status sent, Status 2-5 | (WaveX), #1 | the five status texts and which one goes |

**Messages and callsign**

| Row | As it comes | What it is |
|---|---|---|
| Std messages | eight texts | the quick texts on P1 / P2 |
| Msg groups | – | the groups and bulletins shown |
| Callsign | – | your callsign and SSID |

**Emergency and group** (more in the [manual, section 6](USER_MANUAL.md#6-group-watch-eai-and-alerts))

| Row | As it comes | What it is |
|---|---|---|
| Emergency | Off | OK twice: emergency beacons every minute. **For a real emergency only** |
| Emerg. signal | Off | beeps or an open mic on your channel as well |
| Man down | Off | starts it after 5, 10, 20 or 30 min with no key pressed |
| EAI by message, EAI code | Off | lets someone in the group start it with a code |
| Emerg. lasts | 10 min | how long it lasts |
| Group: OUT after, max dist., poll | 10 min, Any, Off | when a member counts as lost and whether it is asked |

## 7. APRS through a satellite

The ISS and a few other satellites carry an APRS digipeater on 145.825 MHz (AFSK 1200). A handheld with a small directional antenna reaches it.

1. In the web installer, *Satellites*: tick **ISS APRS** (and *SONATE-2* or *NO-44* if you like) and write the list to the radio.
2. *APRS setup > Modem* on **AFSK 1200**.
3. The **SAT** app: pick *ISS APRS* and see when it passes. During the pass press **OK**: the radio follows the satellite with its Doppler, and APRS goes through it.
4. **P2** sends your beacon up to the satellite, with the path `ARISS,WIDE2-1`. What the satellite repeats is decoded and shows as any station heard: your own callsign "via RS0ISS" means you got in.

While the radio follows the satellite, messages and the automatic beacons go through it too. When the pass ends, or on OK again, APRS is back on your usual frequency. *Back* goes to the home screen and keeps following.

### HF APRS (short wave)

The DM-32 is **VHF/UHF**: it does not receive HF, so it does no short-wave APRS (300 bd on sideband). That is for other ecosystem devices with an HF receiver (the RT-880G with its SI4732, or S.A.T.-APRS+ with a KiwiSDR). The HF APRS frequencies are the same across the ecosystem; the canonical plan is in `aprs-core` (`docs/HF_APRS.md`): **30 m 10.1476 USB** the main channel, 40 m 7.0476, 20 m 14.0996 (= 14.103 LSB), and 17-10 m experimental.

## 8. Problems

| Notice | What to do |
|---|---|
| Set your callsign first | set it with `*` |
| No GPS fix yet | go out under open sky, or *My position > Typed* |
| Poor fix (HDOP over 5) | wait; by hand with P2 it goes anyway |
| Channel busy | a packet is on the air, or the squelch has just opened (it counts for 3 s): try again |
| APRS modem off | *Setup > Modem* on *AFSK 1200* |
| Duty cycle... waits | the radio sent for 3 of the last 6 minutes: wait |
| Position sent over DMR | you are on a DMR channel: go to FM to send it as APRS |

**It goes out but nobody hears you:** *FEC* on *AX.25*, *TX delay* at 350 ms, and check the power. In *My beacon*, *Repeated* tells whether someone repeated you.

**With the APRS LoRa+ trackers:** this radio does not transmit LoRa. They understand each other in FSK: *Modem* on *FSK 4800* here and, in the tracker, its FSK profile at 4.8 kbps, 1.2 kHz deviation and BT 0.5, on the same frequency.
