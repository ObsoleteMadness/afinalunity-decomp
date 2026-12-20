"""libmatch.py: find the object modules of OMF libraries (.lib) and objects (.obj) in STTNG.OVL's code.

Each module's code segments (class CODE) are taken with their fixup sites masked; a segment matches where every other
byte equals the original image.  The match names the original's library functions with their real symbols (PUBDEFs)
and tells which libraries can be linked as they are.

    python tools/src/libmatch.py LIB_OR_OBJ ... [--out build/re/libmatch.tsv] [--min 12]

Output columns: va, size, library, module, segment, unique (1 = one place only), publics (name@offset ...).
<out>_externs.tsv: the address of each external a uniquely matched module refers to (name, va, votes), read from the original's
fixup at the module's fixup site: the runtime's data (__iob, __8087, _IsTable...) and the functions it calls.
"""
import sys, struct, pathlib, argparse
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 're'))
from le_loader import LE

ROOT = pathlib.Path(__file__).resolve().parents[2]


def idx(b, j):
    """OMF index at b[j] -> (value, next j)."""
    if b[j] & 0x80:
        return ((b[j] & 0x7F) << 8) | b[j + 1], j + 2
    return b[j], j + 1


def modules(data):
    """Yield (name, records) per module of an OMF library or object file."""
    i = 0; page = None
    if data[0] == 0xF0:
        page = struct.unpack('<H', data[1:3])[0] + 3
        i = page
    recs = []; name = None
    while i < len(data):
        t = data[i]
        if t == 0xF1:                          # LIBEND: the dictionary follows
            break
        ln = struct.unpack('<H', data[i + 1:i + 3])[0]
        b = data[i + 3:i + 2 + ln]
        if t == 0x80:
            name = b[1:1 + b[0]].decode('latin1'); recs = []
        recs.append((t, b))
        i += 3 + ln
        if t in (0x8A, 0x8B):
            yield name, recs
            recs = []
            if page:
                i = (i + page - 1) // page * page
    if recs:
        yield name, recs


def parse(recs):
    """-> {segname: dict(text=bytearray, mask=set, publics=[(off, name)])} for the CODE segments (COMDATs separately)."""
    lnames = ['']; segs = [None]; out = {}; cur = None; extdefs = ['']
    for t, b in recs:
        if t in (0x8C, 0xB4, 0xB0):            # EXTDEF / LEXTDEF / COMDEF: external names, indexed together
            j = 0
            while j < len(b):
                n = b[j]; extdefs.append(b[j + 1:j + 1 + n].decode('latin1')); j += 1 + n
                _, j = idx(b, j)
                if t == 0xB0:                  # COMDEF: data type + communal length(s)
                    dt = b[j]; j += 1
                    def clen(j):
                        v = b[j]
                        return j + {0x81: 3, 0x84: 4, 0x88: 5}.get(v, 1)
                    j = clen(j)
                    if dt == 0x61: j = clen(j)
        elif t == 0x96:
            j = 0
            while j < len(b):
                n = b[j]; lnames.append(b[j + 1:j + 1 + n].decode('latin1')); j += 1 + n
        elif t in (0x98, 0x99):
            attr = b[0]; j = 1
            if (attr >> 5) == 0: j += 3
            j += 4 if t == 0x99 else 2
            nm, j = idx(b, j); cl, j = idx(b, j)
            segs.append((lnames[nm], lnames[cl]))
        elif t in (0x90, 0x91):
            j = 0
            grp, j = idx(b, j); seg, j = idx(b, j)
            if seg == 0: j += 2
            while j < len(b):
                n = b[j]; nm = b[j + 1:j + 1 + n].decode('latin1'); j += 1 + n
                off = struct.unpack('<I', b[j:j + 4])[0] if t == 0x91 else struct.unpack('<H', b[j:j + 2])[0]
                j += 4 if t == 0x91 else 2
                _, j = idx(b, j)
                if seg and segs[seg] and segs[seg][1] == 'CODE':
                    out.setdefault(segs[seg][0], dict(text=bytearray(), mask=set(), publics=[]))['publics'].append((off, nm))
        elif t in (0xA0, 0xA1):
            seg, j = idx(b, 0)
            off = struct.unpack('<I', b[j:j + 4])[0] if t == 0xA1 else struct.unpack('<H', b[j:j + 2])[0]
            j += 4 if t == 0xA1 else 2
            data = b[j:]
            if segs[seg] and segs[seg][1] == 'CODE':
                s = out.setdefault(segs[seg][0], dict(text=bytearray(), mask=set(), publics=[]))
                if len(s['text']) < off + len(data): s['text'].extend(b'\0' * (off + len(data) - len(s['text'])))
                s['text'][off:off + len(data)] = data
                cur = (s, off)
            else:
                cur = None
        elif t in (0xC2, 0xC3):                # COMDAT: an inline/template function in its own section
            flags, attr, align = b[0], b[1], b[2]; j = 3
            off = struct.unpack('<I', b[j:j + 4])[0] if t == 0xC3 else struct.unpack('<H', b[j:j + 2])[0]
            j += 4 if t == 0xC3 else 2
            _, j = idx(b, j)                       # type
            if (attr & 0x0F) == 0:                 # explicit allocation: base group + segment
                _, j = idx(b, j); sg, j = idx(b, j)
                if sg == 0: j += 2
            nm, j = idx(b, j)
            key = 'COMDAT:' + lnames[nm]
            s = out.setdefault(key, dict(text=bytearray(), mask=set(), publics=[(0, lnames[nm])]))
            data = b[j:]
            if len(s['text']) < off + len(data): s['text'].extend(b'\0' * (off + len(data) - len(s['text'])))
            s['text'][off:off + len(data)] = data
            cur = (s, off)
        elif t in (0xA2, 0xA3):
            cur = None
        elif t in (0x9C, 0x9D) and cur is not None:
            s, base = cur; j = 0
            while j < len(b):
                if b[j] & 0x80:
                    loc = (b[j] << 8) | b[j + 1]; typ = (loc >> 10) & 0xF; o = loc & 0x3FF
                    width = {0: 1, 4: 1, 1: 2, 2: 2, 5: 2, 3: 4, 9: 4, 13: 4, 11: 6}.get(typ, 4)
                    s['mask'].update(range(base + o, base + o + width))
                    j += 2
                    fix = b[j]; j += 1
                    if not (fix & 0x80) and ((fix >> 4) & 7) < 3: _, j = idx(b, j)
                    if not (fix & 0x08):
                        tdat, j = idx(b, j)
                        if (fix & 3) == 2 and typ == 9 and (loc & 0x4000) and tdat < len(extdefs):
                            s.setdefault('extfix', []).append((base + o, extdefs[tdat]))
                    if not (fix & 0x04): j += 4 if t == 0x9D else 2
                else:
                    th = b[j]; j += 1
                    if ((th >> 2) & 7) < 3 or not (th & 0x40) and False: pass
                    method = (th >> 2) & 7
                    if (th & 0x40) == 0 and method < 3: _, j = idx(b, j)   # frame thread
                    elif (th & 0x40) and method < 3: _, j = idx(b, j)      # target thread
    return out


