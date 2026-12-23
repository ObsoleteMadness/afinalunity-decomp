"""Turn free functions whose first argument is a class pointer into methods of that class.

  python tools/src/methodize.py MAP
MAP lines: `function Class::method header.h`.  The definition, the prototypes and the calls are rewritten, the method is declared at the end of
the class in the header, and trek/MERGED.tsv, EXACT.tsv and NEAR.tsv get the new name at the same address.  Functions whose address is
taken, or whose object parameter is assigned to, are skipped.  Watcom's -5s passes `this` as the first stack argument, so the code is the same;
check with verify_trek.py all the same."""
import pathlib, re, sys
R = pathlib.Path(__file__).resolve().parents[2]; sys.path.insert(0, str(R / "tools/src"))
from put_funcs import put_bytes

def blank(t):
    return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'', lambda m: re.sub(r"[^\n]", " ", m[0]), t, flags=re.S)

def close(b, i):
    d = 0
    for k in range(i, len(b)):
        if b[k] in "([{": d += 1
        elif b[k] in ")]}":
            d -= 1
            if not d: return k

def split_first(b, i, j):
    d = 0
    for k in range(i, j):
        if b[k] in "([{": d += 1
        elif b[k] in ")]}": d -= 1
        elif b[k] == "," and not d: return k
    return None

