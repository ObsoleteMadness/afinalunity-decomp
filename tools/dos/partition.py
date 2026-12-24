#!/usr/bin/env python3
"""Split the decompiled STTNG.OVL into one file per original C++ source file.

The Watcom build passes `__FILE__` ("..\\newobj\\converse.cpp") to its allocator and error calls, and each translation unit's
constants are contiguous in the data object in link order. So a function belongs to the module named by the __FILE__ strings it
references, and functions without one are placed by the other constants they reference, constrained so that modules stay
contiguous and in link order (dynamic programming over the function list).

  python -I tools/dos/partition.py      (needs build/dos/{funcs.tsv,all.cpp,classes.h} from tools/re/ReconstructClasses.java;
                                  tools/dos/decompile.py runs the whole pipeline)
      -> build/dos/modules/<dir>/<module>.cpp     (original file names; content is Ghidra's C pseudocode; gitignored)
      -> build/dos/func_modules.tsv     addr, module, name, evidence (file|data|order)
"""
import bisect, collections, pathlib, re, shutil, sys

R = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(R / 'tools/re'))
import le_loader  # noqa: E402

B = R / 'build/dos'
FILE_RE = re.compile(r'^\.\.\\([a-z0-9_]+)\\([A-Za-z0-9_.]+)\.cpp$')
CONST_LO, CONST_HI = 0xf0000, 0x104000     # string/constant part of the data object
RUNTIME_LO = 0xb0a00                       # Watcom C runtime starts here (sprintf 0xb0b03, fopen 0xb0d1e) [dec]


DOXYFILE = """PROJECT_NAME = "STTNG.OVL (A Final Unity, DOS) decompiled"
INPUT = .
RECURSIVE = YES
FILE_PATTERNS = *.cpp *.h
OUTPUT_DIRECTORY = ../build/doxygen/dos
EXTRACT_ALL = YES
GENERATE_LATEX = NO
INCLUDE_PATH = .
"""


def labels():
    """tools/re/labels.txt as {VA: (name, note)}."""
    out = {}
    for line in open(R / 'tools/re/labels.txt'):
        q = line.split('#')[0].split()
        if len(q) >= 2:
            note = line.split('#', 1)[1].strip() if '#' in line else ''
            out[int(q[0], 16)] = (q[1], note)
    return out