def search(code, base, text, mask, minlen):
    """Offsets (VA) where text matches code at every unmasked byte."""
    n = len(text)
    if n == 0: return []
    runs = []; k = 0
    while k < n:
        if k in mask: k += 1; continue
        e = k
        while e < n and e not in mask: e += 1
        runs.append((e - k, k)); k = e
    if not runs: return []
    L, a = max(runs)
    if n < minlen: return []
    anchor = bytes(text[a:a + L]); hits = []; p = code.find(anchor)
    keep = [i for i in range(n) if i not in mask]
    while p >= 0:
        st = p - a
        if st >= 0 and st + n <= len(code) and all(code[st + i] == text[i] for i in keep):
            hits.append(base + st)
        p = code.find(anchor, p + 1)
    return hits


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('libs', nargs='+'); ap.add_argument('--out', default='build/re/libmatch.tsv')
    ap.add_argument('--min', type=int, default=12)
    ap.add_argument('--split', action='store_true', help='also match each public symbol\'s chunk alone when the segment does not match')
    a = ap.parse_args()
    libs = []
    for x in a.libs:
        libs += [l.strip() for l in open(x[1:]) if l.strip()] if x.startswith('@') else [x]
    a.libs = libs
    le = LE(str(ROOT / 'original/stunity/cd/STTNGINS/STTNG.OVL'))
    o = le.objs[0]; code = bytes(o['buf'][:o['vsize']]); base = o['base']
    rows = []; externs = []
    for lib in a.libs:
        data = pathlib.Path(lib).read_bytes()
        for mname, recs in modules(data):
            try:
                segs = parse(recs)
            except (struct.error, IndexError) as e:
                print('skip %s(%s): %s' % (pathlib.Path(lib).name, mname, e)); continue
            for seg, s in segs.items():
                hits = search(code, base, s['text'], s['mask'], a.min)
                if not hits and a.split:
                    pubs = sorted(s['publics']) + [(len(s['text']), None)]
                    for (off, pn), (nxt, _) in zip(pubs, pubs[1:]):
                        if nxt <= off: continue
                        chunk = s['text'][off:nxt]; cm = {i - off for i in s['mask'] if off <= i < nxt}
                        hh = search(code, base, chunk, cm, a.min)
                        for h in hh:
                            rows.append((h, nxt - off, pathlib.Path(lib).name, mname, seg + ':split', 1 if len(hh) == 1 else 0, '%s@0' % pn))
                if len(hits) == 1:
                    for off, en in s.get('extfix', []):
                        t = le.fix.get(hits[0] + off)
                        if t is not None:      # minus the addend the module stores at the site (e.g. __iob+0x1a)
                            externs.append((en, (t - struct.unpack('<i', bytes(s['text'][off:off + 4]))[0]) & 0xFFFFFFFF, hits[0] + off))
                for h in hits:
                    pubs = ' '.join('%s@%x' % (nm, off) for off, nm in sorted(s['publics']))
                    rows.append((h, len(s['text']), pathlib.Path(lib).name, mname, seg, 1 if len(hits) == 1 else 0, pubs))
    rows.sort()
    out = ROOT / a.out; out.parent.mkdir(parents=True, exist_ok=True)
    with open(out, 'w') as f:
        f.write('va\tsize\tlibrary\tmodule\tsegment\tunique\tpublics\n')
        for r in rows: f.write('%x\t%d\t%s\t%s\t%s\t%d\t%s\n' % r)
    from collections import Counter
    votes = Counter((n, t) for n, t, _ in externs)
    with open(out.with_name(out.stem + '_externs.tsv'), 'w') as f:
        f.write('name\tva\tvotes\n')
        for (n, t), v in sorted(votes.items()): f.write('%s\t%x\t%d\n' % (n, t, v))
    tot = sum(r[1] for r in rows if r[5])
    print('%d matches (%d unique, %d bytes unique) -> %s' % (len(rows), sum(r[5] for r in rows), tot, out))


if __name__ == '__main__':
    main()
