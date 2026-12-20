#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# EA7JRS brand logo (assets/logo_ea7jrs.png) for the start-up and About screens, in the same picture format as
# logo_wavexplus.h (a palette in RGB565, each row its first lit column, length and those pixels only; dark background
# dropped). Two sizes: MY (150, start-up) and MY_SM (80, About). python3 tools/make_mylogo.py [src.png]
import sys
from PIL import Image, ImageFilter
SRC = sys.argv[1] if len(sys.argv) > 1 else 'assets/logo_ea7jrs.png'
src = Image.open(SRC).convert('RGB')
def to565(cc): return ((cc[0] >> 3) << 11) | ((cc[1] >> 2) << 5) | (cc[2] >> 3)
def build(W):
    h = round(src.height * W / src.width)
    c = src.resize((W, h), Image.LANCZOS).filter(ImageFilter.UnsharpMask(radius=0.8, percent=50, threshold=2))
    px = c.load()
    for y in range(h):
        for x in range(W):
            r, g, b = px[x, y]; v = max(r, g, b); lo = min(r, g, b)
            if v < 55 or (v < 95 and v - lo < 30): px[x, y] = (0, 0, 0)
            elif v < 85: f = (v - 55) / 30.0; px[x, y] = (int(r * f), int(g * f), int(b * f))
    q = c.quantize(colors=255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    pal = q.getpalette()[:768]; ix = q.load()
    x0s, ns, data = [], [], []
    for y in range(h):
        xs = [x for x in range(W) if max(px[x, y]) > 0]
        if not xs: x0s.append(0); ns.append(0); continue
        a0, a1 = xs[0], xs[-1]; x0s.append(a0); ns.append(a1 - a0 + 1); data += [ix[x, y] for x in range(a0, a1 + 1)]
    return W, h, [to565(pal[3*i:3*i+3]) for i in range(len(pal)//3)], x0s, ns, data
with open('src/logo_ea7jrs.h', 'w') as f:
    f.write('// SPDX-License-Identifier: GPL-3.0-or-later\n// Copyright (C) 2026 Manuel - EA7JRS\n')
    f.write('// EA7JRS brand logo for the start-up and About screens, made by tools/make_mylogo.py: do not edit.\n')
    f.write('// A palette (RGB565); row y is <p>_n[y] pixels from column <p>_x0[y], one byte each (dark background not kept)\n')
    f.write('#pragma once\n#include <stdint.h>\n')
    total = 0
    for pre, W in (('my', 150), ('my_sm', 80)):
        w, h, pal, x0s, ns, data = build(W)
        P = pre.upper()
        f.write('#define %s_W %d\n#define %s_H %d\n' % (P, w, P, h))
        f.write('static const uint16_t %s_pal[%d] = {' % (pre, len(pal)))
        for i, v in enumerate(pal): f.write(('\n\t' if i % 16 == 0 else ' ') + '0x%04X,' % v)
        f.write('\n};\n')
        for nm, arr in (('x0', x0s), ('n', ns)):
            f.write('static const uint8_t %s_%s[%d] = {' % (pre, nm, h))
            for i, v in enumerate(arr): f.write(('\n\t' if i % 32 == 0 else '') + '%d,' % v)
            f.write('\n};\n')
        f.write('static const uint8_t %s_px[%d] = {' % (pre, len(data)))
        for i, v in enumerate(data): f.write(('\n\t' if i % 32 == 0 else '') + '%d,' % v)
        f.write('\n};\n')
        total += len(pal)*2 + 2*h + len(data)
        print('%s: %dx%d, %d pixels' % (P, w, h, len(data)))
    print('%d bytes total' % total)
