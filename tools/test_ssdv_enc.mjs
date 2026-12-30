// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Round-trip test: encode an image with tools/ssdv_enc.mjs, then decode the packets with the firmware's own decoder
// (build/ssdv_dec_harness, built from src/ssdv.c) and check the picture comes back. Proves the installer's encoder
// produces packets the radio decodes.  Run: node tools/test_ssdv_enc.mjs
import { encodeSSDV } from './ssdv_enc.mjs';
import { execFileSync } from 'node:child_process';
import { writeFileSync, readFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

let fails = 0;
function check(ok, msg) { console.log((ok ? 'ok   ' : 'FAIL ') + msg); if (!ok) fails++; }

// a test image: a sky gradient, a sun, a red box, a grey ramp (soft gradients + sharp edges), W x H multiples of 16
const W = 64, H = 48;
const rgba = new Uint8ClampedArray(W * H * 4);
for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
  let r = 40 + y * 120 / H, g = 90 + y * 100 / H, b = 230 - y * 60 / H;      // sky
  const dx = x - 46, dy = y - 10; if (dx * dx + dy * dy < 7 * 7) { r = 255; g = 210; b = 40; }  // sun
  if (x > 8 && x < 26 && y > 28 && y < 44) { r = 200; g = 60; b = 50; }      // red box
  if (y >= 44) { const v = x * 255 / (W - 1); r = g = b = v; }                // grey ramp
  const i = 4 * (y * W + x); rgba[i] = r; rgba[i + 1] = g; rgba[i + 2] = b; rgba[i + 3] = 255;
}

for (const quality of [2, 4, 6]) {
  const pkts = encodeSSDV(rgba, W, H, { callsign: 'EA7JRS', imageId: 1, quality });
  check(pkts.length > 0, `q${quality}: produced ${pkts.length} packets`);
  // every packet is 256 bytes, 0x55 0x66, width/height in the header
  let hdrOk = pkts.every(p => p.length === 256 && p[0] === 0x55 && p[1] === 0x66 && p[9] === W / 16 && p[10] === H / 16);
  check(hdrOk, `q${quality}: packet headers (sync, type, size)`);

  const bin = join(tmpdir(), `ssdv_q${quality}.bin`), ppm = join(tmpdir(), `ssdv_q${quality}.ppm`);
  writeFileSync(bin, Buffer.concat(pkts.map(p => Buffer.from(p))));
  let log = '';
  try { log = execFileSync('./build/ssdv_dec_harness', [bin, ppm], { encoding: 'utf8', stdio: ['ignore', 'ignore', 'pipe'] }); }
  catch (e) { log = (e.stderr || '') + (e.message || ''); }

  // read the PPM and compare to the source
  const buf = readFileSync(ppm);
  const m = /^P6\s+(\d+)\s+(\d+)\s+255\s/.exec(buf.toString('latin1', 0, 40));
  check(!!m && +m[1] === W && +m[2] === H, `q${quality}: decoded ${m ? m[1] + 'x' + m[2] : '?'} back to the firmware decoder`);
  if (m) {
    const off = buf.indexOf('255\n') + 4, px = buf.subarray(off);
    let sum = 0, cnt = 0;
    for (let i = 0; i < W * H; i++) {
      sum += Math.abs(px[3 * i] - rgba[4 * i]) + Math.abs(px[3 * i + 1] - rgba[4 * i + 1]) + Math.abs(px[3 * i + 2] - rgba[4 * i + 2]);
      cnt += 3;
    }
    const mean = sum / cnt;
    // lossy JPEG: higher quality -> lower error. q6 should be tight, q2 coarse.
    const limit = quality >= 6 ? 12 : quality >= 4 ? 20 : 35;
    check(mean < limit, `q${quality}: mean pixel error ${mean.toFixed(1)} < ${limit}`);
  }
}

console.log(fails ? `ssdv_enc: ${fails} FAILED` : 'ssdv_enc: all passed');
process.exit(fails ? 1 : 0);
