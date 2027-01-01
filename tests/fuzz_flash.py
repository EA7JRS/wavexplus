#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# WAVE-X+ DM-32: what the radio reads from its own flash, damaged on purpose, with the whole interface walked over it
# under the address and undefined-behaviour sanitizers (the simulator tests/asan_ui.py builds). A radio must start and
# work whatever its flash holds: settings from a newer or an older firmware (every saved byte at any value), a
# channel area with counts and numbers that point nowhere, databases whose headers lie, plain noise.
#   python3 tests/fuzz_flash.py [rounds] [seed]        from the tree's top folder; exit code 1 on any finding
import os, random, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import asan_ui as A

ROUNDS = int(sys.argv[1]) if len(sys.argv) > 1 else 6
SEED = int(sys.argv[2]) if len(sys.argv) > 2 else 1
APPS = list(range(0, 26)) + list(range(100, 111)) + list(range(200, 245))
EDGE = [0, 1, 2, 3, 7, 8, 15, 16, 31, 32, 63, 64, 100, 127, 128, 200, 254, 255]

def tour(rng, apps, keys=6):
    """Every app opened and a few keys in each, the home screen on both sides, Settings, receiving and sending."""
    t = ['gps', 'gpsmove', 'mycall', 'aprsdemo', 't:300', 'rx:15', 't:100', 'PTT', 't:200', 'PTTUP', 't:200', 'tap:*', 't:200', 'up', 'down', 'rx:9', 't:100', 'tap:*', 't:200']
    for a in apps:
        t += ['open:%d' % a, 't:300']
        for _ in range(keys): t += [rng.choice(A.KEYS), 't:%d' % rng.choice([40, 150, 600])]
        t += ['back', 'back', 'back', 't:100']
    for g in range(9):                      # Settings: each group, down its rows, a value stepped on each
        t += ['ok', 'p1', 'ok'] + ['down'] * g + ['ok', 't:100']
        for _ in range(14): t += ['ok', 'ok', 'p1', 'down', 't:40']
        t += ['back', 'back', 'back', 't:100']
    t += ['#', 't:3000', '#', 't:200', 'sk1', 't:200', 'sk1', 't:200', 'rx:15', 't:200', 'PTT', 't:300', 'PTTUP', 't:300']
    return t + A.mash(rng, 120)

def poke(rng, heavy):
    """The saved settings at values no menu gives: the edges of a byte, and any byte at all."""
    p = []
    for i in range(24):
        if rng.random() < heavy: p.append('v%d=%d' % (i, rng.choice(EDGE) if rng.random() < 0.6 else rng.randrange(256)))
    for i in range(255):
        if rng.random() < heavy: p.append('x%d=%d' % (i, rng.choice(EDGE) if rng.random() < 0.6 else rng.randrange(256)))
    if rng.random() < 0.5: p.append('f=%d' % rng.choice([0, 1, 2, 255]))
    if rng.random() < 0.3: p.append('d=%d' % rng.choice([0, 1, 16777215, 4294967295]))
    for i in rng.sample(range(64), 6): p.append('m%d=%d' % (i, rng.choice([0, 1, 26965000, 146520000, 999999999, 4294967295])))
    return ','.join(p)

def damaged_channels(rng, good, kind):
    """The channel area: its header's counts, the zones' first and length, the member numbers, the records, the
    receive lists and the talk group names, each pushed out of range; or all of it noise."""
    b = bytearray(open(good, 'rb').read())
    if kind == 0: return bytes(rng.randrange(256) for _ in range(len(b)))
    if kind == 1: b[0:4] = b'WXC1'; b[4:] = bytes(len(b) - 4)                 # the mark, then zeros
    if kind in (2, 6): struct.pack_into('<HH', b, 4, rng.choice([0, 127, 128, 129, 255, 4096, 65535]), rng.choice([0, 1, 3999, 4000, 4001, 65535]))
    if kind in (3, 6):                                                      # zones that point past the lists
        for z in range(128):
            if rng.random() < 0.5: struct.pack_into('<HH', b, 16 + 24 * z + 16, rng.choice([0, 4095, 4096, 65535, rng.randrange(65536)]), rng.choice([0, 1, 4096, 65535, rng.randrange(65536)]))
            if rng.random() < 0.3: b[16 + 24 * z:16 + 24 * z + 16] = bytes(rng.choice([0xFF, 0x80, 0x57, 0x7F]) for _ in range(16))   # names with no end
    if kind in (4, 6):                                                      # members that name records that are not there
        for i in range(0, 2 * 4096, 2):
            if rng.random() < 0.3: struct.pack_into('<H', b, 4096 + i, rng.choice([3999, 4000, 65535, rng.randrange(65536)]))
    if kind in (5, 6):                                                      # records, receive lists and names at random
        for _ in range(400):
            at = rng.randrange(3 * 4096, len(b) - 40); b[at:at + rng.randrange(1, 40)] = bytes(rng.randrange(256) for _ in range(40))[:rng.randrange(1, 40)]
        for z in range(16): b[0xC20 + 56 * z:0xC20 + 56 * z + 56] = bytes(rng.randrange(256) for _ in range(56))
        struct.pack_into('<HH', b, 46 * 4096 + 4, rng.choice([0, 511, 512, 65535]), 16)
    return bytes(b)

