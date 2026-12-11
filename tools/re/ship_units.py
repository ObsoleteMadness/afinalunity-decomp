"""Dump the engineering unit templates from STTNG.OVL (see docs/engine/engineering.md).

Usage: python tools/re/ship_units.py build/re/flat.bin   (flat.bin from tools/re/le_loader.py)

Units are 0x9c-byte records: the Enterprise template at 0x162a28 (35 units), the generic ship at
0x163f7c (20). The zone lists are the unit byte offsets that gl_070a96 links into the Enterprise
ship block at +0x28..+0x44, transcribed from the decompile.
"""
import struct, sys
d = open(sys.argv[1], 'rb').read(); B = 0x10000
def rd(va, n): return d[va - B:va - B + n]
def dump(va, count, label):
    print('==', label)
    for i in range(count):
        r = rd(va + i * 0x9c, 0x9c)
        name = r[:0x20].split(b'\0')[0].decode('latin1')
        w = struct.unpack_from('<31i', r, 0x20)
        f = struct.unpack_from('<31f', r, 0x20)
        cells = []
        for k, (x, y) in enumerate(zip(w, f)):
            off = 0x20 + 4 * k
            if x == 0: continue
            if 1e-3 < abs(y) < 1e7 and abs(x) > 0x10000: cells.append(f'{off:x}={y:g}')
            else: cells.append(f'{off:x}={x:#x}' if abs(x) > 999 else f'{off:x}={x}')
        print(f'{i:2d} {name:26s}', ' '.join(cells))
dump(0x162a28, 35, 'enterprise'); dump(0x163f7c, 20, 'generic')
zones = {'+28': [0xd68,0x4e0,0x7ec,0x924,0xb94,0,0xf3c,0xfd8,0x1380,0x141c,0x14b8,0xe04],
 '+2c': [0x9c,0xccc,0x57c,0x888,0x924,0xb94,0xf3c,0xfd8,0x1380,0x141c,0x14b8,0xe04],
 '+30': [0x138,0x1074,0xa5c,0xf3c,0xea0,0x618], '+34': [0x1d4,0x4e0,0x750,0x9c0,0xc30,0x1380],
 '+38': [0x270,0x1110,0xaf8,0xfd8,0xea0,0x618], '+3c': [0x30c,0x618,0x6b4,0x750,0xccc,0xea0,0x141c,0x14b8,0xe04],
 '+40': [0x4e0,0x11ac,0x1248,0x12e4,0x7ec,0x9c0,0xc30,0xf3c,0xfd8,0x1380,0x141c,0x14b8,0xe04],
 '+44': [0x444,0x57c,0xc30,0x9c0,0xf3c,0xfd8,0x1380,0x141c,0x14b8,0xe04]}
for k, v in zones.items(): print('zone', k, [o // 0x9c for o in v])
