"""Rename functions and global variables across src/ and the name tables, keeping each name tied to its original address.

  python tools/src/rename_syms.py MAP [--dry]
MAP lines: `old new [brief text]` (`#` comments).  `old` may carry its address as a suffix (module_4132a, FUN_000b0b03, DAT_00210e90) or be listed in
src/MERGED.tsv.  For each pair: every whole word in src/ (.c .cpp .h .asm .tsv .txt .md, not the vendors' hmi/ and scitech/ headers) is replaced, with
its NOPROTO_/HAVE_ macros; the address goes to src/MERGED.tsv (by the replacement), tools/re/labels.txt (functions) or tools/src/globals.txt (data);
a brief replaces a missing or "not yet identified" @brief of the definition.  A new name that already exists for another
address is refused; two old names of one address may share a new name."""
import collections, pathlib, re, sys
R = pathlib.Path(__file__).resolve().parents[2]; sys.path.insert(0, str(R / "tools/src"))
from put_funcs import put_bytes
DATA = 0xF0000

def sources():
    for p in (R / "src").rglob("*"):
        if p.is_file() and p.parent.name not in ("hmi", "scitech") and p.suffix in (".cpp", ".c", ".h", ".asm", ".tsv", ".txt", ".md", ".inc"): yield p

def main():
    dry = "--dry" in sys.argv; pairs = {}; briefs = {}
    for l in pathlib.Path(sys.argv[1]).read_text("utf-8").splitlines():
        q = l.split(None, 2)
        if len(q) < 2 or l.startswith("#"): continue
        if q[0] in pairs: sys.exit(f"{q[0]} listed twice")
        pairs[q[0]] = q[1]
        if len(q) > 2: briefs[q[0]] = q[2].strip()
    merged = {}
    for l in (R / "src/MERGED.tsv").read_text("utf-8").splitlines()[1:]:
        q = l.split("\t"); merged[q[1]] = int(q[0], 16)
    lab = R / "tools/re/labels.txt"; labt = lab.read_text("utf-8")
    glo = R / "tools/src/globals.txt"; glot = glo.read_text("utf-8")
    known = collections.defaultdict(set)
    for t in (labt, glot):
        for m in re.finditer(r"^([0-9a-fA-F]+)\s+(\S+)", t, re.M): known[m[2]].add(int(m[1], 16))
    for n, v in merged.items(): known[n].add(v)
    for l in (R / "tools/re/tables/labels.tsv").read_text("utf-8").splitlines()[1:]:
        q = l.split("\t")
        if len(q) > 2 and q[0]: known[q[2]].add(int(q[0], 16))
    for f in ("tools/re/tables/globals_ghidra.tsv", "tools/re/tables/funcs.tsv"):
        for l in (R / f).read_text("utf-8", "replace").splitlines():
            q = l.split("\t")
            try: known[q[1] if "globals" in f else q[2]].add(int(q[0], 16))
            except (ValueError, IndexError): pass
    def va(o):
        if o in merged: return merged[o]
        m = re.search(r"_(?:0x)?([0-9a-fA-F]{5,8})$", o)
        return int(m[1], 16) if m and int(m[1], 16) < 0x300000 else next(iter(known[o])) if len(known.get(o, ())) == 1 else None
    files = {p: p.read_bytes().decode("utf-8", "surrogateescape") for p in sources()}
    for p, t in files.items():      # addresses given on the declaration: `extern T name;  /**< DOS 0xADDR */`
        for m in re.finditer(r"^extern [^;\n]*?(\w+)\s*(?:\[[^;\n]*\])*\s*;[ \t]*/\*\*< DOS (0x[0-9a-fA-F]+)", t, re.M): known[m[1]].add(int(m[2], 16))
    words = collections.Counter(w for p, t in files.items() if p.suffix != ".md" for w in re.findall(r"\w+", t))
    bad = []; targets = collections.Counter(pairs.values())
    for o, n in pairs.items():
        a = va(o)
        if not re.fullmatch(r"(?:\w+::)?~?[A-Za-z_]\w*", n): bad.append(f"{o}: bad name {n}")
        if targets[n] > 1 and len({va(x) for x, y in pairs.items() if y == n}) > 1: bad.append(f"{n}: target of more than one name")
        if words[n.split("::")[-1]] and "::" not in n and (a is None or a not in known.get(n, ())): bad.append(f"{o} -> {n}: {n} is already used in src/")
        if a and a not in known.get(n, {a}): bad.append(f"{o} -> {n}: {n} is a name of {[hex(x) for x in known[n]]}")
        if a is None: print(f"  no address for {o}")
        if not words[o.split('::')[-1]]: print(f"  {o} is not in src/")
    if bad: sys.exit("\n".join(bad))
    if dry: return
    pat = re.compile(r"(?<!\w)(NOPROTO_|HAVE_)?(%s)(?!\w)" % "|".join(map(re.escape, sorted(pairs, key=len, reverse=True))))
    done = 0
    for p, t in files.items():
        u = pat.sub(lambda m: (m[1] or "") + pairs[m[2]], t); done += u != t
        u = re.sub(r"^#define (\w+) \(?\1\)?[ \t]*(?:/\*.*\*/)?\r?\n", "", u, flags=re.M)   # an alias that has become its own name
        if p.suffix in (".c", ".cpp"):
            nl = "\r\n" if "\r\n" in u else "\n"
            for o, b in briefs.items():
                n = pairs[o]
                m = re.search(r"^(?!return|else|#|typedef|extern)[A-Za-z_][^\n;{}=#]*?(?<![\w])%s\s*\([^;{}]*\)\s*(?:const\s*)?\{" % re.escape(n), u, re.M)
                if not m: continue
                pre = u[:m.start()]; s = pre.rstrip(); c = s.rfind("/*") if s.endswith("*/") else -1
                if c >= 0:
                    old = s[c:]
                    if "not yet identified" in old: new = re.sub(r"\(not yet identified\)[^\r\n*]*", lambda _: b, old, count=1)
                    elif not re.search(r"@brief|\w{3,}.*\w{3,}.*\w{3,}", old.split("@note")[0].split("@relates")[0]) or "WARNING: Globals" in old: new = f"/** @brief {b} */"
                    else: continue
                    u = s[:c] + new + pre[len(s):] + u[m.start():]
                else: u = pre + f"/** @brief {b} */" + nl + u[m.start():]
        if u != t: put_bytes(p, u.encode("utf-8", "surrogateescape"))
    for o, n in pairs.items():
        a = va(o)
        if a is None: continue
        data = a >= DATA; t = glot if data else labt
        k = re.compile(r"^(0*%x\s+)%s(?=\s|$)" % (a, re.escape(o)), re.M | re.I)
        if k.search(t): t = k.sub(lambda m: m[1] + n, t)
        elif not re.search(r"^0*%x\s+%s(?=\s|$)" % (a, re.escape(n)), t, re.M | re.I):
            t = t.rstrip("\n") + (f"\n{a:x} {n} ?   # [dec] {briefs.get(o, '')}".rstrip() if data else f"\n{a:x} {n}   # [dec] {briefs.get(o, '')}".rstrip()) + "\n"
        if data: glot = t
        else: labt = t
    put_bytes(lab, labt.encode("utf-8")); put_bytes(glo, glot.encode("utf-8"))
    print(f"{len(pairs)} names in {done} files")

if __name__ == "__main__": main()
