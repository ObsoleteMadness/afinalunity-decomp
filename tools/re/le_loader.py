"""Minimal LE (DOS/4GW bound Watcom) loader for STTNG.OVL / PLAYER.OVL / MEMCHECK.OVL.

Maps both objects at their preferred base and applies the internal 32-bit fixups, so every
address in docs/sttng_ovl_internals.md can be reproduced.  The data-page offset in a bound
Watcom executable is relative to the *inner* MZ (the one whose e_lfanew points at the LE
header, 0x352a4 in STTNG.OVL), not to the start of the file.

  python -I tools/re/le_loader.py <file.OVL> <outdir>
      -> <outdir>/flat.bin   image from 0x10000 (import into Ghidra: BinaryLoader,
                             base 0x10000, x86:LE:32:default)
         <outdir>/funcs.txt  function seeds (E8 call targets found by linear sweep + fn pointers)
         <outdir>/strings.txt  NUL-terminated strings in the data object with their VA
"""
import struct, sys


class LE:
    def __init__(self, path):
        d = open(path, 'rb').read()
        self.raw = d
        # bound DOS/4GW: stub MZ + inner MZ; the first LE signature is the real header
        h = d.find(b'LE\x00\x00')
        self.h = h
        u = lambda o: struct.unpack_from('<I', d, h + o)[0]
        self.pgsz = u(0x28); self.lastpg = u(0x2c); self.npages = u(0x14)
        self.eip_obj, self.eip = u(0x18), u(0x1c)
        objtab, nobj = h + u(0x40), u(0x44)
        pgmap = h + u(0x48)
        fpt, frt = h + u(0x68), h + u(0x6c)
        # Watcom bound exe: data-page offset is relative to the inner MZ whose e_lfanew -> LE
        inner = [p for p in range(0, h, 2) if d[p:p+2] == b'MZ' and p + struct.unpack_from('<I', d, p + 0x3c)[0] == h]
        self.inner = inner[0] if inner else 0
        datapages = u(0x80) + self.inner
        self.objs = []
        for k in range(nobj):
            vs, base, fl, pi, pc, _ = struct.unpack_from('<6I', d, objtab + k * 24)
            self.objs.append(dict(vsize=vs, base=base, flags=fl, pi=pi, pc=pc))
        self.mem = {}
        self.fix = {}  # src addr -> target addr
        for k, o in enumerate(self.objs):
            buf = bytearray(o['pc'] * self.pgsz if o['pc'] * self.pgsz > o['vsize'] else o['vsize'])
            for p in range(o['pc']):
                gp = o['pi'] + p  # 1-based
                # LE page map entry: 3-byte page number (big-endian-ish) + flags
                e = d[pgmap + (gp - 1) * 4: pgmap + gp * 4]
                pnum = (e[0] << 16) | (e[1] << 8) | e[2]
                size = self.lastpg if gp == self.npages else self.pgsz
                off = datapages + (pnum - 1) * self.pgsz
                buf[p * self.pgsz: p * self.pgsz + size] = d[off: off + size]
            o['buf'] = buf
        for k, o in enumerate(self.objs):
            for p in range(o['pc']):
                gp = o['pi'] + p
                a, b = struct.unpack_from('<II', d, fpt + (gp - 1) * 4)
                i = frt + a
                end = frt + b
                while i < end:
                    st, fl = d[i], d[i + 1]; i += 2
                    if st & 0x20:
                        cnt = d[i]; i += 1
                    else:
                        so = struct.unpack_from('<h', d, i)[0]; i += 2
                    if fl & 3 != 0:
                        raise ValueError('non-internal fixup %x' % fl)
                    if fl & 0x40:
                        tobj = struct.unpack_from('<H', d, i)[0]; i += 2
                    else:
                        tobj = d[i]; i += 1
                    t = st & 0xf
                    if t == 2:
                        toff = 0
                    elif fl & 0x10:
                        toff = struct.unpack_from('<I', d, i)[0]; i += 4
                    else:
                        toff = struct.unpack_from('<H', d, i)[0]; i += 2
                    srcs = []
                    if st & 0x20:
                        for _ in range(cnt):
                            srcs.append(struct.unpack_from('<h', d, i)[0]); i += 2
                    else:
                        srcs = [so]
                    tgt = self.objs[tobj - 1]['base'] + toff
                    for s in srcs:
                        pos = p * self.pgsz + s
                        if t == 7 and 0 <= pos <= len(o['buf']) - 4:
                            struct.pack_into('<I', o['buf'], pos, tgt)
                            self.fix[o['base'] + pos] = tgt
                        elif t == 8 and 0 <= pos <= len(o['buf']) - 4:
                            rel = tgt - (o['base'] + pos + 4)
                            struct.pack_into('<i', o['buf'], pos, rel)
                            self.fix[o['base'] + pos] = tgt
        self.entry = self.objs[self.eip_obj - 1]['base'] + self.eip

    def obj_of(self, a):
        for o in self.objs:
            if o['base'] <= a < o['base'] + len(o['buf']):
                return o
        return None

    def read(self, a, n):
        o = self.obj_of(a)
        return bytes(o['buf'][a - o['base']: a - o['base'] + n])

    def cstr(self, a, mx=200):
        o = self.obj_of(a)
        if not o: return None
        b = o['buf'][a - o['base']: a - o['base'] + mx]
        z = b.find(b'\0')
        return bytes(b[:z if z >= 0 else mx]).decode('latin1')


def strings(le, minlen=4):
    o = le.objs[1]; b = o['buf']; res = []; i = 0
    while i < len(b):
        j = i
        while j < len(b) and 32 <= b[j] < 127: j += 1
        if j - i >= minlen and j < len(b) and b[j] == 0:
            res.append((o['base'] + i, bytes(b[i:j]).decode()))
        i = j + 1
    return res


def call_targets(le):
    """Direct call targets from a linear sweep (needs capstone)."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.skipdata = True
    o = le.objs[0]; lo, hi = o['base'], o['base'] + o['vsize']
    t = set()
    for ins in md.disasm(bytes(o['buf'][:o['vsize']]), lo):
        if ins.mnemonic == 'call' and ins.op_str.startswith('0x'):
            a = int(ins.op_str, 16)
            if lo <= a < hi: t.add(a)
    t |= set(v for s, v in le.fix.items() if lo <= v < hi and not (lo <= s < hi))
    t.add(le.entry)
    return sorted(t)


if __name__ == '__main__':
    import os
    le = LE(sys.argv[1])
    out = sys.argv[2] if len(sys.argv) > 2 else '.'
    os.makedirs(out, exist_ok=True)
    lo = min(o['base'] for o in le.objs); hi = max(o['base'] + len(o['buf']) for o in le.objs)
    img = bytearray(hi - lo)
    for o in le.objs: img[o['base'] - lo:o['base'] - lo + len(o['buf'])] = o['buf']
    open(os.path.join(out, 'flat.bin'), 'wb').write(img)
    open(os.path.join(out, 'strings.txt'), 'w').write('\n'.join('%08x %s' % x for x in strings(le)))
    try:
        open(os.path.join(out, 'funcs.txt'), 'w').write('\n'.join('%08x' % a for a in call_targets(le)))
    except ImportError:
        print('capstone not installed: funcs.txt skipped')
    print('entry %x  objects %s  fixups %d  image %x-%x' % (
        le.entry, [(hex(o['base']), hex(o['vsize'])) for o in le.objs], len(le.fix), lo, hi))
