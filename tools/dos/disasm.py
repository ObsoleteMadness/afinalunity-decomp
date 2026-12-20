#!/usr/bin/env python3
"""Disassemble functions of the flattened STTNG.OVL, annotating calls with labels and data refs with strings.
  python tools/dos/disasm.py <hex VA> [<hex VA> ...]    (needs build/re/flat.bin, tools/re/labels.txt)
"""
import pathlib, re, sys
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
R = pathlib.Path(__file__).resolve().parent.parent.parent
b = (R / 'build/re/flat.bin').read_bytes()
BASE = 0x10000
names = {}
for l in open(R / 'tools/re/labels.txt'):
    q = l.split('#')[0].split()
    if len(q) >= 2: names[int(q[0], 16)] = q[1]

def cstr(va):
    o = va - BASE
    if va < 0xf0000 or o >= len(b): return None
    s = b[o:b.find(b'\0', o)]
    return s.decode('latin1') if 3 < len(s) < 80 and all(32 <= c < 127 or c in (9, 10) for c in s) else None

def main():
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    for arg in sys.argv[1:]:
        a = int(arg, 16); hi = a
        print('==== %x %s' % (a, names.get(a, '')))
        for i in md.disasm(b[a - BASE:a - BASE + 0x4000], a):
            note = ''
            for h in re.findall(r'0x[0-9a-f]{4,}', i.op_str):
                v = int(h, 16)
                if i.mnemonic == 'call' or i.mnemonic[0] == 'j': note = names.get(v, note)
                else: note = ('"%s"' % cstr(v)) if cstr(v) else names.get(v, note)
            print('%x  %-6s %s%s' % (i.address, i.mnemonic, i.op_str, '   ; ' + note if note else ''))
            if i.mnemonic[0] == 'j' and i.op_str.startswith('0x'): hi = max(hi, int(i.op_str, 16))
            if i.mnemonic == 'ret' and i.address >= hi: break

main()
