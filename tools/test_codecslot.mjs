// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Checks the codec slot the installer writes (tools/flasher-template.html, <script id="codeccore">) in Node:
//   node tools/test_codecslot.mjs
// The codec here is made-up bytes of the real one's size (Baofeng's codec is not part of WAVE-X+): what is checked is
// the slot around it, the three words moved to the flash address, and that a firmware that runs the codec from RAM
// ends up with the very bytes it had with the slot of before.
import fs from 'node:fs'; import vm from 'node:vm'; import path from 'node:path'; import url from 'node:url';
const here = path.dirname(url.fileURLToPath(import.meta.url)), html = fs.readFileSync(path.join(here, 'flasher-template.html'), 'utf8');
const ctx = { module: { exports: {} }, Uint8Array, DataView, String }; vm.createContext(ctx); vm.runInContext(html.match(/<script id="codeccore">([\s\S]*?)<\/script>/)[1], ctx);
const C = ctx.module.exports; let n = 0, bad = 0;
const check = (c, m) => { n++; if (!c) bad++; console.log((c ? 'ok   ' : 'FAIL ') + m); };
const eq = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
let seed = 12345; const rnd = () => (seed = (Math.imul(seed, 1103515245) + 12345) >>> 0) >>> 24;
const code = new Uint8Array(C.CODE_LEN).map(rnd), tables = new Uint8Array(C.TABLE_LEN).map(rnd), cv = new DataView(code.buffer);
const inside = [0x2864, 0xBA78, 0xFFD0];		// where the three words point, inside the code
C.RELOCS.forEach((o, k) => cv.setUint32(o, C.WAS + inside[k], true));
const WINDOW = 0x43A00, RUN = 0x030E8080, TABLE_RAM = 0x18000EB0;
const slot = C.slot(code, tables, 'DM32 NRF 049', TABLE_RAM), v = new DataView(slot.buffer);
const w = k => v.getUint32(8 + 4 * k, true);
check(slot.length === 0x80 + C.CODE_LEN + C.TABLE_LEN && String.fromCharCode(...slot.subarray(0, 8)) === 'WXCODEC1', 'the slot: its mark and its length, ' + slot.length + ' bytes');
check(w(0) === C.CODE_LEN && w(1) === C.TABLE_LEN && w(3) === TABLE_RAM && w(4) === 3 && C.RELOCS.every((o, k) => w(5 + k) === o), 'the header: lengths, the tables\' RAM address, three words to move and where');
check(w(2) === RUN && RUN === C.SLOT + C.HEAD && !(RUN & 3) && !((RUN - C.WAS) & 3), 'the run address is where the code lies in the flash (0x030E8080), a whole number of words from the old one');
check(C.ENTRIES.every((e, k) => w(13 + k) === e) && String.fromCharCode(...slot.subarray(8 + 80, 8 + 80 + 12)) === 'DM32 NRF 049' && slot[8 + 80 + 12] === 0xFF, 'the seven entries and the build tag, where the firmware reads them');
check(C.RELOCS.every((o, k) => v.getUint32(0x80 + o, true) === RUN + inside[k]), 'in the flash the three words point into the code where it lies');
let rest = true; for (let i = 0; i < C.CODE_LEN; i++) if (!C.RELOCS.some(o => i >= o && i < o + 4) && slot[0x80 + i] !== code[i]) rest = false;
check(rest && eq(slot.subarray(0x80 + C.CODE_LEN), tables), 'every other byte of the code, and the tables, as they came');
// a firmware of before (the slot said 0x16CDC and the code was as it came): what it had in RAM
const before = code.slice(), bv = new DataView(before.buffer);
for (const o of C.RELOCS) bv.setUint32(o, (bv.getUint32(o, true) + WINDOW - C.WAS) >>> 0, true);
const ram = C.inRam(slot, WINDOW);
check(eq(ram, before), 'a firmware that copies the codec to RAM gets the very bytes it had with the slot of before');
check(C.RELOCS.every((o, k) => new DataView(ram.buffer).getUint32(o, true) === WINDOW + inside[k]), 'there the three words point into the RAM window');
check(C.slot(code.subarray(1), tables, 'x', TABLE_RAM) === null && C.slot(code, tables.subarray(1), 'x', TABLE_RAM) === null && C.slot(null, tables, 'x', TABLE_RAM) === null, 'a codec or tables of another size: no slot');
const long = C.slot(code, tables, 'A build name that is much too long', TABLE_RAM);
check(long[8 + 80 + 14] === 'A build name th'.charCodeAt(14) && long[8 + 80 + 15] === 0xFF, 'a long build name is cut to 15 characters');
console.log(n + ' checks, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
