"""Aligned diff of one src/ function against the original STTNG.OVL bytes, with call targets and globals named.

  python tools/src/fdiff.py FILE FUNC [--full | --ctx N]     diff (default: 3 instructions of context)
  python tools/src/fdiff.py FILE                             one line per differing function of FILE, lowest similarity first
Uses verify_trek.py's compiler selection and normalisation. O = original only, M = compiled only.   [asm]"""
import argparse, difflib, pathlib, re, struct, sys, tempfile
R = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(R / "tools/src")); sys.path.insert(0, str(R / "tools")); sys.path.insert(0, str(R / "tools/re"))
import verify_trek as V
import le_loader, capstone

def names_by_va():
    out = {}
    for l in (R / "tools/re/tables/funcs.tsv").read_text().splitlines():
        p = l.split("\t"); out[int(p[0], 16)] = p[2]
    for l in (R / "src/MERGED.tsv").read_text("utf-8").splitlines()[1:]:
        if l.strip():
            p = l.split("\t"); out[int(p[0], 16)] = p[1]
    return out

def insns(code, base=0):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.skipdata = True
    return list(md.disasm(bytes(code), base))

def key(x):
    if x.mnemonic[0] == "j" or x.mnemonic == "call" and x.op_str.startswith("0x"):
        return x.mnemonic
    return f"{x.mnemonic} {x.op_str}"

def sizes_map():
    s = {}
    for f in ("tools/re/tables/funcs.tsv", "tools/src/extra_funcs.tsv"):
        for l in (R / f).read_text().splitlines():
            if l.strip() and not l.startswith("#"):
                va, sz, *_ = l.split("\t")
                if int(sz): s[int(va, 16)] = int(sz)
    return s

def load(f):
    with tempfile.TemporaryDirectory(prefix="fdiff_", dir=R / "build/w10") as t:
        obj = pathlib.Path(t) / "m.obj"
        ok, log = V.compile_obj(V.T / f, obj)
        if not ok or not obj.is_file():
            sys.exit(log)
        text, mask = V.omf_text(obj)
        fl = [(o, n.strip("_")) for o, n in V.omf_publics(obj)] if f.endswith(".c") else V.omf_publics(obj) if f.endswith(".asm") else V.disasm_funcs(obj)
    return text, mask, fl

def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("file"); ap.add_argument("func", nargs="?"); ap.add_argument("--full", action="store_true"); ap.add_argument("--ctx", type=int, default=3)
    a = ap.parse_args()
    le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL")); fixes = set(le.fix); sizes = sizes_map(); nm = names_by_va()
    idx = {}
    for l in (R / "src/MERGED.tsv").read_text("utf-8").splitlines()[1:]:
        if l.strip():
            p = l.split("\t")
            if p[2] == a.file: idx[p[1]] = int(p[0], 16)
    text, mask, fl = load(a.file)
    def pair(f):
        va = idx[f]; k = next(i for i, (o, n) in enumerate(fl) if n == f); off = fl[k][0]
        end = next((o for o, _ in fl[k + 1:] if o > off), len(text)); o = le.read(va, sizes[va]); m = text[off:end]
        pad = len(m) - len(o)
        if 0 < pad <= 3 and (off + len(m)) % 4 == 0 and bytes(m[len(o):]) == le.read(va + len(o), pad): m = m[:len(o)]
        return va, off, o, *V.normalize(va, o, fixes, off, m, mask, not a.file.endswith(".asm"))
    if not a.func:
        rows = []
        for f in idx:
            if not any(n == f for _, n in fl): print("missing", f); continue
            va, off, raw, o, m = pair(f)
            if o != m: rows.append((V.similarity(o, m), len(o), len(m), va, f))
        for s, lo, lm, va, f in sorted(rows): print(f"{s:.4f} orig {lo:5} mine {lm:5} {va:x} {f}")
        return
    va, off, raw, o, m = pair(a.func)
    print(f"{a.func} {va:x}: similarity {V.similarity(o, m):.4f}, orig {len(o)} mine {len(m)} {'EXACT' if o == m else ''}")
    ro = insns(raw, va); A = insns(o); B = insns(m)
    def deco(x):                                  # original side: raw operands with symbols
        s = f"{x.mnemonic} {x.op_str}"
        for h in re.findall(r"0x[0-9a-f]{5,}", x.op_str):
            v = int(h, 16)
            if v in nm: s += f"   ; {nm[v]}"
        for q in range(x.address, x.address + x.size):
            if q in fixes:
                v = struct.unpack("<I", le.read(q, 4))[0]
                if v not in nm and le.obj_of(v) is not None:
                    d = le.read(v, 40).split(b"\0")[0]
                    if len(d) > 3 and all(32 <= c < 127 or c == 10 for c in d): s += f"   ; {d.decode()!r}"
        return s
    tgt = lambda x: x.op_str if x.mnemonic[0] == "j" else ""
    left = [f"{x.address:x} {deco(x)}" for x in ro] if len(ro) == len(A) else [f"{x.address:x} {x.mnemonic} {x.op_str}" for x in A]
    right = [f"{x.address:x} {x.mnemonic} {x.op_str}" for x in B]
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, [key(x) for x in A], [key(x) for x in B], autojunk=False).get_opcodes():
        if tag == "equal":
            n = i2 - i1
            for k in range(n):
                if a.full or k < a.ctx or k >= n - a.ctx: print("   ", left[i1 + k])
                elif k == a.ctx: print("    ...")
        else:
            for x in left[i1:i2]: print("O   ", x)
            for x in right[j1:j2]: print("  M ", x)

if __name__ == "__main__":
    main()
