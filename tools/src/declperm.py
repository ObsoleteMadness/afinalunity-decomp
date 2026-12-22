"""declperm.py FUNC... [--seconds N] [--dry]: search the order of a function's top declarations for the original's stack slots.

slotsolve.py computes the order from a model of the compiler; this one needs no model.  All locals declared in the function's outer block are
candidates: "T v = e;" may stay in place or become "T v;" at the top with "v = e;" in place.  Random orders are compiled 24 to a file, then the
best one is improved by moving single declarations.  Only an order that raises the similarity is written."""
import argparse, pathlib, random, re, sys, tempfile, time
sys.path[:0] = [str(pathlib.Path(__file__).resolve().parent)]
import slots, scopes
from permute import N, split, body
from put_funcs import span
R = slots.R
def index():
    return {p[1]: p[2] for p in (l.split("\t") for l in open(R / "trek/MERGED.tsv", encoding="utf-8").read().splitlines()[1:]) if len(p) > 2}
def solve(f, func, seconds, dry):
    t = slots.Target(f, func); s = t.p.read_bytes().decode("utf-8"); crlf = "\r\n" in s; s = s.replace("\r\n", "\n"); a, b = span(s, func)
    hd, root, tail = split(s[a:b]); stm = []; D = []            # D: (name, "T v", init or None, statement index)
    for n in root.body:
        d = scopes.decl(n)
        if d:
            plain = d[4] is not None and not d[4].strip(" =").startswith("{") and not d[3] and "const" not in d[0] and "&" not in d[1]
            if d[4] is None or plain:
                D.append((d[2], scopes.head(d), d[4].strip().lstrip("=").strip() if d[4] is not None else None, len(stm)))
                if d[4] is None: continue
        stm.append(n)
    if len(D) < 2: print(func, "has no declarations to move"); return
    rnd = random.Random(1)
    def build(order, late):
        out = [N("s", t=D[i][1]) for i in order if i not in late]
        at = {D[i][3]: i for i in range(len(D)) if D[i][2] is not None}
        for k, n in enumerate(stm):
            if k in at and at[k] not in late: out.append(N("s", t=f"{D[at[k]][0]} = {D[at[k]][2]}"))
            else: out.append(n)
        root.body = out; return hd + "{\n" + body(root, 1) + "}" + tail
    ini = [i for i in range(len(D)) if D[i][2] is not None]
    def rand():
        o = list(range(len(D))); rnd.shuffle(o); return tuple(o), frozenset(i for i in ini if rnd.random() < .5)
    def move(x):
        o, l = list(x[0]), set(x[1])
        for _ in range(rnd.choice((1, 1, 2, 3))):
            if ini and rnd.random() < .3: l ^= {rnd.choice(ini)}
            else: v = o.pop(rnd.randrange(len(o))); o.insert(rnd.randrange(len(o) + 1), v)
        return tuple(o), frozenset(l)
    with tempfile.TemporaryDirectory(prefix="dcl_", dir=R / "build/w10", ignore_cleanup_errors=True) as tmp:
        src = s[a:b]; top = slots.quick_head(t, s[:a], src, tmp); g = scopes.measure(t, top, [src], tmp, 0)[0]
        if not g[0]: print(func, "does not compile"); return
        if g[1]: print(func, "is exact"); return
        key = lambda r: (r[1], sum(p == q for p, q in r[3].items()) / max(1, len(r[3])), r[0])
        first = best = key(g); win = None; seen = set(); end = time.time() + seconds; k = 0
        start = (tuple(range(len(D))), frozenset(ini)); cur = start
        while time.time() < end and not best[0]:
            c = []; k += 1
            for _ in range(200):
                x = rand() if win is None and k < 12 else move(cur)
                if x not in seen: seen.add(x); c.append(x)
                if len(c) == 24: break
            if not c: break
            for x, r in zip(c, scopes.measure(t, top, [build(*x) for x in c], tmp, k)):
                if r[0] and key(r) > best: best = key(r); win = cur = x
    if win and (best[0] or best[2] > first[2]) and not dry:
        s = s[:a] + build(*win) + s[b:]; t.p.write_bytes((s.replace("\n", "\r\n") if crlf else s).encode("utf-8"))
    print(f"{func}: {first[2]:.4f} -> {'EXACT' if best[0] else '%.4f' % best[2]} (slots {best[1]:.2f}, {len(seen)} orders)", flush=True)
if __name__ == "__main__":
    ap = argparse.ArgumentParser(); ap.add_argument("func", nargs="+"); ap.add_argument("--seconds", type=float, default=30); ap.add_argument("--dry", action="store_true")
    o = ap.parse_args(); ix = index()
    for f in o.func: solve(ix[f], f, o.seconds, o.dry)