def damaged_flash(rng, kind):
    """The data flash below the channel area: every database's mark in place and a header that lies, over noise,
    zeros or an erased flash."""
    n = 0x1000000
    fill = bytes([0xFF]) if kind % 3 == 0 else bytes([0]) if kind % 3 == 1 else None
    b = bytearray(fill * n) if fill else bytearray(rng.randbytes(n))
    def hdr(at, mark, fmt, *vals): b[at:at + 4] = mark; struct.pack_into(fmt, b, at + 4, *vals)
    big = lambda: rng.choice([0, 1, 255, 65535, 0x7FFFFFFF, 0xFFFFFFFF, rng.randrange(1 << 32)])
    hdr(0x800000, b'WXID', '<IB', big(), 24)                                # DMR IDs
    hdr(0xF68000, b'WXTG', '<II', big(), big())                             # talk group names
    hdr(0xFB0000, b'WXTL', '<HHB', big() & 0xFFFF, 0, 176)                  # satellites
    hdr(0xFC0000, b'WXRP', '<IB', big(), rng.choice([32, 48]))              # repeaters
    hdr(0xFF5000, b'WXVO', '<IB', big(), 32)                                # VOR list
    hdr(0x720000, b'WXBI', '<HH', rng.choice([0, 240, 241, 65535]), rng.choice([0, 320, 321, 65535]))   # start-up picture
    hdr(0x770000, b'WXTX', '<HH', rng.choice([0, 240, 65535]), rng.choice([0, 320, 65535]))             # picture to send
    for at in range(0x750000, 0x750000 + 64, 4): struct.pack_into('<I', b, at, big())                   # APRS symbols' header
    for s in range(0xF78000, 0xFC0000, 4096):                               # the track, the SSDV image, APRS, contacts, waypoints...
        if rng.random() < 0.5: b[s:s + 64] = rng.randbytes(64)
    p = os.path.join(A.WORK, 'flash%d.bin' % kind); open(p, 'wb').write(b)
    return p

def main():
    A.build()
    good, _ = A.channel_image()
    rng = random.Random(SEED)
    for r in range(ROUNDS):
        some = rng.sample(APPS, 24)
        # 1. the settings alone, lightly and then every one of them
        for heavy in (0.08, 0.35, 1.0):
            pk = poke(rng, heavy)
            A.run('settings at any value (%d %%), round %d' % (int(heavy * 100), r), tour(rng, some), {'SIM_CH': good, 'SIM_POKE': pk}) or print('    SIM_POKE=' + pk)
        # 2. the channel area
        for kind in range(7):
            p = os.path.join(A.WORK, 'ch%d.bin' % kind); open(p, 'wb').write(damaged_channels(rng, good, kind))
            t = ['gps', 't:300', 'open:4', 't:200'] + ['down', 'ok', 'ok', 't:100', 'up', 'up', 'down', 'rx:15', 't:60', 'PTT', 't:100', 'PTTUP', 'open:4'] * 12 + ['0', 't:300', 'hold:ok', 't:300', 'back', 'back']
            if not A.run('channel area damaged (%d), round %d' % (kind, r), t + tour(rng, some[:10]), {'SIM_CH': p, 'SIM_POKE': 'v1=4,x211=1' if kind & 1 else 'f=0'}):
                os.replace(p, os.path.join(A.TOP, 'build', 'fuzz_flash_ch%d_r%d.bin' % (kind, r)))
        # 3. the databases and the rest of the data flash
        for kind in range(3):
            p = damaged_flash(rng, kind)
            env = {'SIM_FLASH': p, 'SIM_RPT': p + '.rpt', 'SIM_VOR': p + '.vor'}
            img = open(p, 'rb').read()
            open(p + '.rpt', 'wb').write(img[0xFC0000:0xFF0000]); open(p + '.vor', 'wb').write(img[0xFF5000:0xFFF000])
            A.run('data flash damaged (%d), round %d' % (kind, r), tour(rng, APPS, 3), env)
            for f in (p, p + '.rpt', p + '.vor'): os.remove(f)
    print('FAILED: %d' % A.fails if A.fails else 'fuzz_flash: nothing found')
    sys.exit(1 if A.fails else 0)

if __name__ == '__main__':
    main()
