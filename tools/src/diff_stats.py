"""Which instruction differences are most common between src/ and STTNG.OVL?  Shows which source forms to look at next.

For every indexed function that compiles but differs: align the normalized instruction streams (difflib) and count each replaced, deleted and
inserted run, with registers kept, stack offsets and immediates masked (`[ebp-N]` -> `[ebp-*]`, numbers -> `#`).  Weighted by run length.
  python tools/src/diff_stats.py [--top 40] [module.cpp ...]          [asm]
  python tools/src/diff_stats.py --func NAME [module.cpp]           aligned original / recompiled listing of one function"""
import argparse, collections, pathlib, re, sys, tempfile
R = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(R / "tools/src")); sys.path.insert(0, str(R / "tools/re"))
import verify_trek as V, le_loader
from difflib import SequenceMatcher

def norm_tokens(code):
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.skipdata = True        # Watcom puts switch jump tables inside the code: keep decoding past them
    out = []
    for x in md.disasm(bytes(code), 0):
        if x.mnemonic.startswith("j") or x.mnemonic == "call":
            out.append(x.mnemonic); continue
        ops = re.sub(r"0x[0-9a-f]+|\b\d+\b", "#", x.op_str)
        out.append(f"{x.mnemonic} {ops}".strip())
    return out

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("modules", nargs="*")
    ap.add_argument("--top", type=int, default=40)
    ap.add_argument("--func")
    args = ap.parse_args()
    class A: pass
    a = A(); a.modules = args.modules; a.show = None
    import argparse as _a
    modules = V.select_modules(_a.ArgumentParser(), a)
    le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL")); fixes = set(le.fix)
    sizes = {int(l.split("\t")[0], 16): int(l.split("\t")[1]) for l in (R / "tools/re/tables/funcs.tsv").read_text().splitlines()}
    rep = collections.Counter(); ex = {}
    with tempfile.TemporaryDirectory(dir=R / "build/w10") as tmp:
        obj = pathlib.Path(tmp) / "m.obj"
        for f, names in modules.items():
            ok, log = V.compile_obj(R / "src" / f, obj)
            if not ok:
                continue
            text, mask = V.omf_text(obj); fl = V.disasm_funcs(obj)
            for k, (off, nm) in enumerate(fl):
                if nm not in names or (args.func and nm != args.func):
                    continue
                end = fl[k + 1][0] if k + 1 < len(fl) else len(text)
                va = names[nm]; osz = sizes.get(va, 0)
                o, m = V.normalize(va, le.read(va, osz), fixes, off, text[off:end], mask)
                if o == m:
                    continue
                ta, tb = norm_tokens(o), norm_tokens(m)
                if args.func:
                    for op, i1, i2, j1, j2 in SequenceMatcher(None, ta, tb, autojunk=False).get_opcodes():
                        for k2 in range(max(i2 - i1, j2 - j1)):
                            l = ta[i1 + k2] if i1 + k2 < i2 else ""
                            r = tb[j1 + k2] if j1 + k2 < j2 else ""
                            print("%s %-44s | %s" % (" " if op == "equal" else "*", l, r))
                    continue
                for op, i1, i2, j1, j2 in SequenceMatcher(None, ta, tb, autojunk=False).get_opcodes():
                    if op == "equal":
                        continue
                    key = (op, " ; ".join(ta[i1:i2][:3]), " ; ".join(tb[j1:j2][:3]))
                    rep[key] += max(i2 - i1, j2 - j1)
                    ex.setdefault(key, f"{f}:{nm}")
            obj.unlink(missing_ok=True)
    for (op, a_, b_), n in rep.most_common(args.top):
        print(f"{n:6d} {op:8} ORIG[{a_[:60]}]  MINE[{b_[:60]}]  e.g. {ex[(op, a_, b_)]}")

if __name__ == "__main__":
    main()
