// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Checks tools/vor.html (reading, choosing and packing) in Node: node tools/test_vor.mjs [out.bin]
// tests/vor/navaids_sample.csv: a few rows of OurAirports' navaids.csv (public domain).
import fs from 'node:fs'; import vm from 'node:vm'; import path from 'node:path'; import url from 'node:url';
const here = path.dirname(url.fileURLToPath(import.meta.url)), html = fs.readFileSync(path.join(here, 'vor.html'), 'utf8');
const ctx = { module: { exports: {} } }; vm.createContext(ctx); vm.runInContext(html.match(/<script id="core">([\s\S]*?)<\/script>/)[1], ctx);
new vm.Script(html.match(/<\/script>\s*<script>([\s\S]*?)<\/script>/)[1]);	// the rest of the page: at least it parses
const V = ctx.module.exports; let n = 0, bad = 0;
const check = (c, m) => { n++; if (!c) bad++; console.log((c ? 'ok   ' : 'FAIL ') + m); };
const text = fs.readFileSync(process.env.NAVAIDS || path.join(here, '../tests/vor/navaids_sample.csv'), 'utf8');
const l = V.read(text), by = i => l.filter(v => v.ident === i && v.cc === 'ES');
check(!by('RUS').length && !by('TAB').length, 'NDB and TACAN left out');
check(by('RES').length === 1 && by('RES')[0].khz === 116850 && Math.abs(by('RES')[0].lat - 41.14381) < 1e-4, "Reus as in ENAIRE's AIP: 116.850");
check(by('VTZ').length === 1 && !by('VJZ').length, 'Torrejon: VTZ, not VJZ');
check(l.filter(v => v.cc === 'ES').length === V.FIX.length && V.FIX.length === 87, "Spain: only the AIP's 87");
check(l.find(v => v.ident === 'CIV').name === 'Chievres', 'accents taken off the names');
const cadiz = [36.53, -6.19];
let c = V.choose(l, ['ES'], cadiz, 0); check(c.list.every(v => v.cc === 'ES') && c.list[0].ident === 'JRZ', 'by country, nearest first: Jerez');
c = V.choose(l, [], cadiz, 110); check(c.list.map(v => v.ident).join() === 'JRZ,VJF,MRN,TNG,SVL', 'every country within 110 km: ' + c.list.map(v => v.ident).join());
c = V.choose(l, ['ES', 'MA'], cadiz, 100); check(c.list.map(v => v.ident).join() === 'JRZ,VJF,MRN,TNG', 'both filters together: Moron is in the AIP');
check(V.choose(Array(3000).fill(0).map((_, i) => ({ ident: 'AAA', cc: 'XX', khz: 110000, lat: i / 100, lon: 0, name: '' })), [], [0, 0], 0).list.length === V.MAX, 'over the room: the nearest ' + V.MAX);
let threw = 0; try { V.read('a,b\n1,2\n'); } catch (e) { threw = 1; } check(threw, 'another file is refused');
const im = V.image(V.choose(l, [], cadiz, 0).list), d = new DataView(im.bytes.buffer);
check(String.fromCharCode(...im.bytes.slice(0, 4)) === 'WXVO' && d.getUint16(4, true) === im.n && im.bytes[8] === 32 && im.bytes.length === im.sectors * 4096, 'the header and whole sectors');
check(String.fromCharCode(...im.bytes.slice(4096, 4099)) === 'JRZ' && d.getUint32(4100, true) === 113000000 && d.getInt32(4108, true) < 0, 'the first record: JRZ 113.000, west');
if (process.argv[2]) fs.writeFileSync(process.argv[2], im.bytes);
console.log(`${n} checks, ${bad} failed`); process.exit(bad ? 1 : 0);
