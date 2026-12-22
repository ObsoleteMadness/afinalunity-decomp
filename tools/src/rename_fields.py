"""Rename struct members across trek/ (the code bytes must not change: verify afterwards).

  python tools/src/rename_fields.py MAP [--dry]     lines `Struct [@FILE] [base,base...]: old=new old=new ...`
  python tools/src/rename_fields.py --reserve [--dry]   members named unknown_NN/field_NN that nothing reads or writes become reserved_NN
The member is renamed in the bodies of `struct|class Struct` and in `x->old`/`x.old` where x is declared as a Struct in the same function (or
file), or is one of the bases (the last name of the expression: `phaser` covers `object->phaser->old`).  @FILE limits a line to one file.
A new name that the struct already has is refused; the compiler finds uses that were missed."""
import collections, pathlib, re, sys
R = pathlib.Path(__file__).resolve().parents[2]; sys.path.insert(0, str(R / "tools/src"))
from put_funcs import put_bytes
from rename_locals import functions
WEAK = r"(?:unknown_?[0-9a-f]+|field\d*_(?:0x)?[0-9a-f]+)"

def load(): return {p: p.read_bytes().decode("utf-8", "surrogateescape") for p in sorted((R / "trek").rglob("*"))
                    if p.suffix in (".c", ".cpp", ".h") and p.parent.name not in ("hmi", "scitech")}

def bodies(t, name):
    """(start, end) of each definition of the struct or class `name`."""
    for m in re.finditer(r"\b(?:struct|class|union)\s+%s\b[^;{}()]*\{" % name, t):
        d = 1; i = m.end()
        while d and i < len(t): d += {"{": 1, "}": -1}.get(t[i], 0); i += 1
        yield m.end(), i

def sub_members(t, ren): return re.sub(r"\b(%s)\b" % "|".join(ren), lambda m: ren[m[1]], t)

def sub_uses(t, bases, ren):
    if not bases: return t
    return re.sub(r"(\b(?:%s)\b(?:\[[^\[\]]*(?:\[[^\[\]]*\])?[^\[\]]*\])*\)*\s*(?:->|\.)\s*)(%s)\b" % ("|".join(map(re.escape, bases)), "|".join(ren)), lambda m: m[1] + ren[m[2]], t)

def declared(t, name):
    return [v for m in re.finditer(r"\b%s\s*((?:[*&]\s*)*\w+(?:\[[^\]]*\])*(?:\s*,\s*[*&\s]*\w+(?:\[[^\]]*\])*)*)\s*(?==|;|\)|,)" % name, t) for v in re.findall(r"(\w+)(?:\[[^\]]*\])*\s*(?:,|$)", m[1])]

def main():
    F = load(); new = dict(F); bad = []
    if sys.argv[1] == "--reserve":
        T = "\n".join(re.sub(r"/\*.*?\*/|//[^\n]*", "", t, flags=re.S) for t in F.values()); n = 0
        used = set(re.findall(r"(?:->|\.)\s*(%s)\b" % WEAK, T))
        for p, t in F.items():
            def fix(m):
                nonlocal n
                if m[0] in used: return m[0]
                n += 1; return "reserved_" + re.sub(r"^(?:unknown_?|field\d*_(?:0x)?)", "", m[0]).zfill(2)
            for m in reversed(list(re.finditer(r"\b(?:struct|class)\b[^;{}()]*\{", t))):
                d = 1; i = m.end()
                while d and i < len(t): d += {"{": 1, "}": -1}.get(t[i], 0); i += 1
                new[p] = new[p][:m.end()] + re.sub(r"\b%s\b" % WEAK, fix, new[p][m.end():i]) + new[p][i:] if len(new[p]) == len(t) else new[p]
                if len(new[p]) != len(t): t = new[p]          # offsets before m are unchanged: we go backwards
        print(n, "members reserved")
    else:
        for l in pathlib.Path(sys.argv[1]).read_text("utf-8").splitlines():
            if not l.strip() or l[0] == "#": continue
            h, m = l.split(":", 1); h = h.split(); name = h[0]; only = [x[1:] for x in h[1:] if x[0] == "@"]
            extra = [b for x in h[1:] if x[0] != "@" for b in x.split(",") if b]; ren = dict(x.split("=") for x in m.split()); hits = collections.Counter()
            for p, t in new.items():
                if only and p.name not in only: continue
                for s, e in reversed(list(bodies(t, name))):
                    for o, w in ren.items():
                        if re.search(r"\b%s\b" % o, t[s:e]):
                            hits[o] += 1
                            if re.search(r"\b%s\b(?!\s*\()" % w, re.sub(r"/\*.*?\*/|//[^\n]*", "", t[s:e], flags=re.S)): bad.append(f"{p.name} {name}: {w} exists")
                    t = t[:s] + sub_members(t[s:e], ren) + t[e:]
                fl = set(declared(re.sub(r"^\{.*?^\}", "", t, flags=re.M | re.S), name)) if re.search(r"\b%s\b" % name, t) else set()
                if p.suffix != ".h":
                    for n, d, s, e in sorted(functions(t), key=lambda x: -x[2]):
                        v = set(declared(t[s:e], name)) | set(re.findall(r"\b%s\s*[*&]\s*(\w+)" % name, t[s:e]))
                        if v: t = t[:s] + sub_uses(t[s:e], v, ren) + t[e:]
                t = sub_uses(t, set(extra) | {v for v in fl if v.startswith("g_")}, ren); new[p] = t
            bad += [f"{name}: no member {o}" for o in ren if not hits[o]]
    if bad: sys.exit("\n".join(bad))
    c = 0
    for p, t in new.items():
        if t != F[p]:
            c += 1
            if "--dry" not in sys.argv: put_bytes(p, t.encode("utf-8", "surrogateescape"))
    print(c, "files")

if __name__ == "__main__": main()
