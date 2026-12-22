"""Rename parameters and locals inside single functions of trek/ (the code bytes must not change: verify afterwards).

  python tools/src/rename_locals.py --show FILE        print the functions of FILE that still have decompiler names
  python tools/src/rename_locals.py MAP [--dry]        apply `function old=new old=new ...` lines (`@FILE` lines limit the ones after it)
A new name that already occurs in the function is refused.  The doc comment above the function is renamed too."""
import pathlib, re, sys
R = pathlib.Path(__file__).resolve().parents[2]; sys.path.insert(0, str(R / "tools/src"))
from put_funcs import put_bytes
OLD = re.compile(r"\b(?:param_\d+|local_[0-9a-f]+(?:_\w+)?|[a-z]{1,4}Var\d+\w*|[a-z]*Stack_?[0-9a-f]+|in_[A-Z]\w+|extraout_\w+|unaff_\w+)\b")

def functions(t):
    """(name, start of the doc comment, start, end) of each top-level definition (its closing brace is in column 0)."""
    for m in re.finditer(r"^(?![ \t}{#/*]|extern\b|typedef\b|struct\b|class\b|return\b|else\b)([^\n;={}]*?([\w:~]+)\s*\([^;{}]*\)\s*(?:const\s*)?(?::[^;{}]*)?)\{", t, re.M):
        e = re.search(r"^\}", t[m.end():], re.M)
        if not e: continue
        pre = t[:m.start()].rstrip(); d = m.start()
        if pre.endswith("*/"): d = pre.rfind("/*")
        yield m[2], d, m.start(), m.end() + e.end()

def main():
    if sys.argv[1] == "--show":
        t = (R / "trek" / sys.argv[2]).read_text("utf-8", "replace")
        for n, d, s, e in functions(t):
            if OLD.search(re.sub(r"/\*.*?\*/", "", t[s:e], flags=re.S)): print(re.sub(r"\n\s*\n", "\n", t[d:e]))
        return
    maps = {}; f = None
    for l in pathlib.Path(sys.argv[1]).read_text("utf-8").splitlines():
        q = l.split()
        if not q or l.startswith("#"): continue
        if q[0][0] == "@": f = q[0][1:]; continue
        maps.setdefault((f, q[0]), {}).update(x.split("=") for x in q[1:])
    bad = []; done = 0; new = {}
    for f in dict.fromkeys(k[0] for k in maps):
        p = R / "trek" / f; t = p.read_bytes().decode("utf-8", "surrogateescape"); todo = {k[1]: v for k, v in maps.items() if k[0] == f}
        for n, d, s, e in sorted(functions(t), key=lambda x: -x[2]):
            v = todo.get(n)
            if not v: continue
            b = t[d:e]; todo[n] = dict(v); done += 1; v = todo[n]; v["__done"] = "1"
            for o, w in list(v.items()):
                if o == "__done": continue
                if not re.search(r"\b%s\b" % o, b): bad.append(f"{f} {n}: no {o}")
                if re.search(r"(?<![\w.>])%s\b" % w, re.sub(r"/\*.*?\*/|\"[^\"\n]*\"", "", t[s:e], flags=re.S)): bad.append(f"{f} {n}: {w} is already used")
            b = re.sub(r"\b(%s)\b" % "|".join(map(re.escape, (o for o in v if o != "__done"))), lambda m: v[m[1]], b)
            t = t[:d] + b + t[e:]
        bad += [f"{f}: no function {n}" for n, v in todo.items() if "__done" not in v]; new[p] = t
    if bad: sys.exit("\n".join(bad))
    if "--dry" not in sys.argv:
        for p, t in new.items(): put_bytes(p, t.encode("utf-8", "surrogateescape"))
    print(f"{done} functions in {len(new)} files")

if __name__ == "__main__": main()