def main():
    files = {p: p.read_bytes().decode("latin1") for p in (R / "trek").rglob("*") if p.suffix in (".c", ".cpp", ".h") and p.parent.name not in ("hmi", "scitech")}
    tsv = {R / "trek" / n: (R / "trek" / n).read_bytes().decode("latin1") for n in ("MERGED.tsv", "EXACT.tsv", "NEAR.tsv") if (R / "trek" / n).exists()}
    done = 0
    for l in pathlib.Path(sys.argv[1]).read_text().splitlines():
        if not l.strip() or l[0] == "#": continue
        fn, target, header = l.split(); cls, meth = target.split("::")
        head = re.compile(r"^([A-Za-z_][\w \t]*?[ \t\*]+)%s[ \t]*\(" % fn, re.M)
        spots = []; decls = []; calls = []; skip = None
        for p, t in files.items():
            b = blank(t)
            for m in re.finditer(r"(?<![\w:])%s\b(?!\w)" % fn, b):
                q = re.match(r"\s*\(", b[m.end():])
                ls = b.rfind("\n", 0, m.start()) + 1
                if re.match(r"[ \t]*#", b[ls:]): continue
                if not q: skip = f"address taken in {p.name}:{b.count(chr(10), 0, m.start()) + 1}"; break
                o = m.end() + q.end() - 1; e = close(b, o); h = head.match(b, ls); rest = b[e + 1:].lstrip()
                if h and h.end() == o + 1 and h[1].split()[0] not in ("return", "else"):
                    if rest[:1] == "{": spots.append((p, ls, o, e, h[1]))
                    elif rest[:1] == ";": decls.append((p, ls, b.index(";", e) + 1))
                    else: skip = f"odd declaration in {p.name}"
                else: calls.append((p, m.start(), o, e))
            if skip: break
        if skip or len(spots) != 1: print(f"skip {fn}: {skip or '%d definitions' % len(spots)}"); continue
        p, ls, o, e, ret = spots[0]; t = files[p]; b = blank(t)
        c = split_first(b, o + 1, e); first = t[o + 1:c if c else e]; rest = t[c + 1:e].strip() if c else "void"
        m = re.fullmatch(r"\s*(const\s+)?(?:(?:struct|class)\s+)?%s\s*\*\s*(\w+)\s*" % cls, first)
        if not m: print(f"skip {fn}: first parameter {first}"); continue
        me = m[2]; k = b.index("{", e); end = close(b, k)
        if re.search(r"(?<![\w.>])%s\s*(=[^=]|\+\+|--|[-+]=)|&\s*%s\b(?!\s*(->|\[))|(\+\+|--)\s*%s\b" % (me, me, me), b[k:end]): print(f"skip {fn}: {me} is assigned"); continue
        edits = [(p, ls, e + 1, f"{ret}{target}({rest if c else ''})" + (" const" if m[1] else ""))]
        for q in re.finditer(r"(?<![\w.>])%s\b" % me, b[k:end]):
            if b[:k + q.start()].rstrip().endswith("->"): continue
            edits.append((p, k + q.start(), k + q.end(), "this"))
        for q, i, j in decls:
            t2 = files[q]; i0 = i; j = t2.find("\n", j) + 1
            g = re.search(r"#ifndef NOPROTO_%s\r?\n\Z" % fn, t2[:i])
            if g:
                i0 = g.start(); j = t2.index("#endif", j); j = t2.find("\n", j) + 1
                d = re.search(r"/\*(?:(?!\*/).)*\*/[ \t]*\r?\n\Z", t2[:i0], re.S)
                if d: i0 = d.start()
            edits.append((q, i0, j, ""))
        pend = []
        for q, i, o2, e2 in calls:
            b2 = blank(files[q]); c2 = split_first(b2, o2 + 1, e2); pend.append((q, i, o2, c2 if c2 else e2, bool(c2)))
        for q, i, o2, c2, more in pend:
            a = files[q][o2 + 1:c2].strip(); inner = q == p and ls <= i < end
            if inner: a = re.sub(r"(?<![\w.>])%s\b" % me, "this", a)
            if re.fullmatch(r"&\s*[\w.\[\]>-]+", a): r = a[1:].strip() + "."
            elif re.fullmatch(r"\w[\w.\[\]]*(?:->[\w.\[\]]+)*", a): r = a + "->"
            else: r = f"({a})->"
            j = c2 + 1 if more else c2
            while more and files[q][j] in " \t\r\n": j += 1
            if inner: edits = [x for x in edits if not (x[0] == q and i <= x[1] < j)]
            edits.append((q, i, j, f"{r}{meth}("))
        # nested calls of the same function: apply innermost first is not supported, so refuse overlaps
        edits.sort(key=lambda x: (str(x[0]), x[1])); bad = [x for x, y in zip(edits, edits[1:]) if x[0] == y[0] and x[2] > y[1]]
        if bad: print(f"skip {fn}: nested uses"); continue
        doc = re.search(r"@brief\s+(.*?)(?:\r?\n|\*/)", t[max(0, t.rfind("/**", 0, ls)):ls], re.S)
        va = next((r[0] for x in tsv.values() for r in (y.split("\t") for y in x.splitlines()) if len(r) > 1 and r[1] == fn), None)
        for q, i, j, new in reversed(edits): files[q] = files[q][:i] + new + files[q][j:]
        h = next(x for x in files if x.name == header); t = files[h]; b = blank(t); nl = "\r\n" if "\r\n" in t else "\n"
        d = re.search(r"^(class|struct) %s\b[^;{]*\{" % cls, b, re.M); z = close(b, d.end() - 1); z = t.rfind("\n", 0, z) + 1
        brief = " ".join(doc[1].split()) if doc else ""
        brief = (brief if len(brief) < 90 else brief[:87].rsplit(" ", 1)[0] + "...").replace("*/", "")
        pad = re.match(r"[ \t]*", t[t.rfind("\n", 0, z - 1) + 1:])[0] or "    "
        sig = f"{pad}{ret.strip()}{'' if ret.rstrip().endswith('*') else ' '}{meth}({' '.join(rest.split()) if c else ''}){' const' if m[1] else ''};"
        files[h] = t[:z] + f"{sig}   /**< {'DOS 0x' + va + ': ' if va else ''}{brief} */{nl}" + t[z:]
        for x in tsv: tsv[x] = re.sub(r"(?m)^([0-9a-f]+\t)%s(?=\t)" % fn, lambda m: m[1] + target, tsv[x])
        done += 1; print(f"{fn} -> {target} ({len(pend)} calls)")
    for p, t in list(files.items()) + list(tsv.items()):
        if p.read_bytes() != t.encode("latin1"): put_bytes(p, t.encode("latin1"))
    print(done, "methods")

if __name__ == "__main__": main()
