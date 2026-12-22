"""Search where a function declares its locals: at the top (any order), at the first assignment, or in an inner block.

usage: declpos.py FILE FUNC [--seconds N] [--dry]
Only declarations move, so the meaning stays the same. Writes the file when the score improves.
"""
import argparse, contextlib, random, re, tempfile, time
import permute, slots

DECL = re.compile(r"^  ((?:unsigned |signed |struct )*\w+)(\s+|\s*(\*+)\s*)(\w+)((?:\[[^\]]*\])*);$")

LOCK = None

def init(l):
    global LOCK
    LOCK = l

def safe(z):
    try: solve(*z)
    except Exception as e: print(f"{z[1]}: skipped ({type(e).__name__}: {str(e)[:60]})", flush=True)

def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0]); ap.add_argument("file", nargs="?"); ap.add_argument("func", nargs="?"); ap.add_argument("--seconds", type=int, default=20); ap.add_argument("--dry", action="store_true")
    ap.add_argument("--short", action="store_true", help="also declare the function short (the return value then has a slot above the locals)")
    ap.add_argument("--sweep", action="store_true", help="every differing function of build/w10/match_rows.tsv (or of FILE), as declared and as short")
    ap.add_argument("--min", type=float, default=0.0); ap.add_argument("--jobs", type=int, default=5); ap.add_argument("--skip", default="")
    a = ap.parse_args()
    if not a.sweep: solve(a.file, a.func, a.seconds, a.dry, a.short); return
    import csv, multiprocessing
    rows = [r for r in csv.DictReader(open(slots.R / "build/w10/match_rows.tsv", encoding="utf-8"), delimiter="\t") if r["exact"] != "1" and float(r["similarity"]) >= a.min and r["file"].endswith(".cpp") and r["file"] not in a.skip.split(",") and "_opt" not in r["file"] and (not a.file or r["file"] == a.file)]
    print(len(rows), "functions", flush=True)
    with multiprocessing.Pool(a.jobs, init, (multiprocessing.Lock(),)) as pool:
        for _ in pool.imap_unordered(safe, [(r["file"], r["name"], a.seconds, a.dry, s) for r in rows for s in (True, False)], 1): pass

def solve(file, func, seconds, dry, short):
    a = argparse.Namespace(file=file, func=func, seconds=seconds, dry=dry, short=short)
    t = slots.Target(a.file, a.func); raw = t.p.read_bytes(); crlf = b"\r\n" in raw; s = raw.decode("utf-8").replace("\r\n", "\n")
    old = s
    if a.short: s = re.sub(r"(?m)^(?:int|undefined4|uint|undefined8|long) (%s\()" % re.escape(a.func), r"short \1", s)
    if a.short and s == old: print(f"{a.func}: does not return int"); return
    x, y = permute.span(s, a.func); f = s[x:y]; k = f.index("\n{\n") + 3; e = f.rindex("\n}")
    head, lines, tail = f[:k], f[k:e].split("\n"), f[e:]
    ends = [i for i, l in enumerate(lines) if l == "  }"]
    body = [i for i, l in enumerate(lines) if l.strip()]
    if body and lines[body[0]] == "  {" and lines[body[-1]] == "  }" and not any(l == "  {" for l in lines[body[0] + 1:]) and all(not l or l.startswith("  ") for l in lines) and len(ends) >= 1:
        lines = lines[body[0] + 1:body[-1]]            # an inner block around everything, from an earlier run
    decls = {}; n = 0
    while n < len(lines) and (DECL.match(lines[n]) or not lines[n].strip()):
        m = DECL.match(lines[n])
        if m: decls[m.group(4)] = lines[n]
        n += 1
    rest = lines[n:]; first = {}
    for i, l in enumerate(rest):                       # initialised declarations at depth 1 and first plain assignments
        m = re.match(r"^  ((?:unsigned |signed |struct )*\w+(?:\s+|\s*\*+\s*))(\w+) = .*;$", l)
        if m and m.group(2) not in decls and m.group(1).strip() != "return": decls[m.group(2)] = "  " + m.group(1) + m.group(2) + ";"; rest[i] = l = "  " + l[2 + len(m.group(1)):]
        m = re.match(r"^  (\w+) = .*;$", l)
        for v in decls:
            if v not in first and re.search(r"\b%s\b" % v, l): first[v] = i if m and m.group(1) == v and not re.search(r"\b%s\b" % v, l.split("=", 1)[1]) else None
    names = list(decls)
    if not names: print(f"{a.func}: no locals"); return
    rnd = random.Random(1); simple = [v for v in names if first.get(v) is not None]
    def build(c):
        order, late, inner = c; r = rest[:]
        for v in late: d = decls[v][:-1]; r[first[v]] = d + r[first[v]][2 + len(v):]
        top = [decls[v] for v in order if v not in late and v not in inner]; blk = [decls[v] for v in order if v in inner and v not in late]
        return head + "\n".join(top + ([""] if top else []) + (["  {"] + blk + [""] if blk else []) + r + (["  }"] if blk else [])) + tail
    def step(c):
        order, late, inner = list(c[0]), set(c[1]), set(c[2])
        for _ in range(rnd.choice((1, 1, 2, 3))):
            q = rnd.random()
            if q < .5: v = order.pop(rnd.randrange(len(order))); order.insert(rnd.randrange(len(order) + 1), v)
            elif q < .75 and simple: late ^= {rnd.choice(simple)}
            elif q < .9: inner ^= {rnd.choice(names)}
            else: inner = set() if inner else set(names)
        return tuple(order), frozenset(late), frozenset(inner)
    start = (tuple(names), frozenset(), frozenset()); t0 = time.time(); seen = set(); pool = []; cnt = 0
    with tempfile.TemporaryDirectory(dir=slots.R / "build/w10" if hasattr(slots, "R") else None, ignore_cleanup_errors=True) as tmp:
        base = t.score(old, tmp, 0)
        while time.time() - t0 < a.seconds and not (pool and pool[0][0][1]) and not (LOCK and cnt >= 5 and pool[0][0][0] < base[0] - .05):
            src = [c for _, c in pool[:4]] or [start]; vs = [] if pool else [start, (start[0], frozenset(), frozenset(names)), (start[0], frozenset(simple), frozenset())]
            for _ in range(200):
                if len(vs) >= 24: break
                c = step(rnd.choice(src))
                if c not in seen: vs.append(c); seen.add(c)
            if not vs: break
            rs = t.score_many(s[:x], [build(c) for c in vs], tmp, cnt); cnt += 1
            pool = sorted(pool + list(zip(rs, vs)), key=lambda z: (-z[0][1], -z[0][0]))[:30]
        best = t.score(s[:x] + build(pool[0][1]) + s[y:], tmp, 0)
    good = (best[1] or best[0] > base[0] + .004) and not base[1]
    if good or not LOCK: print(f"{a.func}{' (short)' if a.short else ''}: {base[0]:.4f} -> {'EXACT' if best[1] else '%.4f' % best[0]} ({cnt * 24} variants)", flush=True)
    if good and not a.dry:
        with LOCK or contextlib.nullcontext():         # other functions of the file may have been written meanwhile
            cur = t.p.read_bytes().decode("utf-8").replace("\r\n", "\n"); p, q = permute.span(cur, a.func); r = cur[:p] + build(pool[0][1]) + cur[q:]
            if a.short: r = re.sub(r"(?m)^(?:int|undefined4|uint|undefined8|long) (%s\()" % re.escape(a.func), r"short \1", r)
            t.p.write_bytes((r.replace("\n", "\r\n") if crlf else r).encode("utf-8"))
if __name__ == "__main__": main()
