// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Checks how the installer gives the radio its APRS symbols (tools/flasher-template.html, <script id="symcore">) in Node:
//   node tools/test_syms.mjs build/aprs_syms.bin
// The package is the one tools/syms_dump.c writes; the "radio" here is its area of the data flash, 32 sectors.
import fs from 'node:fs'; import vm from 'node:vm'; import path from 'node:path'; import url from 'node:url';
const here = path.dirname(url.fileURLToPath(import.meta.url)), html = fs.readFileSync(path.join(here, 'flasher-template.html'), 'utf8');
const ctx = { module: { exports: {} }, Uint8Array }; vm.createContext(ctx); vm.runInContext(html.match(/<script id="symcore">([\s\S]*?)<\/script>/)[1], ctx);
const S = ctx.module.exports; let n = 0, bad = 0;
const check = (c, m) => { n++; if (!c) bad++; console.log((c ? 'ok   ' : 'FAIL ') + m); };
const pkg = new Uint8Array(fs.readFileSync(process.argv[2]));
const AREA = 32 * 4096, flash = new Uint8Array(AREA).fill(0xFF);
const eq = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
check(S.valid(pkg) && pkg.length <= AREA, 'the package is one the radio takes, and fits its 32 sectors: ' + pkg.length + ' bytes');
check(S.needs(null, pkg) && S.needs(flash.subarray(0, 1024), pkg) && S.needs(new Uint8Array(1024), pkg), 'a radio without symbols (no answer, blank, zeros): they are written');
const plan = S.plan(pkg), secs = Math.ceil(pkg.length / 4096);
check(plan.length === secs + 1 && plan.every(p => p.data.length === 4096 && p.s >= 0 && p.s < 32), 'the plan: ' + plan.length + ' sectors of 4096 bytes, all inside the area');
check(plan[0].s === 0 && plan[0].data.every(v => v === 0xFF) && plan[plan.length - 1].s === 0 && plan.slice(1, -1).every((p, i) => p.s === i + 1), 'the header goes blank first and written last, the pictures in between');
let cut = true;
for (let i = 0; i < plan.length; i++) {		// the write, and what a radio switched off at any point would hold
  flash.set(plan[i].data, plan[i].s * 4096);
  if (i < plan.length - 1 && S.valid(flash.subarray(0, 16))) cut = false;
}
check(cut, 'cut short at any sector: the radio sees no package (never a half set)');
check(eq(flash.subarray(0, pkg.length), pkg) && flash.subarray(pkg.length).every(v => v === 0xFF), 'after the write the area holds the package, byte for byte, and nothing else');
check(!S.needs(flash.subarray(0, 1024), pkg), 'a radio that has this set: nothing is written again');
const other = pkg.slice(); other[9] ^= 0x55;
check(S.needs(other.subarray(0, 1024), pkg), 'a radio with another set (another CRC): written again');
const old = flash.slice(0, 1024); old[6]--;
check(S.needs(old, pkg), 'a radio with another count: written again');
const badp = pkg.slice(); badp[4] = 9;
check(!S.needs(null, badp) && !S.needs(null, new Uint8Array(0)), 'a page built without a package writes nothing');
check(/caps\[13\] & 16/.test(html) && /pcCmd\("y"/.test(html) && /await ensureTgdb\(\); await ensureSyms\(\);/.test(html), 'the page asks the radio whether it knows the command, and does it on connecting');
// the page's own ensureSyms against a radio that answers as port.c does ('N', 'r' area 5, 'y': four parts of 1024, saved on the fourth)
const radio = (caps13, start) => {
  const fl = new Uint8Array(AREA).fill(0xFF); if (start) fl.set(start);
  const sect = new Uint8Array(4096), st = { fl, writes: 0, msgs: [], logs: [] };
  st.pcCmd = async (c, a = []) => {
    if (c === 'N') { const o = new Uint8Array(16); o[13] = caps13; return o; }
    if (c === 'r') { if (a[0] !== 5 || a[3] > 3) throw new Error('bad read'); const at = (a[1] | a[2] << 8) * 4096 + a[3] * 1024; return fl.slice(at, at + 1024); }
    if (c === 'y') { if (a.length !== 3 + 1024) throw new Error('bad write'); const sc = a[0] | a[1] << 8, part = a[2]; if (sc >= 32 || part > 3) throw new Error('bad sector');
      sect.set(a.slice(3), 1024 * part); if (part === 3) { fl.set(sect, sc * 4096); st.writes++; } return new Uint8Array([1]); }
    throw new Error('unknown command ' + c);
  };
  return st;
};
const src = html.match(/async function ensureSyms\(\) \{[\s\S]*?\n\}\n/)[0];
const run = async st => { const c = { SymCore: S, SYMS: pkg, PCR_SYMS: 5, pcCmd: st.pcCmd, pcSt: m => st.msgs.push(m), log: m => st.logs.push(m), performance: { now: () => 0 }, Math, Error, Uint8Array };
  vm.createContext(c); vm.runInContext(src + '\nthis.go = ensureSyms;', c); await c.go(); };
let r = radio(31); await run(r);
check(r.writes === secs + 1 && eq(r.fl.subarray(0, pkg.length), pkg) && r.fl.subarray(pkg.length).every(v => v === 0xFF) && !r.logs.length, 'the page, on a radio without symbols: ' + r.writes + ' sector writes, and the radio holds the package');
const full = r.fl.slice(); r = radio(31, full); await run(r);
check(r.writes === 0 && !r.msgs.length, 'on a radio that has them: nothing written, nothing said');
r = radio(15); await run(r);
check(r.writes === 0 && r.fl.every(v => v === 0xFF), 'on a firmware that keeps its symbols in the program (2.1.20 and before): nothing written');
const stale = full.slice(); stale[8] ^= 1; r = radio(31, stale); await run(r);
check(r.writes === secs + 1 && eq(r.fl.subarray(0, pkg.length), pkg), 'on a radio with another set: written again');
new vm.Script(html.match(/<\/script>\s*<script>([\s\S]*?)<\/script>/)[1]);	// the rest of the page: at least it parses
console.log(n + ' checks, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