def main():
    le = le_loader.LE(str(R / 'original/stunity/cd/STTNGINS/STTNG.OVL'))
    funcs = sorted((int(a, 16), int(s), n) for a, s, n in (l.rstrip('\n').split('\t') for l in open(B / 'funcs.tsv')))
    starts = [f[0] for f in funcs]
    frefs = [collections.Counter() for _ in funcs]    # module -> __FILE__ references
    drefs = [[] for _ in funcs]                       # constant addresses
    where = collections.defaultdict(list)             # module -> VAs of its __FILE__ strings
    dirs = {}
    for src, tgt in le.fix.items():
        k = bisect.bisect_right(starts, src) - 1
        if k < 0 or src >= CONST_LO or not CONST_LO <= tgt < CONST_HI:
            continue
        m = FILE_RE.match(le.cstr(tgt) or '')
        if m:
            dirs[m.group(2)] = m.group(1)
            frefs[k][m.group(2)] += 1
            where[m.group(2)].append(tgt)
        else:
            drefs[k].append(tgt)
    mods = sorted(where, key=lambda m: min(where[m]))
    # constant ranges: split the gap between neighbouring modules' __FILE__ strings
    bounds = [(max(where[a]) + min(where[b])) // 2 for a, b in zip(mods, mods[1:])]
    n_game = bisect.bisect_left(starts, RUNTIME_LO)
    M = len(mods)
    votes = []
    for k in range(n_game):
        c = collections.Counter()
        for m, n in frefs[k].items():
            c[mods.index(m)] += 20 * n
        for t in drefs[k]:
            c[bisect.bisect_right(bounds, t)] += 1
        votes.append(c)
    # a hand label named <module>_<what> is stronger evidence than a lone constant reference
    hand = labels()
    for k in range(n_game):
        nm = hand.get(starts[k], ('',))[0]
        pre = nm.split('_')[0]
        for j, m in enumerate(mods):
            if pre and m.split('.')[0] == pre:
                votes[k][j] += 40
    prev = [0] * M
    back = []
    for i in range(n_game):
        tot = sum(votes[i].values())
        cur, bk = [0] * M, [0] * M
        best, bj = prev[0], 0
        for j in range(M):
            if prev[j] < best:
                best, bj = prev[j], j
            cur[j] = best + tot - votes[i].get(j, 0)
            bk[j] = bj
        prev = cur
        back.append(bk)
    j = min(range(M), key=lambda x: prev[x])
    assign = [None] * n_game
    for i in range(n_game - 1, -1, -1):
        assign[i] = mods[j]
        j = back[i][j]

    lab = labels()
    body, owner = {}, {}
    for blk in re.split(r'^//==== ', (B / 'all.cpp').read_text('utf-8'), flags=re.M)[1:]:
        head, _, rest = blk.partition('\n')
        va, name = head.split(None, 1)
        body[int(va, 16)] = rest
        if '::' in name:
            owner[int(va, 16)] = name.split('::')[0]      # member function of a recovered class
    rename = {}
    for k, (a, sz, n) in enumerate(funcs):
        mod = assign[k] if k < n_game else 'runtime'
        new = lab[a][0] if a in lab else ('%s_%05x' % (mod.replace('.', '_'), a) if n.startswith(('FUN_', 'thunk_FUN')) else n)
        rename[n] = new
    pat = re.compile(r'\b(?:thunk_)?FUN_[0-9a-f]{8}\b')
    sub = lambda t: pat.sub(lambda m: rename.get(m.group(0), m.group(0)), t)

    out = B / 'modules'
    if out.exists():
        shutil.rmtree(out, ignore_errors=True)
    by = collections.defaultdict(list)
    table = []
    for k in range(n_game):
        a, sz, n = funcs[k]
        ev = 'file' if assign[k] in frefs[k] else ('data' if votes[k].get(mods.index(assign[k])) else 'order')
        by[assign[k]].append(k)
        table.append('%x\t%s\t%s\t%s' % (a, assign[k], rename[n], ev))
    for m in mods:
        ks = by.get(m, [])
        p = out / dirs[m] / (m + '.cpp')
        p.parent.mkdir(parents=True, exist_ok=True)
        with open(p, 'w', encoding='utf-8') as f:
            f.write('/** @file %s.cpp\n *  @brief %s\\%s.cpp of STTNG.OVL (DOS build), decompiled by Ghidra: %d functions.\n'
                    ' *  Module boundaries come from __FILE__ and constant references; see tools/dos/partition.py. */\n\n'
                    '#include "classes.h"\n\n' % (m, dirs[m], m, len(ks)))
            for k in ks:
                a, sz, n = funcs[k]
                note = lab.get(a, ('', ''))[1].replace('*/', '* /')
                rel = ' *  @relates %s\n' % owner[a] if a in owner else ''
                f.write('/** @brief %s\n%s *  @note DOS VA 0x%05x, %d bytes. */\n' % (note or '(not yet identified)', rel, a, sz))
                f.write(sub(body.get(a, '// missing\n')).rstrip() + '\n\n')
    shutil.copy(B / 'classes.h', out / 'classes.h')
    (out / 'Doxyfile').write_text(DOXYFILE, encoding='utf-8')
    (B / 'func_modules.tsv').write_text('\n'.join(table) + '\n', encoding='utf-8')
    print('%d functions, %d modules' % (n_game, len(by)))
    for m in mods:
        ks = by.get(m, [])
        if ks:
            print('  %-10s %-10s %4d  %05x-%05x  (%d with __FILE__)' % (dirs[m], m, len(ks), funcs[ks[0]][0], funcs[ks[-1]][0],
                                                               sum(1 for k in ks if m in frefs[k])))


if __name__ == '__main__':
    main()
