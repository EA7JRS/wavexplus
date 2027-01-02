# WAVE-X+ 2.1.52 for the Baofeng DM-32: user manual

*Firmware WAVE-X+ 2.1.35 (derived from WaveX). Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[Español](../es/MANUAL_USUARIO.md) · [Specifications](SPECIFICATIONS.md) · [Functions](FUNCTIONS.md) · [APRS guide](APRS_GUIDE.md) · [Index](../README.md)

> **Before you start.** Back up the radio while it still runs Baofeng's firmware ([backup page](https://wavexradio.com/dm32/backup)). The DM-32 can always go back to stock. Transmitting needs the right licence. You use this firmware at your own risk. Most APRS+ functions are tested on the PC but **not yet on a radio**.

## Contents

1. [Install](#1-install)
2. [Keys and home screen](#2-keys-and-home-screen)
3. [The apps](#3-the-apps)
4. [Settings](#4-settings)
5. [APRS](#5-aprs)
6. [Group watch, EAI and alerts](#6-group-watch-eai-and-alerts)
7. [GPS, compass and GO TO](#7-gps-compass-and-go-to)
8. [Satellites](#8-satellites)
9. [Satellites with the computer or the APRS LoRa+ Rotor box (CAT)](#9-satellites-with-the-computer-or-the-aprs-lora-rotor-box-cat)
10. [Packet, Winlink and D-RATS](#10-packet-winlink-and-d-rats)
11. [Digital voice and reflectors](#11-digital-voice-and-reflectors)
12. [Distress beacons (406 MHz)](#12-distress-beacons-406-mhz)
13. [Marine DSC](#13-marine-dsc)
14. [Weather](#14-weather)
15. [SSTV and SSDV images](#15-sstv-and-ssdv-images)
16. [Tools](#16-tools)
17. [Transmit limits](#17-transmit-limits)
18. [Troubleshooting](#18-troubleshooting)

---

## 1. Install

1. Open the web installer https://ea7jrs.github.io/wavexplus/ in Chrome or Edge (they have Web Serial), or download `wavexplus-dm32-2.0.12-installer.html` from the [Releases](https://github.com/EA7JRS/wavexplus/releases).
2. Plug the programming cable into the radio and the computer.
3. Follow the page. The radio's own update mode is never written, so Baofeng's firmware can go back on.
4. With the radio now running WAVE-X+, press **Connect to WAVE-X+** once on the same page (*Settings > Scan & more > Cable* = *PC link*): the page loads the DMR talkgroup names and the **APRS symbols** into the radio; they live in the radio's data memory, not in the firmware. It only does so when they are missing or of another version.

At start-up the radio shows WaveX's antenna and waves over the **WAVE-X+** name, *Radio · APRS+ · Data network* and *DM-32*. A picture of your own put in by the PC page takes its place.

<img src="../img/boot.png" width="200" alt="Start-up screen: the WAVE-X+ logo">

## 2. Keys and home screen

| Key | Press | Hold |
|---|---|---|
| PTT | talk | – |
| SK1 | channel → VFO FM → **Analog**: a list (AM, SSB, CW) → **DV**: a list of the digital modes (DMR, D-STAR, C4FM, P25, NXDN 4800, NXDN 9600, M17; the last one picked lit; OK or its digit), then back to the channels | on the VFO: back to the channels |
| SK2 | broadcast FM radio (RDS: name, programme type, TP/TA, artist - title, clock time, AF) | as set in Settings > Keys |
| OK | the apps | – |
| Back | delete a digit | 1.5 s: lock / unlock the keys |
| Up / Down, knob | next channel or VFO step | – |
| P1 / P2 | squelch down / up | as set in Settings > Keys |
| 0-9 | channel number or frequency | – |
| `*` | swap sides A and B | 0.8 s: monitor |
| `#` | scan on / off | – |

<img src="../img/home.png" width="200" alt="Home screen">

The **status bar** at the top shows the clock, the GPS pin (green with a fix), an **envelope** while an APRS message, a text or a page is unread, the **signal bars** in the S-meter's colours (grey when a tone or code mutes the signal; red bars by the output power while transmitting) and the **battery** in colour: green from 50 %, yellow 30-50 %, orange 15-30 %, red below.

### Sides A and B, dual watch

The red **A** or **B** on the home screen is the side on the receiver. `*` swaps the two sides. **Each side is a whole radio of its own**: its channel or VFO frequency, and the VFO's mode (CW too), squelch, step, width, offset and ARS, CTCSS / DCS tones, DMR colour code, slot and talk group, and power. A setting changed on one side stays on that side. The second card shows the other side: its frequency, channel and name, its mode, and what it listens for (tone or code; colour code, slot and talk group on DMR).

**Dual watch** (the DUAL app, `OK`) also listens to the other side. While the side in use is quiet, the radio takes a short look at the other side: every 0.3 s, or every second when the side in use is digital, so its decoder keeps its sync.

- **When the other side is heard**, the radio switches to it completely. Its own decoder, tone or code and squelch are used, and its name shows in orange on top ("B: …"). The second card then shows the side the radio will come back to.
- **Mixed modes work.** One side can be FM and the other DMR, or any other combination. A digital side has 1.5 s to show a call; a carrier with no call (a repeater's idle carrier) is left alone for 5 s.
- **Dual hold** (Settings > Scan & more): how long the other side stays after it goes quiet: *3 s* (to start), *5 s*, *10 s*, *Short* (as WaveX: at once) or *1 s*.
- **Dual TX** (Settings > Scan & more): PTT talks on *Side A* (the side in use, to start), or on the side that is *Heard*, while it is on the receiver.
- **Any key** while the other side is on the receiver brings the side in use back first, and then acts there.

In the DUAL app, `Up` / `Down` pick the other side's channel (or VFO step) and `P1` / `P2` its zone. Dual watch stays on after power-off.

**Channels are kept.**
- A talk group picked in Contacts, or typed in the Call app, while on a DMR channel is called **on that channel**, until another channel is chosen. Before, the radio went to the VFO.
- Recent calls picks the channel of the zone in use on that frequency before the VFO. Its list shows the time, the name and the frequency, and `*` shows a call whole: callsign and name (from the ID database), DMR ID, date and time, frequency, length and level; `#` calls back, `OK` goes there.
- The DMR caller stays on the home card for 5 s after the call ("Last: …"), even after a short one.
- Your APRS message delivered or not: a note on the screen ("Delivered to …" / "Not delivered: …") and a sound (two rising notes, or a low one), unless Msg window is Off or silent.
- Leaving SSTV puts the radio back on the channel or VFO it was on.

## 3. The apps

OK on the home screen. `1`-`9` open a tile, `0` the next page, Back home. The bottom row: CALL, TEXT, RADIO (home), SETUP (Settings).

<img src="../img/apps.png" width="200" alt="Apps, page 1"> <img src="../img/air.png" width="200" alt="AIR"> <img src="../img/pmr_gmrs.png" width="200" alt="PMR GMRS">

| Page | Apps |
|---|---|
| 1 | AIR, ALLSTAR (AllStarLink), APRS, BANDS, CHANNELS, COMPASS, CONTACTS, DUAL, DV (P25 trunking, Reflectors, DMR check, DV modes) |
| 2 | FM, GPS, HUNT, IMAGES (SSTV, SSDV), MARINE (DSC, beacons, AIS), MESSAGES, RECENT, REPEAT, SAT |
| 3 | TOOLS, WIRES-X, ZONES |

In A-Z order as it comes; Settings > Display & sound > App order > Classic brings back the earlier order. SCAN and CLOCK are no longer on this screen (to scan: `#` on the home screen). Nor are PAGER (it is in MESSAGES), SIGNALS (Tools > Measure), WEATHER or PMR GMRS. The SCOPE app, the band scope, was taken out to free memory; HUNT still looks for the strongest signals.

**Home screen.** `#` swaps VFO and MR (the memory channels); held 0.8 s it starts the scan of the one showing, and `#`, Back or PTT stop it. **OK** opens the apps; held, Settings. In Mode CW the PTT keys nothing: the paddle keys do (2.0.12). `*` swaps VFO-A and VFO-B (the name line says which). At the right of the name: the repeater shift (`+` / `-`) and the tone in use (T, TSQ, SQL, DCS).

**AIR (the air band, to listen).** A list of the parts of the VHF air band (108–137 MHz, AM) and its common frequencies: 121.500 emergency, 123.100 SAR, 123.450 air to air, NAV (VOR / ILS), COM, ACARS and VDL2. `#` picks the step (25 or 8.33 kHz): by default 8.33 kHz in Region 1 and 25 kHz in the others and in the Canaries (a box, 27–30° N, 13–19° W), and always 25 kHz on emergency, SAR, NAV, ACARS and VDL2 (Regulation (EU) 2023/1771, art. 3f; the hint says "25k fix"). `*` picks the AM filter (1.7 / 2.5 / 3.0 kHz or *Auto*; it is the *AM filter* setting, and *Auto* is 3.0 kHz with the 25 kHz step and 2.5 kHz with the 6.25 kHz channel filter with the 8.33 kHz step; experimental, not measured on the radio) and OK tunes the VFO in AM; each airport's frequencies are found from there with the step. The radio never transmits on this band, not with *TX range > Wide* either (it starts at 137 MHz).

**Channel names, use and 243 MHz in AIR** (since 2.1.50).
- **Channel name**: with the 8.33 kHz step the tower and the charts give the channel name, not the frequency. AIR shows the name: 132.010 (real frequency 132.00833), 132.015 (132.01667); the 132.000 carrier is named 132.000 on the 25 kHz step and 132.005 on the 8.33 one.
- **Typing a name**: on the home screen, `132010` tunes 132.00833; `132005`, 132.000 on 8.33; `132015`, 132.01667. In aviation mode the step follows the name (a 25 kHz one, like 132.000 or 132.025, sets the 25 kHz step and filter). What is not a channel name (132.020) is tuned as typed.
- **What the frequency is for**: the header says what the tuned frequency is used for, after ICAO Annex 10: *Emergency* (121.5), *Emergency guard band* (121.4–121.6), *Aerodrome surface* (121.6–121.9917), *SAR auxiliary* (123.1), *Air to air* (123.45), *National voice*, *ATC voice*, *ACARS data*, *Data link (VDL)* (136.9–136.975), *ILS localizer* (odd tenths of 108–111.975) or *VOR*.
- **243.000 MHz** (*Military guard*, at the end of the list): the military emergency frequency, also the beacons', UHF AM. The 225–400 MHz military air band stays in aviation mode, with 121.5 watched on side B. Receive only.

**VOR and ILS (in AIR, 108–118 MHz).** Press OK, choose *NAV VOR/ILS* and tune the frequency. The card shows the Morse received and, once the ident is heard twice (three times for two letters), shows it large as *ident confirmed*. A station repeats it every few seconds, so allow up to a minute. It goes on a change of frequency or after 60 s without it. **The 121.500 guard stops while you are on 108–118 MHz** and comes back when you leave. It is for listening only: it gives no bearing and is not for navigation.

**Nearest VORs.** <img src="../img/vor_near.png" width="200" alt="Near VOR"> <img src="../img/vor_ident.png" width="200" alt="A VOR identified">

1. On the PC, open the VOR installer from the web configurator (*Databases from the internet > Open the VOR installer*), in Chrome or Edge.
2. *Download from OurAirports*, choose the countries and, if you like, your position and a distance in km. 1152 fit; with more, the nearest go in.
3. On the radio, *Settings > Cable port > PC link*; on the page, *Send to radio*. *Remove from radio* takes it off.
4. *AIR > OK > Near VOR*: the 100 nearest, with the distance and true bearing from your GPS to the station. OK tunes.

When the ident is confirmed the card gives the name, the distance and the bearing. "not in the list" means your list does not have that ident on that frequency. The bearing is towards the station, worked out from the GPS: it is not the VOR's radial. The data can have errors.

**IBP beacons (NCDXF / IARU).** Tune 18.110, 21.150, 24.930 or 28.200 MHz (the radio does not go down to 14.100). From the GPS time, the lower card says which of the 18 beacons is on the air: callsign and locator, distance and bearing, the seconds it has left and which comes next. Each beacon sends 10 s per band: its callsign in CW and four dashes at 100 W, 10 W, 1 W and 100 mW; the ones you hear tell you how the propagation is. Without the GPS time it says *No GPS time*.

**PMR GMRS (the PMR446, FRS and GMRS channels).** Three lists: PMR446 (16 channels), FRS (22) and GMRS (22 and its 8 repeater pairs, +5 MHz). `#` changes the service; OK tunes the VFO with its width, 12.5 kHz step and power cap. Each row shows the frequency, the most power and the width (N narrow, W wide). BANDS has GMRS and FRS too.

**Power caps by service.** The radio applies them by frequency, on memory channels too and whatever power is asked for:

| Service | The radio's cap |
|---|---|
| Marine, channels 15, 17, 75 and 76 | 1 W (and those its channel group marks 1 W: 13, 67, 77... when picked in Marine CH) |
| Marine, the rest | 5 W, or 1 W with `#` in Marine CH |
| PMR446 | ~0.5 W |
| FRS 1-7 and 15-22 | 1 W |
| FRS and GMRS 8-14 | ~0.5 W |
| GMRS 1-7 | 5 W |
| GMRS 15-22 and repeaters | High |

The **~0.5 W level is an estimate, not measured** (78 % of the 1 W drive, worked out from the calibration's 1 W and 5 W points); the screen marks it with `~`. Until a wattmeter confirms it, it may be over or under 0.5 W. Transmitting on these services needs TX range > Wide and each service's rules; the DM-32UV is not type-approved for PMR446, FRS, GMRS or the maritime service (PMR446 and FRS also ask for a fixed antenna). **GMRS and FRS transmit only with the radio in Region 2 (the Americas)**; elsewhere, and with the region not known, they are heard only even with TX range on Wide: in Spain 462-467.5 MHz is kept for public protection and disaster relief (CNAF 2026, note UN-31). Tuned by hand on the VFO, the 462 / 467 MHz frequencies are taken as FRS (1 W).

## 4. Settings

OK, then SETUP (gear). Up/Down pick a row, OK/P2 next value, P1 previous, Back leaves.

| Group | Rows (APRS+ ones in **bold**) |
|---|---|
| Channel | Mode, Squelch, Step, **SSB step** (10 Hz / 100 Hz / 1 kHz), Width, Offset, **ARS**, TX power, **High power** (Full / 5 W; starts at 5 W), TX limit (on a DMR channel, 3 min at most: the DMR standard's ceiling), **Busy lock** (Off / Carrier / Own code: in DMR only a call with the channel's colour code blocks, in FM only the open squelch; ETSI TS 102 361-1, 5.2.1.6) |
| FM | CTCSS, DCS (separate receive and transmit), Roger, **Mic TX**, VOX, MDC ID, **DTMF lead-in** |
| DMR & digital | Color code, Timeslot, Talkgroup, Trunking, **Roaming** (Off / On / Keep TG), **Roam below**, **Roam after**, Talk tone, **Mic TX** (digital), **RX AGC**, **RX gain**, Decoders, Call freq, **Share GPS**, **Text format** (Standard / ETSI / Motorola), Send alias, **DG-ID RX** |
| **APRS** | **Every APRS setting**: it opens the *APRS setup* list (modem, frequencies, path, beacon, symbol, notices, emergency, group, KISS...; each row is in the [APRS guide](APRS_GUIDE.md)). Back saves and returns to Settings. The radio does not change frequency on the way in |
| Display & sound | Theme (**APRS+ auto, light, dark, amber, red, green, blue**), Brightness, Backlight, When idle, **LED** (All), Clock, Time zone, Start-up sound, End beep, **Beep level** (Mid to start, Low, High: the beeps on the speaker; the volume knob still sets the speaker), Pager mode, Page alert, **Msg window** |
| Lock & power | Auto lock, Power-on PIN, Auto off, Sleep timer, Battery saver, Watchdog, PTT latch, Battery trim |
| Scan & more | Resume, Scan, Priority ch., **Dual hold**, **Dual TX**, Scan at start, Weather alert, GPS track, Pass alarm, Wide receive, Freq trim, GPS, Text alerts, **Cable**, **KISS on** (APRS / Channel), **NMEA talker** (As sent / GP), **NMEA waypoints** (Off / GPWPL / Kenwood), **AIS alarm** (Off / CPA 0.5, 1, 2 nm) |
| Keys | SK1 key, SK2 key, SK1 hold, SK2 hold, P1 hold, P2 hold (one of their jobs, **APRS beacon**, sends a beacon now) |
| Zones & region | WaveX zone, Old zones, Time zone, **Region** (Auto, IARU R1/R2/R3), **TX range** (Ham: your region's amateur bands; Wide: PTT over 137-174 and 420-470 MHz, only where your licence allows; never on the marine DSC and AIS channels; what the radio sends by itself stays on the amateur bands). The APRS settings are all in the APRS app (`9`: setup) |
| About | version, CPU, DSP/FPU |

## 5. APRS

<img src="../img/aprs_list.png" width="200" alt="APRS list"> <img src="../img/aprs_card.png" width="200" alt="A station's card"> <img src="../img/aprs_map.png" width="200" alt="APRS map"> <img src="../img/aprs_packet.png" width="200" alt="Last packet">

**Everything on beacons and each row of *APRS setup* is in the [APRS guide](APRS_GUIDE.md).** The least you need:

1. APRS app > `*`: your callsign; P1 / P2 change the SSID.
2. *Settings > APRS* (the *APRS setup* list): **Modem** on *AFSK 1200* and **AFSK 1200** on your country's frequency (144.800 in Europe, 144.390 in North America).
3. **Beacon** comes *Off*: put *Smart* or a fixed rate.
4. To send one by hand: **P2** in the list, or a key with **APRS beacon** in *Settings > Keys* from the home screen.
5. **Width**: APRS sends and listens with the VFO's *Settings > Width* (since 2.1.29). In IARU Region 1, 144.800 is a 12.5 kHz channel: leave *Width* on narrow (beacon at 1.65–2.0 kHz peak deviation, measured); wide sends ~2.85 kHz.

**In the list**

| Key | Does |
|---|---|
| OK | the station's card |
| `*` | your callsign |
| `#` | beacon mode |
| P2 | send a beacon now |
| 1 | messages |
| 2 | *My beacon*: whether yours goes out, why not, and who repeated it |
| 3 | filter: all, moving, weather, digipeaters, objects, AIS vessels |
| 4 | order: recent, nearest, emergencies and AIS first |
| 5 | the group page |
| 9 | Setup |
| 0 | the map |

**On a station's card**: `2` its **last packet**: the frame as heard, what it says (type, symbol, SSID meaning, radio) and how it got here (who sent it, each digipeater that repeated it and the alias it used, who you heard it from; the last 6 stations are kept); OK message; `0` **QSY** (tunes the VFO to the frequency the station announces, with offset and tones); `#` GO TO; `*` add to / remove from the group; Up/Down the next station.

**Beacon and list (2.0.12).** On the APRS list, `#` steps through the beacon modes: Off, 30 s, 1, 2, 3, 5, 10, 15, 20, 30 and 60 min, After TX and Smart. On a station's card, `2` shows its last packet and `9` takes it off the list. A weather station's card also gives the gust ("G") and the last hour's rain.

**Messages**: digits type (like a phone), `#` delete, `*` who to, Up/Down the stations that take messages, P1/P2 quick texts, OK send. Messages to you are acknowledged; yours are sent again after 30 s, 1, 2 and 5 min until acknowledged (then 15 min more for a late ack). To a group (ALL, QST, CQ, BLNn...) it goes once, with no number and no ack asked; group and bulletin messages heard (BLN, NWS, SKY, ALL, QST, CQ) are shown and never acknowledged. A -12 station (one-way tracker) is not offered for messages.

**Emergency**: Setup > Emergency, OK twice: Mic-E Emergency beacons every minute; OK stops them.

**The list is by the last heard**: a station heard again goes to the top, so the first row is always the latest. The row you are on (and a card you have open) stays on its station while the list moves. With the APRS app closed, a station heard shows a **card in the middle of the screen**, under the frequency: its symbol and kind, callsign, distance and direction, speed, course and altitude (or the weather, from a weather station), how it came (direct or which digipeater) and its text. **OK** opens the station's card, **Back** closes it and any other key closes it and does its job.

![Card of a station heard](../img/aprs_heard.png)

 *Settings > APRS* > **Heard**: *All* (to start: each one heard, the same one once a minute at most), *New stations* or *Off*. Not over another notice, an alert or while you transmit.

**FSK 4800 with the APRS LoRa+ trackers** (UHF, 420–450 MHz). *Settings > APRS* > **Modem**: *AFSK 1200* (the usual APRS, with any radio), *FSK 4800* or *Off* (the APRS modem off: nothing heard or sent on APRS). FSK 4800 is two-tone FSK at 4800 bit/s, 1.2 kHz deviation, with the same scrambler and NRZI as G3RUH 9600, so it is what an APRS LoRa+ tracker sends and hears with its FSK profile set to **4.8 kbps, 1.2 kHz deviation, shaping BT 0.5** on the same frequency. Its frequency is the **FSK 4800** row below (asked for the first time you choose it), by the IARU 70 cm band plan of your region: **432.500 MHz** in Regions 1 and 3 (Region 1's APRS frequency in its all-modes segment, as the APRS LoRa+ iGates), 433.025 MHz in Region 2 (its data segment); it is kept. Keep FSK off 433.775, the LoRa APRS channel. The APRS app then beacons and sends its messages there; to hear, put the VFO or an FM channel on that frequency (the list says "Listening on 432.500 FSK"). APRS setup's FEC applies (AX.25, FX.25, IL2P). Commercial radios (Yaesu, Kenwood) do not hear this mode: for them, AFSK 1200. The radio cannot send 9600 bit/s.

**Symbols**: the standard APRS pictures, the aprs.fi set by Heikki Hannikainen OH7LZB (github.com/hessu/aprs-symbols) that most APRS programs and maps use, both tables and the overlay characters drawn on the symbol; the names from his APRS symbol index. The three brand logos of the set (Apple, Windows, Kenwood) are left out: the radio shows their code on a grey disc. The pictures live in the radio's data memory: the web installer writes them on connecting (section 1). A radio that does not have them yet shows the lists and the map without a symbol and says so on opening APRS (*Symbols missing: web installer*); everything else works the same.

**As the Yaesu FT5DE's APRS menu** (*Settings > APRS*):
- **My position**: *GPS*, *Typed* or a memory *P1-P10*; **Positions** keeps them (OK types latitude then longitude in degrees, 3653000 = 36.53000, `#` N/S or E/W; `#` in the list keeps the GPS position there, `*` uses that one, `0` clears it). With a typed position the beacons go without a GPS fix, and distances are worked out from it.
- **Ambiguity** (Off, 1-4 digits blanked: 36°31.8' becomes 36°31.' with 1, 36°3 .' with 3) and **Speed/course** (On / Off) in the beacon. Compressed format sends plain when ambiguity is on.
- **Notice kinds**, **Sound kinds** and **List kinds**: the notice of a station heard, a short sound, and what is kept in the station list, by kind of packet (Mic-E, position, weather, object, item, status, other; and for the sound: messages, group messages, bulletins, ACK/REJ, your beacon, your message).
- **SB custom**: the Smart profile *Custom*'s low and high speed, slow and fast rate, turn angle, slope and time.
- **Own paths**: up to 4 typed paths (`WIDE1-1,WIDE2-2`, up to 8 digipeaters), chosen in **Path** as *Own 1-4*.
- **Status sent** (#1-#5) and **Status 2-5**: five status texts, one sent. **Std messages**: 8 texts that `P1` / `P2` put in a message you write. **Msg groups**: G1-G5 (a message addressed to one of them is shown: ALL, CQ, QST, or your own group, such as REMER; it is sent once, with no number) and B1-B3 (bulletins starting with them: BLN, NWS, SKY).
- **Units** (metric, nautical, imperial) and **Coordinates** (DD.ddddd, DD MM.mmm, DD MM SS), the same as on the GPS screen.

## 6. Group watch, EAI and alerts

**Group**: on a station's card `*` adds it (up to five). The group page (`5` in the list) shows each member IN or OUT of range with distance, bearing and age. OK card, `#` radar, `*` ping one (answer `pong, 73!`), `0` ping all, P1/P2 a quick text to all in range.

**EAI**: a group member can start your emergency with a message `EAI <code>`. While it is on, the radio beeps or opens the microphone on the channel and sends APRS beacons. **Man down** starts it after minutes without a key press.

**Alert window**: an emergency heard (APRS emergency, a 406 MHz beacon, a DSC distress or a DSC call for your MMSI) opens over any screen.

<img src="../img/alert.png" width="200" alt="APRS emergency alert">

OK: GO TO. `*`: the card. Back: close. It chimes every 10 s for a minute; the same one, once closed, stays quiet 10 minutes.

## 7. GPS, compass and GO TO

<img src="../img/gps.png" width="200" alt="GPS"> <img src="../img/compass.png" width="200" alt="Compass">

GPS app: fix, latitude, longitude, grid, altitude, speed, course and satellites by system. The **compass** is its own app, **COMPASS**, on the app screen. Course up (`#`: north up, `0`: true / magnetic). With a destination (GO TO from an APRS card, a waypoint, 406 MHz beacon or DSC call) the arrow points to it, with distance, bearing, how much to turn and time left. The radio has no magnetometer: when you stand still the heading is that of your last movement.

**How far to trust it.** Below 10 km/h a GPS module's own course wanders 20 degrees and more, so walking, the heading is taken from the last 15 m or more you moved, and smoothed; from 10 km/h it is the GPS course. The Heading row of the compass says which: *GPS course, +-5* (green), *slow, +-15*, or *last movement* (standing still); the GPS screen marks the slow one with `~`. The corner shows **ERR**: the likely position error in metres (feet), HDOP x 5 m. Standing still, the fixes are averaged (up to 10 minutes' worth): the GPS screen shows that position, ERR drops (to a third after about 90 fixes; "avg" in green), and a waypoint saved "here" and your APRS beacon use it. Move 50 m and the average starts again. A fix that jumps further than your speed allows (a reflection off buildings, a glitch) is left out; three in a row are taken, as you really moved.

**The GPS module (experimental).** Settings > Scan & more > *GPS systems*: As is, GPS + BeiDou, or GPS only (the module, an ATGM336H-5N31, has no GLONASS). In the GPS app, key 0 restarts the module (a cold start), and "Antenna open" or "Antenna short" shows when the module says so. *GPS motion*: As is, Walk, Car, Sea (the module's motion model, how much it smooths). Sent to the module (an ATGM336H, CASIC `$PCAS04` / `$PCAS11` commands) when it starts talking after power-on. "As is" sends nothing. The DM-32's GPS line was only ever read: if the module's receive pin is not wired these do nothing, and nothing else changes. Tell us if you see a difference.

### 7.1 To a chart plotter, a GPS navigator or a map program (NMEA out)

1. Settings > Scan & more > **Cable = NMEA out**. The plotter or program: NMEA 0183 on the serial port, **115200** baud (set the plotter's port to that speed, or use a converter).
2. **NMEA talker**: *GP* if the program only reads `$GPRMC` / `$GPGGA`; otherwise *As sent*.
3. **NMEA waypoints**: *GPWPL* (any plotter), *Kenwood* (`$PKWDWPL`, with symbol, speed, course and altitude: Garmin navigators and programs that read Kenwood APRS radios) or *Off*.

What the plotter gets besides your position:

| It shows | From |
|---|---|
| APRS stations and objects as waypoints, named by their callsign | the APRS app's list (DSC ships, DMR / D-STAR / C4FM stations included) |
| 406 MHz distress beacons as waypoints `406xxxxxx` | background decoder; the alert opens the beacon card (not self-tests) |
| DSC calls (`$CDDSC`), as from a marine VHF radio | background channel-70 decoder; the call opens its card |
| The destination of GO TO (`$GPRMB`): range, bearing, closing speed | GO TO on a card, a waypoint, a beacon or a DSC call |

Waypoints go out when a station is heard with a new position, and all of them again every 5 minutes. A line garbled by the GPS module is not passed on.

### 7.2 AIS from a receiver on the cable

The radio cannot receive AIS on the air, but it reads what an **AIS receiver** sends on the cable (`!AIVDM` sentences): a dAISy, the APRS LoRa+ MAPRS transponder, or a plotter's AIS output through a computer, a Raspberry Pi or an NMEA multiplexer.

1. Settings > Scan & more > **Cable = NMEA out** (the same cable takes AIS in and gives NMEA out).
2. The receiver's NMEA output at **115200** baud into the cable.
3. Settings > Scan & more > **AIS alarm**: *Off*, or the closest approach that sets off the collision alarm (CPA 0.5, 1 or 2 nm within 20 minutes).

<img src="../img/ais_collision.png" width="200" alt="AIS collision risk"> <img src="../img/ais_alert.png" width="200" alt="AIS-SART active"> <img src="../img/ais_card.png" width="200" alt="A ship's card">

- Ships appear in the **APRS list and map** by MMSI, with their name (once their static message arrives), speed and course; GO TO points the compass at them. The nearest 8 are kept.
- An active **AIS-SART, MOB or EPIRB-AIS** opens the alert window in red.
- **AIS COLLISION RISK** (orange): a ship whose closest point of approach falls under your AIS alarm within 20 minutes, from your GPS course and speed and its own. It needs a GPS fix.

## 8. Satellites

<img src="../img/sat.png" width="200" alt="Satellites"> <img src="../img/sat_pass.png" width="200" alt="A pass"> <img src="../img/sat_sky.png" width="200" alt="Sky">

Load the orbits from WaveX's [Satellites page](https://wavexradio.com/dm32/satellites). The SAT app lists the satellites by their next pass.

1. OK on a satellite: the pass (azimuth, elevation, range, range rate, RX and TX with Doppler, AOS, maximum elevation).
2. Up/Down: the **sky** page and the **pointing** page (the APRS LoRa+ dial).
3. **OK: tune the radio**. The downlink and uplink are corrected on their own.
4. `*` / `#`: trim ±5 kHz if the satellite or the radio is off frequency. `0`: the 74.4 Hz tone that arms SO-50.

Settings > Scan & more > **Pass alarm**: 5 or 10 minutes before.

## 9. Satellites with the computer or the APRS LoRa+ Rotor box (CAT)

The radio can be tuned by a program or by the APRS LoRa+ Rotor box, with **split** (receive on VFO A, transmit on VFO B), **CTCSS** and **mode**, and Doppler corrections every second or two.

**By the cable (Kenwood TS-2000 CAT)**

1. Settings > Scan & more > **Cable = CAT**.
2. In the program: rig **Kenwood TS-2000** (hamlib model 2014), 115200 baud, 8N1, no handshake.
   - APRS LoRa+ Rotor box: Radio (CAT) > protocol **Kenwood / Elecraft**, 115200 baud. On the Raspberry Pi box: Hamlib model 2014.
   - Other programs (through `rigctld -m 2014 -r /dev/ttyUSB0 -s 115200`, or straight to the port) work when they use **split**: downlink on VFO A, uplink as the split frequency (`FB` / `I`) and split on (`FR0;FT1;` / `S 1 VFOB`).
3. Choose the satellite in the program or the box: it sends the downlink to VFO A, the uplink to VFO B, split on, the mode and the uplink tone.

> **Gpredict.** Its *Duplex TRX* type switches between VFO A and VFO B (`V`) instead of using split, as for radios with two receivers; with one receiver the DM-32 would follow the uplink. Its *Simplex TRX* type moves the frequency while transmitting, which the DM-32 applies only after PTT is released. Neither has been tried: use a program that uses split, or the Rotor box.

**By the network (rigctld inside the radio)**

1. Settings > Scan & more > **Cable = Network**; the computer (or Raspberry Pi) brings up PPP over the cable: the radio is at **10.73.0.1**.
2. In the program: hamlib **NET rigctl** (model 2) at `10.73.0.1:4532`. In the Rotor box: protocol **rigctl**, host 10.73.0.1, port 4532.

**What works**

| Function | Kenwood | rigctl |
|---|---|---|
| Downlink frequency | `FA` | `F` |
| Uplink frequency | `FB` | `I` |
| Split | `FR0;FT1;` | `S 1 VFOB` |
| Mode | `MD4` FM, `MD2` USB, `MD5` AM | `M FM`, `M USB`, `M AM` |
| Uplink CTCSS | `TN01;TO1;` (01 = 67.0 Hz) | `C 670`, `U TONE 1` |
| Tone squelch | `CN..;CT1;` | `U TSQL 1` |
| PTT | `TX;` / `RX;` | `T 1` / `T 0` |

Notes: SSB is received as USB only (LSB is refused). The radio's transmit limits apply to PTT from the computer too. A frequency change that arrives while transmitting is applied when PTT is released. The frequency is saved 20 s after the last change, so the flash is not written at every Doppler step.

> The DM-32 does not control a rotor: it is the Rotor box that controls the radio.

## 10. Packet, Winlink and D-RATS

**KISS TNC (APRS programs)**: Settings > Scan & more > **Cable = KISS TNC**, KISS on = **APRS**. Program: KISS on the serial port, 115200. KISS port 0 as APRS Setup, 1 AX.25, 2 FX.25, 3 IL2P.

**Winlink (Pat, Winlink Express)**

1. Tune a FM channel or the VFO on the RMS packet gateway's frequency.
2. Settings > Scan & more > **Cable = KISS TNC** and **KISS on = Channel**.
3. In Pat or Winlink Express: Packet, KISS TNC on the serial port, 115200, 1200 baud. Use KISS port 0/1 (AX.25) or 2 (FX.25): RMS gateways do not read IL2P.
4. Connect to the gateway. Frames go out when the channel is clear, with the program's TXDELAY, P and SlotTime.

**D-RATS**

1. Tune a D-STAR channel.
2. Settings > Scan & more > **Cable = D-RATS**.
3. In D-RATS: the radio's serial port, 115200, as an ICOM radio. Data keys the radio up by itself when the channel is clear and stops 0.6 s after the last byte. About 700 bit/s net: chat, forms, short mails, small files.

## 11. Digital voice and reflectors

- **DMR roaming**: Settings > DMR & digital > Roaming = On or **Keep TG** (your talk group and slot follow you). Roam below / after set when to change. SK2 (if set) or a key: Roam now.
- **DMR texts**: Settings > DMR & digital > **Text format**: Standard, ETSI or **Motorola** (TMS, for MOTOTRBO radios and BrandMeister).
- **C4FM**: DG-ID RX filters by DG-ID (All = 00). **Each YSF channel can have its own DG-ID** (Edit channel > DG-ID, 01-99; the website's TG / ID field): selecting the channel sends with it, as a DMR channel's talk group. A DG-ID typed in Tools > Reflectors > YSF wins on that channel until you change channel; a channel with none (Radio's) sends the one set in Reflectors, or as heard. WIRES-X and DTMF commands go with DG-ID 00 on a channel with its own, as DGIdGateway (YSFClients) keeps YSFGateway on 00. The Reflectors screen shows the DG-ID sent and "(channel)" when it is the channel's.
- **Share GPS**: your position in DMR calls (GPS Info), D-STAR transmissions (D-PRS), M17 transmissions (GNSS in the LSF) and C4FM transmissions (in the DN data channel, as a Yaesu sends it: an FT5D, FTM-400 or WIRES-X shows where you are). A C4FM talker's position shows on the home screen (distance and direction), and on the compass `5` follows the last talker heard with a position (C4FM, D-STAR, DMR, M17), as the FT5DE's real-time navigation.
- **APRS frequency**: *Settings > APRS* > AFSK 1200: the presets, or **Custom** to type any 2 m frequency in kHz (144630 = 144.630 MHz, as in India); the row shows it.
- **Audio**: lost frames are filled with the last good one, quieter each time (DMR, M17, P25, NXDN, C4FM, D-STAR); the voice is filtered to 250 Hz – 3.5 kHz and brought to an even level; after a gap in a call the radio waits a little longer before playing (Radio check shows *gaps* and the margin it learned).
- **P25 Phase 2 (TDMA)**: with *DV > P25 trunking* on, a call granted on a two-slot channel is followed as the Phase 1 ones are: the radio goes to its carrier and its slot, and the screen shows the talk group and the caller. The voice plays through the Baofeng codec (DMR's); without it installed the call is not followed and the screen says *Phase 2: can't follow*. Receive only and no keys: an encrypted call is not heard. Checked with a modeled signal on the PC; not yet with a real network.
- **MESSAGES** (envelope tile, a red badge with the new ones): **Inbox** (everything received as text, newest first: APRS messages and bulletins, POCSAG and FLEX pages, DMR texts, WaveX texts, D-STAR and M17 text messages; OK reads it with its date and time, # opens it in its app; the last 16 kept, also over power-off, read or not), APRS messages, Pager RX (POCSAG and FLEX, receive only), Text (DMR and WaveX texts) and Chats (the DMR texts as conversations, one per person or talk group: bubbles with Sending / Sent / Not sent, + New message to pick the destination by typing the number; kept in RAM). Back returns to MESSAGES.
- **Messaging types** (overview). **Text**: APRS (messages with ack and retries, BLN bulletins, group messages G1-G5 sent once without ack, 8 standard texts, emergency EAI, D-PRS listen); DMR TMS (private and talk-group, as conversations in *Chats*, in Standard, ETSI or Motorola TMS format, plus radio check, call alert and private-call request); WaveX texts (450 bit/s FSK with WaveX UV-32 / AR-5RM radios). **Image**: SSDV and SSTV (send with `#` and receive; see §15). **Position**: DMR GPS and APRS beacons. **Pager (receive only)**: POCSAG and FLEX. On **M17** only the META text of the received call is shown (it does not compose texts).
- **Message and missed-call window**: a DMR text opens a window over any screen and lights it. It shows who sent it (callsign from the ID database, and the ID) and the text, and stays until a key: **OK** reads it in the Inbox, **#** calls back (the Call app), **Back** closes it. A DMR **private call to your ID** opens a "PRIVATE CALL" window. If you don't talk within 30 s after it ends, it becomes **MISSED CALL**: kept in the Inbox with its time (kind "Call"), with the count of missed calls, and # calls back. Settings > Display & sound > **Msg window**: *DMR, calls* (to start), *All* (every message in the Inbox: APRS, pages, WaveX, D-STAR, M17), *Off*, or either of the first two *silent* (no chime). The envelope on the status bar and the red badge on MESSAGES stay until the messages are read.
- In SSB (USB/LSB; **SK2** cycles DSB/USB/LSB), Settings > **SSB offset** sets the carrier offset (1500/1200/1000/800/500/0 Hz; **0 Hz** puts the carrier on the dial). **Analog receive** (experimental): Settings > Channel > **SSB filter** and **AM filter** (1.7 kHz as before, 2.5 or 3.0 kHz: fuller speech), Settings > FM > **FM narrow** (6.25 kHz for crowded or weak channels) and **RX DSP**: Off (as before), Clean (voice filter and even level; in CW a narrow 700 Hz filter), + Notch (steady whistles out), + NR (less hiss), Notch+NR. With RX DSP on the audio comes about 80 ms later.
- **More DSP** (with RX DSP on; experimental, measured only with signals generated on the PC): RX DSP > **+ NR2** and **Notch+NR2**, spectral noise reduction (each frequency lowered by how far it stands above the noise estimated there; in the test, noise alone 15 dB down and a simulated voice 6 dB cleaner; it delays the audio 32 ms and takes a steady note for noise); Settings > CW > **CW filter** (50, 100, 150, 250, 350 or 500 Hz; default 250) and **CW pitch** (300 to 1000 Hz in 50 Hz steps, default 700; it changes the receive offset in CW too); Settings > FM > **DSP AGC** (in AM, SSB and CW it evens weak and strong stations, x0.25 to x16) and **Blanker** (takes out clicks and ignition pulses up to 1.5 ms long). In AM with the 8.33 kHz step the voice filter becomes 300–2500 Hz. The RX AGC setting that was there still acts after it.
- **M17 positions**: an M17 radio that sends its GNSS (OpenRTX) shows on the APRS list as heard by M17, with its text message as the comment.

<img src="../img/reflectors.png" width="200" alt="Reflectors">

**DV > Reflectors** on a digital channel:

| Mode | How |
|---|---|
| D-STAR | P1/P2 REF / XRF / DCS, digits the number (the lettered ones, DCSCAT, REFJPN..., after 999), OK link; unlink, info, echo. The list joins DStarGateway's and PA7LIM's (BlueDV) |
| M17 | P1/P2 M17- / URF, type, OK link; UNLINK, INFO, ECHO. Note: G4KLX's MMDVM modem firmware (the one for repeater boards) has had no M17 since August 2025; a repeater or hotspot updated with it does not pass M17 |
| YSF | WIRES-X rooms (the **WIRES-X** tile on the app screen): P1 all rooms, P2 FCS rooms, OK connects; or three digits and `#` for an FCS room (290 → FCS00290, sent as DTMF), five digits and `#` a room ID, `*` off |
| P25 / NXDN | the talk group is the reflector; 9999 unlinks, 10 parrot |
| DMR | As G4KLX's DMRGateway (Pi-Star) takes them. **BrandMeister / TGIF**: *Unlink TGs* (private call 4000), *TG status* (5000), *Parrot* (9990). **DMR+**: type 4001-4999, OK links; *DMR+ status*, *DMR+ unlink*; *Gateway prefix* (DMRGateway's PCRewrite: 8 sends 84370). Talk on **TG9, TS2**. **XLX** (DMRGateway's [XLX Network], Base 64000): *XLX reflector* (type 950: a private call to 68950), then *XLX module* (A-Z: 64001-64026), *XLX status* (65000, a voice prompt), *XLX unlink* (64000). Talk on **TG 6**, on the XLX slot of the gateway (TS1 in its .ini; a simplex hotspot works on TS2) |

**NXDN (2.0.7).** Without its own NXDN ID (Contacts) the radio does not transmit on NXDN: "Set your NXDN ID (Contacts)". Each NXDN channel has its talk group (Talk group, 1-65535; 0: the radio's) and its **RAN** (the row that is Color code on DMR; 1-63): the one sent and the only one that opens the speaker; a call with another RAN is shown "(not ours)" and stays silent. RAN 0 ("Radio's"): the radio's is sent and any is heard. On the VFO, the radio's talk group and RAN.

**70 cm, Region 1 (2.0.7).** With ARS the VFO puts -1.6 MHz on the repeater outputs 434.600-434.9875 (besides -7.6 MHz on 438.650-439.425 and +1.6 MHz on 430.025-430.375); a -2 MHz repeater: Offset > Custom. No width limit on 70 cm (2.0.9; 2.0.7 and 2.0.8 put 12 kHz there in error).

## 12. Distress beacons (406 MHz)

<img src="../img/b406_list.png" width="200" alt="406 MHz beacons"> <img src="../img/b406_card.png" width="200" alt="A beacon's card">

**406 MHz distress beacons.** The decoder runs in the background on 406.031 MHz (P1/P2: 406.025 / 406.037). An alert opens its card (red; self-tests grey): OK the beacon's card (Hex ID, protocol, MMSI, position, distance and bearing); OK again GO TO; `*` the **121.5 MHz homing** with a big signal bar and its peak (`0` resets the peak). A real alert also opens the alert window. Receive only.

> If you hear a real distress beacon, tell the rescue authorities (MRCC / JRCC, 112). Do not rely on this receiver for safety.

## 13. Marine DSC

<img src="../img/dsc_list.png" width="200" alt="DSC list"> <img src="../img/dsc_card.png" width="200" alt="A DSC call"> <img src="../img/dsc_alert.png" width="200" alt="DSC distress alert">

**Marine DSC.** The channel-70 decoder (156.525 MHz) runs in the background; a call opens its card (distress red, urgency orange, safety yellow) with the call log.

| Key | Does |
|---|---|
| OK | the call's card |
| `#` in the list | your MMSIs (two; OK saves, then the second) |
| `#` on a call or alert | listen on the proposed channel (16 for distress / urgency without one) |
| `*` | Auto channel On / Off |
| Back on a channel | back to channel 70 |

A call to your MMSI, or an area call covering you, opens *DSC CALL FOR YOU*. With Auto channel on, the radio goes to the proposed channel by itself for a call for you or a distress; after 5 minutes without signal it returns to channel 70.

**Receive only.** PTT does nothing on channel 70 or on the channel you listen to: the DM-32 is not a type-approved marine radio. Never use it instead of the ship's DSC radio.

### Marine CH: the marine channels

The **MARINE** app opens **straight** into the maritime (sea-walkie) mode on channel 16, with the DSC/EPIRB watch on side B; there is no sub-menu. On the home screen (as the approved preview): the big channel with its role and frequency, group · VFO · power on top, the **B WATCH** card and the native S-meter. **Up / Down** go from channel to channel, **✱** cycles the side-B watch (CH 16 / DSC 70 / EPIRB 406 / AIS / tri), **P1 / P2** set the squelch (with an on-screen note; P1 down to 0 = open) and **OK** opens the channel list with what each is for (Port, Bridge, On board, SAR, Ship-Ship, Guard 1W), its frequency and the group (INT / USA / CAN) and watch choice. The **DSC** (ch 70) and **406 MHz** beacon decoders run in the background and distress opens its own card; **AIS** is in the APRS list. The **AIR** app (aviation mode) is the same: it opens on the cockpit screen, **✱** selects the 8.33 / 25 kHz step, P1/P2 the squelch and OK opens the category list. OK-hold still opens Settings; **Back** (twice) leaves the mode releasing the guard, and on leaving the **VFO B goes back** to how it was before the app.

| Key | What it does |
|---|---|
| `0` | Channel group: **INT** (ITU Appendix 18, with 1019 / 2019, 1020 / 2020, 1078 / 2078, 1079 / 2079 and the UK marinas' M1 / M2), **USA** and **CAN** (with their simplex 10xx channels and WX 8 to 10). USA to start in Region 2, INT elsewhere |
| `*`, P1, P2 | The watch on side B: CH 16, DSC 70, EPIRB 406, AIS/SART or **TRI 16+09** (channel 16 and channel 9 in turn: tri-watch) |
| `#` | 5 W or 1 W |
| `5` | Marks the channel as a **favourite**, or not (`*` in the list); kept |
| `9` | **Favourites scan** on side A with channel 16 watched on B: on to the next every 0.3 s with nothing heard, 3 s after a signal goes. Any key stops it |

On duplex channels the radio listens on the coast station's frequency and, where transmit is open, sends on the ship's (4.6 MHz below). Channels 11, 12, 14, 87 and 88 are simplex. The 2xxx channels (a coast frequency), the WX ones and 70 are receive only: PTT says "Receive only channel" or "CH 70: DSC only".

<img src="../img/marine_ch.png" width="200" alt="Marine CH"> <img src="../img/dv_modes.png" width="200" alt="DV modes">

## 14. Weather

<img src="../img/weather.png" width="200" alt="Alert area">

Since 2.1.10 Weather is no longer an app on the grid. *Settings > Scan & more > **Weather alert*** (On) guards the NOAA weather channels in the background: every 5 seconds the radio samples the strongest NOAA channel for the 1050 Hz alert tone and a SAME header, and an alert opens the alert screen by itself, over whatever is on screen.

- **Alert area** (*Weather alert* > OK): up to four SAME county codes; with any set, only alerts for them sound. A code ending 000 (036000) is the whole state; a message sent for 000000 is every area. A new event code the radio does not know is shown by its kind (*XYW: New Warning*, Watch, Emergency, Statement) and sounds all the same. 0-9 type, `*` deletes, `#` clears.
- **NOAA channels to listen to**: NOAA 1 to 7 are in the WaveX zone (zone 0) of channels, or tune them on the VFO (162.400–162.550 MHz).
- **APRS weather stations**: in the APRS app, key `3` (filter) until *APRS weather*, nearest first (works anywhere).

## 15. SSTV and SSDV images

**SSTV** app: Martin M1, Scottie S1, Robot 36, PD 120. Tune the frequency, open the app; the radio stays in FM while it is open.

**IMAGES > SSDV**: pictures from the APRS LoRa+ tracker or app (for example an eQSL).

<img src="../img/ssdv.png" width="200" alt="SSDV"> <img src="../../screenshots/aprsplus-eqsl-ssdv.png" width="320" alt="eQSL by SSDV">

P1/P2: the frequency (434.000 MHz or the channel you are on). `*`: 4800 / 2400 Bd. `0`: clear the picture. The picture is drawn as packets arrive and kept in flash.

## 16. Tools

**Tools in groups** (EA7JRS): the *Tools* list is in five groups (Repeater, Measure, GPS, Send, System); the hint names the row's group and `#` / `*` jump to the next or the last. *Tools > **DSP now*** shows on one screen what the receiver is doing now: mode, RX DSP, noise reduction, Notch, DSP AGC, Blanker, the AM filter (with what *Auto* came to), SSB and CW filters, and FM narrow; in brackets what does not act in this mode.

**CW.** All the CW settings are in their own **CW** group now (Settings > **CW**, no longer in Channel): **CW keyer** (Straight, Iambic A, Iambic B), **CW speed** (10 to 30 WPM), **CW paddles** (P1/P2 or SK1/SK2, as they are or reversed; both held at once are both read), **CW weight** (dash/dot ratio 2.5 to 4.5, default 3.0), **CW auto space** (ACS: holds a new character off until a full 3-dit character space, cleaning up loose spacing; elements squeezed within a character are unaffected), **CW break-in** (0.5 to 2 s), **CW sidetone** (Off, Low, Mid, High: the key in the speaker while sending, at the CW pitch row's note), **CW practice** (PTT and the paddles only sound, nothing is sent), **CW filter**, **CW pitch**, **CW offset** (trims the received CW tone to your pitch; the decoder follows the pitch) and **External key**. The first dit or dash goes out whole. At the top of the group, **CW keyer** opens the memory keyer (below).

**Memory keyer (CW keyer).** Settings > CW > **CW keyer**: **four message memories** kept in flash. In Mode CW, **1–4 send** a memory on the air; **OK** edits the picked one (T9 typing, `*` inserts `{CALL}`), and `{CALL}` / `{LOC}` / `{VBAT}` expand on send (callsign, GPS locator, battery), as in the beacon. **Down** opens the CW beacon, fox and ARTS (its sixth text is "Memory n", the picked memory). It was the *Morse* tool before; it now lives in the CW group and is no longer in *Tools*.

**Zero-beat (SPOT and ZIN)** and **key actions:** in Settings > Keys, two new actions can be assigned to SK1/SK2/P1/P2 (press or hold): **CW SPOT** sounds a reference tone at the *CW pitch* to zero-beat a station by ear, and **CW ZIN**, with the VFO in Mode CW, measures the received tone and moves the dial so it lands on the pitch (needs the CW DSP filter on and a signal present).

**Mode CW (A1A)**, experimental: SK1 from FM, then 3 in the Analog list, or Settings > Mode = CW. The radio receives as SSB 700 Hz below the dial, so a carrier on the dial gives a 700 Hz note; the Morse decoder reads it and the home card shows the text and the speed. **PTT is a straight key**: the carrier comes up keyed while you hold it (5 ms soft edges) and stays up 0.8 s after the last element, then the radio listens again. With External key = Straight (Settings > CW), the **accessory PTT** keys CW too: a speaker-mic's PTT, or a key wired PTT-to-ground on the K1 plug (the 3.5 mm jack is Mic/PTT; ground is on the 2.5 mm side). The PTT line is read raw; a speaker-mic that transmits in FM keys here. The memory keyer (Settings > CW > CW keyer), the CW beacon and the fox send A1A too. It transmits only where the IARU band plan has CW (Region 1: 144.000 – 144.400 and 432.000 – 432.400 MHz, not the beacon segments; the CW beacon and the fox are automatic, so not there either). ARTS stays FM. On the bench before the air: how much carrier is left with the key up, the spectrum of the edges, the frequency (Settings > trim). The receiver has no sideband filter: a signal 1.4 kHz away gives the same note.


<img src="../img/tools.png" width="200" alt="Tools"> <img src="../img/dsp_now.png" width="200" alt="DSP now"> <img src="../img/allstarlink.png" width="200" alt="AllStarLink">

| Tool | Use |
|---|---|
| Signal graph | dBm over the last 20 s |
| **Tone scan** | finds the CTCSS / DCS of a signal in 1-2 s; OK keeps it for receive and transmit; `#` DCS inverted. Down: **Pager (2 tones)**, the Yaesu two-tone CTCSS pager (EPCS): your code and the one you call (two of the 50 tones, 05 47 to start); `#` pages, `*` answers with yours; while the page is open your code heard rings (switched every quarter second or slower; how fast Yaesu radios switch is not published: not tried with one) |
| Reverse, Talkaround | on a repeater channel |
| Waypoints | three places, GO TO |
| DTMF dialer | Up / Down: 10 memories (what you type in one is kept), OK sends |
| **SELCALL 5-tone** | 5-tone sequential selective calling. **Up / Down** pick the standard (CCIR, EEA, ZVEI1, ZVEI2, EIA, CCITT, EURO); type the digits (0-9) and **OK** sends them on FM. Incoming sequences are decoded and shown under "Last received". The 0-9 frequencies are standard; the A-F letters and the repeat tone vary between radios (verify on air) |
| Network | the radio on the computer's network |
| Freq counter | strongest transmitter nearby |
| Find channel, Save VFO, Clone to radio, Radio check, About | |

**AllStarLink** (the **ALLSTAR** icon on the app screen; in 2.1.48 it was in *Tools*). AllStarLink is a network of FM nodes and repeaters linked over the internet; each node has a number. The radio does not join the network by itself: you talk on FM to a node within range and send it commands in DTMF.

1. Set an FM channel (or the VFO) to the node's frequency, with its tone and its offset if it is a repeater. The list of nodes with their frequencies is at allstarlink.org (*Node list*).
2. Open the **ALLSTAR** icon. Type the number of the node you want to link to (not the one you come in through).
3. **Up / Down** pick the command; the DTMF text that will go out shows below. **OK** sends it.
4. To finish: *Disconnect* with that same node, or *Disconnect all*.

| Command | DTMF | What the node does |
|---|---|---|
| Connect | `*3` + node | links: you talk and listen |
| Monitor (listen) | `*2` + node | links to listen only |
| Disconnect | `*1` + node | drops that link |
| Status | `*70` | says which nodes it is linked to |
| Say the time | `*81` | says the time (good to check that it hears you) |
| Disconnect all | `*71` | drops every link |

- **P1 / P2** walk the last 8 nodes you sent a command to; they are kept at power off. Typing a digit starts a new number; **Back** deletes.
- **`#`** opens *AllStarLink codes*: the digit after the star of *Connect*, *Monitor* and *Disconnect*. Change it only if the node's owner uses others (**Up / Down** pick which, a digit sets it, `*` goes back to the standard one).
- If the node does not obey: raise *Settings > FM > DTMF lead-in* (the carrier before the first digit), check the tone, and mind that *Status*, *Say the time* and *Disconnect all* may be off or changed on that node.
- On a digital channel the screen says *DTMF needs an FM channel* and sends nothing.

Reflectors and DMR check are in the **DV** tile (see 11); WIRES-X has its own tile.

<img src="../img/tone.png" width="200" alt="Tone"> <img src="../img/morse_beacon.png" width="200" alt="CW beacon">

**CW beacon, fox and ARTS** (CW keyer, Down): Up/Down a row, OK/P1/P2 change. The *Mode* row only **picks** the mode: the radio sends nothing by itself until it is **started with `*`** and *Start ...?* is answered with OK. `*` again stops it, and so does changing the mode. While it runs, the status bar shows **BCN**, **FOX** or **ARTS** in orange. **It runs only with the Morse app open**: leaving the app stops it (and says so), and the radio always powers on with it stopped. `#` sends once; any key stops a transmission.

- **Beacon**: a text every 1-60 minutes with `{CALL}`, `{LOC}` (6-character locator) and `{VBAT}`; dashes at stepped power if chosen. `VVV DE <call> <locator>` is what the APRS LoRa+ tracker and Rotor box read.
- **Fox** (ARDF): MOE, MOI, MOS, MOH or MO5 in its minute of five; MO homing.
- **ARTS**: both radios on the same DCS; IN RANGE / OUT OF RANGE.

It sends a 700 Hz tone on FM, waits for a clear channel, and only on the amateur bands of your region.

**Clock**: the app is gone since 2.0.12 (the stopwatch, the timer and the time typed by hand with it). The time comes from the GPS, or from APRS with no GPS.

## 17. Transmit limits

### Receive and transmit ranges

The DM-32 receives far more than it can transmit. Its power amplifier only covers two bands, and inside them the radio transmits only where the install and your IARU region allow it. Both RF sections (A, FD6818, and B, FD6818B) apply exactly the same checks, always on the **transmit** frequency (with a repeater offset or split, the TX frequency is the one checked, not the one you hear).

| Frequency | Receive | Transmit |
|---|---|---|
| 16 – 136 MHz (HF, CB 27 MHz, 10 m, 6 m, air band) | yes | **no**: the radio has no transmitter there (hardware) |
| 136 – 174 MHz | yes | only the amateur band of your region (2 m) |
| 156.000 – 162.025 MHz (marine VHF) | yes | **no** as it comes (TX range > Ham): not a type-approved marine radio. With TX range > Wide, PTT is open on your own responsibility and licence; never voice on channel 70 nor on the receive-only channels |
| 174 – 400 MHz | yes | **no** (hardware) |
| 400 – 470 MHz | yes | only the amateur band of your region (70 cm) |
| 406.0 – 406.1 MHz (distress beacons) | yes | **never**, in any install |
| 446.0 – 446.2 MHz (PMR446) | yes | **never** in Europe (not amateur) |
| 470 – 740 MHz (1300 with *Wide receive*) | yes, but for 824 – 849 and 869 – 894 MHz (cellular telephones: closed) | **no** (hardware) |

Amateur bands by IARU region: Region 1 144 – 146 and 430 – 440 MHz; Region 2 144 – 148 and 420 – 450 MHz; Region 3 144 – 148 and 430 – 440 MHz. The region comes from Settings > Zones & region > Region, or *Auto* (GPS, last position, time zone). Inside those bands, the IARU band plan can still refuse a mode in a segment ("Band plan: …").

### Why the radio will not transmit

PTT is refused with a message that names the cause. It stays on screen; most are two lines.

| Message | Cause | What to do |
|---|---|---|
| No transmitter below 136 MHz / TX: 136-174, 400-470 MHz | CB, HF, 6 m, air band: outside the power amplifier | Nothing: hardware limit, receive only |
| No transmitter on this frequency / TX: 136-174, 400-470 MHz | 174 – 400 MHz or above 470 MHz | Nothing: hardware limit |
| 406.0-406.1 MHz: distress beacons, never transmitted | The Cospas-Sarsat band | Nothing: never transmitted, in any install |
| Marine VHF: receive only (not a type-approved marine radio) | 156.000 – 162.025 MHz | Use the ship's own marine radio |
| PMR446: receive only (not an amateur band) | 446.0 – 446.2 MHz | Use a PMR446 radio |
| Not amateur in Region n / TX: … | Outside the amateur bands of your region (the second line lists them) | Check Settings > Zones & region > Region |
| Not an amateur band / TX: 144-148, 420-450 MHz | Region not known yet and outside both bands | Set the region, or wait for the GPS |
| Listen-only install (chosen in the installer) | The firmware was installed as listen only | Reinstall with transmit allowed |
| Receive-only channel (no TX frequency set) | The channel in the codeplug has no TX frequency | Give it a TX frequency in the CPS |
| AM is receive only / SSB is receive only | That mode has no transmitter | Change the mode |
| Band plan: … | The mode does not fit the IARU segment | Move to a segment for that mode |
| TX synthesizer did not lock / Try again | The synthesizer did not lock at key-up | Press PTT again; if it repeats, Tools > Radio check counts it |
| Radio chip not locked | The RF section did not start | Turn the radio off and on |

**Only APRS sends by itself.** When the radio sends an APRS frame (a beacon, an ack, a digipeated frame), the LED goes red and the home screen shows **TX APRS** with the frequency it goes out on; on the other screens the status bar's signal icon turns red. The last line of *Tools > Radio check* (**Auto TX**) names the last transmission the radio made without the PTT, where and how long ago: green if it was APRS, orange for anything else (CW beacon, fox, ARTS, the EAI emergency's signals, PTT or frames from the PC).

Automatic transmissions (beacons, digipeater, CW beacon, fox, ARTS, hotspot) also wait while the last 6 minutes hold 3 minutes on the air (50 % duty cycle); PTT and emergencies never wait.

High gives 5 W; Settings > Channel > High power > Full for the PA's top.

## 18. Troubleshooting

| Problem | Try |
|---|---|
| The program does not talk to the radio by CAT | Cable = CAT, 115200 8N1, TS-2000 (model 2014); close the PC page (it uses the same port) |
| Split does not work | send `FR0;FT1;` (Kenwood) or `S 1 VFOB` (rigctl) after setting both frequencies |
| `?;` to `MD1;` | LSB is not available; use USB (`MD2;`) |
| Winlink does not connect | KISS on = Channel; FM channel on the gateway frequency; KISS port 0/1 (not IL2P); check the band plan allows data there |
| No APRS beacon | callsign set, Beacon On, GPS fix, APRS frequency inside a data segment of your region |
| D-RATS sends nothing | D-STAR channel, Cable = D-RATS, channel clear |
| The radio is slow to follow Doppler | normal: it retunes only when the frequency changes; the program should send every 1-2 s |
| No AIS ships | Cable = NMEA out; the receiver at 115200 into the cable; sentences start with `!AIVDM` |
| The plotter shows nothing | Cable = NMEA out; the plotter's port at 115200; NMEA talker = GP for old programs; NMEA waypoints not Off for stations |
| Need logs for a bug report | Cable = Debug log and `py tools\traza.py COM3` (saves the trace and sums it up), or any serial terminal at 115200 |
| I want to check the receiver, the squelch and the GPS without instruments | Cable = Debug log and `py tools\traza.py COM15`, in stretches with a note each: [Sensitivity §3.4](SENSITIVITY.md#34-a-general-check-on-the-cable-without-instruments) |

---

[![PayPal](https://img.shields.io/badge/PayPal-donate-00457C?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs) APRS+ is free; a donation to EA7JRS helps with test radios.
