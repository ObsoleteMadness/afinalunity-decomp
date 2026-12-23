"""Replace whole functions of a trek/ source by name, report their match, and optionally rename them everywhere.

  python tools/src/put_funcs.py FILE CHUNKS [--force]
CHUNKS is a text file of sections. `//@ name` replaces function `name` (its doc comment to its closing brace in column 0) with the text that
follows; `//@ old -> new` also renames it (trek/, MERGED.tsv, tools/re/labels.txt). `//@top` text goes before the first function's comment once.
A function whose similarity would drop is left as it was unless --force. The file is written only if it compiles."""
import csv, pathlib, re, subprocess, sys, time
R = pathlib.Path(__file__).resolve().parents[2]; PY = sys.executable

def span(s, name):
    """(start, end) of the function definition `name` with its doc comment."""
    for m in re.finditer(r"^(?:[A-Za-z_][^\n;{}=#]*?\b)?%s\s*\(" % re.escape(name), s, re.M):
        i = m.end(); d = 1
        while d and i < len(s): d += {"(": 1, ")": -1}.get(s[i], 0); i += 1
        if not re.match(r"\s*(//[^\n]*)?\s*(:[^{;]*)?\{", s[i:]): continue
        e = re.compile(r"^\}[^\n]*\n", re.M).search(s, i)
        if not e: sys.exit(f"no end for {name}")
        st = m.start(); before = s[:st].rstrip()
        if before.endswith("*/"):
            c = before.rfind("/*")
            if "}" not in s[c:st].split("*/")[-1]: st = c
        return st, e.end()
    return None

def report(f):
    rep = R / "build/w10/put_report.tsv"
    o = subprocess.run([PY, str(R / "tools/src/verify_trek.py"), f, "--report", str(rep)], cwd=R, capture_output=True, text=True).stdout
    if "COMPILE ERROR" in o or "OBJECT ERROR" in o: return None, o
    return {r["name"]: (float(r["similarity"]), int(r["exact"])) for r in csv.DictReader(open(rep, encoding="utf-8"), delimiter="\t")}, o

def put_bytes(p, b):
    """write_bytes, retried while another program (editor, indexer) holds the file"""
    for k in range(20):
        try: return p.write_bytes(b)
        except OSError:
            if k == 19: raise
            time.sleep(0.1)

def rename(*pairs):
    """Rename functions over trek/, the reports and labels.txt in one pass; pairs of (old, new). Safe to repeat after an interruption."""
    pairs = dict(pairs); rows = [l.split("\t") for l in (R / "trek/MERGED.tsv").read_text("utf-8").splitlines()]; have = {r[1] for r in rows if len(r) > 1}
    for o, n in pairs.items():
        if n in have and o in have: sys.exit(f"{n} already exists")
    pat = re.compile(r"(?<!\w)(NOPROTO_|HAVE_)?(%s)(?!\w)" % "|".join(map(re.escape, pairs)))
    for p in [*(R / "trek").rglob("*")]:
        if p.parent.name in ("hmi", "scitech"): continue           # vendors' headers stay as they were
        if p.suffix in (".cpp", ".c", ".h", ".asm", ".tsv", ".txt") or p.name == "GAPS.md":
            t = p.read_bytes().decode("utf-8", "surrogateescape"); u = pat.sub(lambda m: (m.group(1) or "") + pairs[m.group(2)], t)
            if u != t: put_bytes(p, u.encode("utf-8", "surrogateescape"))
    va = {pairs.get(r[1], r[1]): r[0] for r in rows if len(r) > 1}
    lab = R / "tools/re/labels.txt"; t = lab.read_text("utf-8")
    for n in pairs.values():
        if n in va and not re.search(r"^%s\s" % va[n], t, re.M | re.I): t = t.rstrip("\n") + f"\n{va[n]} {n}   # [asm]\n"
    put_bytes(lab, t.encode("utf-8"))

def main():
    if sys.argv[1] == "--rename":                  # put_funcs.py --rename old=new ...
        rename(*[x.split("=") for x in sys.argv[2:]])
        return
    f, chunks = sys.argv[1:3]; force = "--force" in sys.argv
    p = R / "trek" / f; raw = p.read_bytes(); crlf = b"\r\n" in raw; base = raw.decode("utf-8").replace("\r\n", "\n")
    text = pathlib.Path(chunks).read_text("utf-8").replace("\r\n", "\n")
    parts = re.split(r"^//@\s*(.*)\n", text, flags=re.M)[1:]
    before, o = report(f)
    if before is None:                             # a shared struct changed under the old bodies: score against the last full report
        print("base does not compile; comparing with build/w10/match_rows.tsv")
        before = {r["name"]: (float(r["similarity"]), int(r["exact"])) for r in csv.DictReader(open(R / "build/w10/match_rows.tsv", encoding="utf-8"), delimiter="\t") if r["file"] == f}
    def write(s): put_bytes(p, s.replace("\n", "\r\n").encode("utf-8") if crlf else s.encode("utf-8"))
    def build(skip=()):
        s = base; ren = []
        for h, body in zip(parts[::2], parts[1::2]):
            if h.strip() == "top":
                m = re.search(r"^(/\*\* @brief[^\n]*\n(?: \*[^\n]*\n)* ?\*?/?[^\n]*\n)?[A-Za-z_][^\n;{}=#]*\([^;{}]*\)\s*\{", s, re.M); s = s[:m.start()] + body.strip("\n") + "\n\n" + s[m.start():]; continue
            old, _, new = [x.strip() for x in h.partition("->")]
            if old in skip: continue
            sp = span(s, old)
            if not sp: sys.exit(f"{old}: definition not found in {f}")
            b = body.strip("\n")
            s = s[:sp[0]] + b + "\n" + s[sp[1]:]
            if new: ren.append((old, new))
        return s, ren
    done = False
    try:
        skip = set(); names = [h.partition("->")[0].strip() for h in parts[::2] if h.strip() != "top"]
        while True:
            s, ren = build(skip); write(s); after, o = report(f)
            if after is None:                      # show each error with its source line; the file is restored below
                src = s.split("\n")
                for l in o.splitlines():
                    m = re.search(r"\((\d+)\): (Error!.*|Note! N\d+:.*(?:type is|defined in).*)", l)
                    if m: print(m.group(2)[:200]); print("     >", src[int(m.group(1)) - 1].strip()[:170]) if m.group(2)[0] == "E" and int(m.group(1)) <= len(src) else None
                return 1
            worse = {n for n in names if n not in skip and after.get(n, (0, 0)) < before.get(n, (0, 0))}
            if not worse or force: break
            for n in worse: print(f"  WORSE, kept old: {n} {before[n][0]:.4f} -> {after.get(n, (0,0))[0]:.4f}")
            skip |= worse
        done = True
    finally:
        if not done: p.write_bytes(raw)
    for n in names:
        if n not in skip: print(f"  {n}: {before.get(n, (0,0))[0]:.4f} -> {'EXACT' if after[n][1] else '%.4f' % after[n][0]}")
    for n in after:
        if n not in names and after[n] != before.get(n): print(f"  side effect {n}: {before.get(n)} -> {after[n]}")
    if ren: rename(*ren)
    if ren:
        r, o = report(f)
        if r is None: print("RENAME BROKE THE BUILD\n" + o); return 1
    print(f"{f}: {sum(v[1] for v in after.values())}/{len(after)} exact")

if __name__ == "__main__": sys.exit(main())
