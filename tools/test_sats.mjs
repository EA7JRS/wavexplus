// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Checks the installer's satellite list (tools/flasher-template.html, <script id="satcore">) in Node:
//   node tools/test_sats.mjs [out.bin]
// tests/sats/orbits_sample.txt: a few satellites as the APRS LoRa+ base gives them, and two as a plain TLE file.
import fs from 'node:fs'; import vm from 'node:vm'; import path from 'node:path'; import url from 'node:url';
const here = path.dirname(url.fileURLToPath(import.meta.url)), html = fs.readFileSync(path.join(here, 'flasher-template.html'), 'utf8');
const ctx = { module: { exports: {} } }; vm.createContext(ctx); vm.runInContext(html.match(/<script id="satcore">([\s\S]*?)<\/script>/)[1], ctx);
new vm.Script(html.match(/<\/script>\s*<script>([\s\S]*?)<\/script>/)[1]);	// the rest of the page: at least it parses
const S = ctx.module.exports; let n = 0, bad = 0;
const check = (c, m) => { n++; if (!c) bad++; console.log((c ? 'ok   ' : 'FAIL ') + m); };
const orb = S.orbits(fs.readFileSync(path.join(here, '../tests/sats/orbits_sample.txt'), 'utf8'));
check(S.LIST.every(s => s.name.length <= 15 && s.note.length <= 10 && s.down && s.up), 'every satellite has both links, a name of 15 and a note of 10 at most');
check(S.LIST.every(s => (s.up >= 144e6 && s.up <= 146e6) || (s.up >= 430e6 && s.up <= 440e6)), 'every uplink is on 2 m or 70 cm: the radio can work them all');
check(S.LIST.filter(s => s.kind === 'aprs').every(s => s.up === s.down && Math.abs(s.up - 145825000) <= 5000), 'the APRS ones are simplex on 145.825');
check(S.LIST.filter(s => s.on).length <= S.MAX && new Set(S.LIST.map(s => s.name)).size === S.LIST.length, 'no more ticked to start than the radio holds; no name twice');
check(S.catnum('1 25544U 98067A   26358.73547471') === 25544 && S.catnum('1 A1101U 26999A   26358.5') === 101101, 'catalog numbers, Alpha-5 too');
check(orb.length === 6 && orb[0].norad === 25544 && orb[0].name === 'ISS (ZARYA)', 'orbits read from the base and from a TLE file: ' + orb.length);
const by = k => S.LIST.find(s => s.name === k);
check(S.orbitOf(by('SO-50'), orb).norad === 27607 && S.orbitOf(by('ISS APRS'), orb).norad === 25544, 'found by catalog number (the ISS for both of its rows)');
check(S.orbitOf(by('SO-131'), orb) && S.orbitOf(by('SO-131'), orb).name === 'UNNE-1B', 'SO-131 found by name, whatever its number');
check(!S.orbitOf(by('NO-44'), orb), 'none for a satellite the file does not have');
const im = S.image(['ISS', 'SO-50', 'ISS APRS', 'NO-44', 'SO-131'], orb), d = new DataView(im.bytes.buffer), rec = k => 16 + 176 * k;
const str = (at, len) => String.fromCharCode(...im.bytes.slice(at, at + len)).replace(/\0+$/, '');
check(im.n === 4 && im.missing.join() === 'NO-44' && im.bytes.length === 4096 && str(0, 4) === 'WXTL' && d.getUint16(4, true) === 4 && im.bytes[8] === 176, 'the sector: four written, NO-44 told as missing');
check(str(rec(0), 15) === 'ISS' && str(rec(0) + 16, 2) === '1 ' && str(rec(0) + 86, 2) === '2 ' && d.getUint32(rec(0) + 156, true) === 437800000 && d.getUint32(rec(0) + 160, true) === 145990000 && d.getUint16(rec(0) + 164, true) === 670, 'the ISS record: 437.800 down, 145.990 up, 67.0 Hz');
check(str(rec(1), 15) === 'SO-50' && str(rec(1) + 166, 10) === '74.4 arms', 'in the list\'s order, with the note');
check(str(rec(3), 15) === 'ISS APRS' && d.getUint32(rec(3) + 156, true) === 145825000 && d.getUint32(rec(3) + 160, true) === 145825000 && str(rec(3) + 166, 10) === 'APRS ARISS', 'the ISS APRS record: 145.825 both ways');
check(S.image(S.LIST.map(s => s.name), orb.concat(S.LIST.map(s => ({ name: '', norad: s.norad, l1: orb[0].l1, l2: orb[0].l2 })))).n === S.MAX, 'never more than the radio holds');
// EA7JRS (26 December 2026): a satellite ticked to start with no orbit anywhere sent every download to AMSAT's site,
// which a web page cannot read (no CORS header): "satellites: AMSAT: Failed to fetch" in the log, each time
check(!by('SO-131').on, 'SO-131, with no orbit published, is not ticked to start');
check(!/fetch\(\s*["']https:\/\/www\.amsat\.org|get\(\s*["']https:\/\/www\.amsat\.org/.test(html), 'the page does not try to read amsat.org itself (it cannot): the daily copy instead');
check(/get\("https:\/\/raw\.githubusercontent\.com\/EA7JRS\/wavexplus\/webdb\/nasabare\.txt"/.test(html), 'AMSAT\'s bulletin comes from the copy in the webdb branch');
if (process.argv[2]) fs.writeFileSync(process.argv[2], im.bytes);
console.log(`${n} checks, ${bad} failed`); process.exit(bad ? 1 : 0);
