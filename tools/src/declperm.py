"""declperm.py FUNC... [--seconds N] [--dry]: search the order of a function's top declarations for the original's stack slots.

slotsolve.py computes the order from a model of the compiler; this one needs no model.  All locals declared in the function's outer block are
candidates: "T v = e;" may stay in place or become "T v;" at the top with "v = e;" in place.  Random orders are compiled 24 to a file, then the
best one is improved by moving single declarations.  Only an order that raises the similarity is written.

The compiler makes the slot of the return value when it meets the first statement, and those of temporaries as it goes, so a declaration may
also stand between statements, anywhere before the local's first use."""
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
        if d and re.match(r"(AstroBox|AstroCoordPair|ScreenPoint)\s*$", d[0] + d[1]): d = None        # constructed: the calls stay in order
        if d:
            plain = d[4] is not None and not d[4].strip(" =").startswith("{") and not d[3] and "const" not in d[0] and "&" not in d[1]
            if d[4] is None or plain:
                D.append((d[2], scopes.head(d), d[4].strip().lstrip("=").strip() if d[4] is not None else None, len(stm)))
                if d[4] is None: continue
        stm.append(n)
    if len(D) < 2: print(func, "has no declarations to move"); return
    rnd = random.Random(1); bare = lambda n: re.match(r"\s*(?:void \*|\w+ \*?)\w+\([^=]*\)$", getattr(n, "t", "") or "") is not None
    base = next((k for k, n in enumerate(stm) if not bare(n)), 0)      # statements before this one only declare functions
    first = [next((k for k, n in enumerate(stm) if k >= base and scopes.uses(n, d[0])), len(stm)) for d in D]
    def build(order, late, place=()):
        place = dict(place); out = [N("s", t=D[i][1]) for i in order if i not in late and not place.get(i)]; after = {}
        for i in order:
            if i not in late and place.get(i): after.setdefault(place[i], []).append(N("s", t=D[i][1]))
        at = {D[i][3]: i for i in range(len(D)) if D[i][2] is not None}
        for k, n in enumerate(stm):
            out += after.get(k, [])
            if k in at and at[k] not in late: out.append(N("s", t=f"{D[at[k]][0]} = {D[at[k]][2]}"))
            else: out.append(n)
        root.body = out; return hd + "{\n" + body(root, 1) + "}" + tail
    ini = [i for i in range(len(D)) if D[i][2] is not None]
    def rand():
        o = list(range(len(D))); rnd.shuffle(o); return tuple(o), frozenset(i for i in ini if rnd.random() < .5), ()
    def spot(i):
        q = [k for k in range(base + 1, first[i] + 1) if k < len(stm)]
        return rnd.choice(q[:2] + q[-2:] + [rnd.choice(q)]) if q else 0
    def move(x):
        o, l, w = list(x[0]), set(x[1]), dict(x[2])
        if rnd.random() < .15:                       # everything from one point of the list on moves behind the first statement
            j = rnd.randrange(len(o)); k = base + rnd.choice((1, 1, 2, 3))
            for i in o[j:]:
                if first[i] >= k: w[i] = k
        for _ in range(rnd.choice((1, 1, 2, 3))):
            if ini and rnd.random() < .3: l ^= {rnd.choice(ini)}
            elif rnd.random() < .35:
                i = rnd.randrange(len(D)); w[i] = 0 if w.get(i) else spot(i)
            else: v = o.pop(rnd.randrange(len(o))); o.insert(rnd.randrange(len(o) + 1), v)
        return tuple(o), frozenset(l), tuple(sorted((a, b) for a, b in w.items() if b))
    def directed(x, loc, vote):
        """x with the same-sized locals moved to the places whose slots the original gives them"""
        o = list(x[0]); w = dict(x[2]); sz = lambda i: scopes.size(scopes.decl(N("s", t=D[i][1]))); at = {loc[D[i][0]]: i for i in o if D[i][0] in loc}; new = {}
        for l, i in at.items():
            u = at.get(vote.get(l, l))
            if u is not None and sz(u) == sz(i) and u not in new.values(): new[i] = u
        free = [u for u in o if u not in new.values()]; rest = [i for i in o if i not in new]
        for i in rest:
            u = next((u for u in free if sz(u) == sz(i)), None)
            if u is None: return None
            new[i] = u; free.remove(u)
        old = {u: k for k, u in enumerate(o)}; q = [None] * len(o)
        for i, u in new.items(): q[old[u]] = i
        if any(first[i] < w.get(u, 0) for i, u in new.items()): return None
        return tuple(q), x[1] - {i for i, u in new.items() if i != u}, tuple(sorted((i, w[u]) for i, u in new.items() if w.get(u)))
    with tempfile.TemporaryDirectory(prefix="dcl_", dir=R / "build/w10", ignore_cleanup_errors=True) as tmp:
        src = s[a:b]; top = slots.quick_head(t, s[:a], src, tmp); g = scopes.measure(t, top, [src], tmp, 0)[0]
        if not g[0]: print(func, "does not compile"); return
        if g[1]: print(func, "is exact"); return
        key = lambda r: (r[1], sum(p == q for p, q in r[3].items()) / max(1, len(r[3])), r[0])
        orig = best = key(g); win = None; seen = set(); end = time.time() + seconds; k = 0
        start = (tuple(range(len(D))), frozenset(ini), ()); cur = start; todo = [directed(start, g[2], g[3])]
        while time.time() < end and not best[0]:
            c = []; k += 1; c += [z for z in todo if z and z not in seen][:12]; seen.update(c); todo = []
            for _ in range(200):
                x = rand() if win is None and k < 6 else move(cur)
                if x not in seen: seen.add(x); c.append(x)
                if len(c) == 24: break
            if not c: break
            for x, r in zip(c, scopes.measure(t, top, [build(*x) for x in c], tmp, k)):
                if r[0] and (key(r) > best or key(r)[1] > .5 and rnd.random() < .3): todo.append(directed(x, r[2], r[3]))
                if r[0] and key(r) > best: best = key(r); win = cur = x
    if win and (best[0] or best[2] > orig[2]) and not dry:
        s = s[:a] + build(*win) + s[b:]; t.p.write_bytes((s.replace("\n", "\r\n") if crlf else s).encode("utf-8"))
    print(f"{func}: {orig[2]:.4f} -> {'EXACT' if best[0] else '%.4f' % best[2]} (slots {best[1]:.2f}, {len(seen)} orders)", flush=True)
if __name__ == "__main__":
    ap = argparse.ArgumentParser(); ap.add_argument("func", nargs="+"); ap.add_argument("--seconds", type=float, default=30); ap.add_argument("--dry", action="store_true")
    o = ap.parse_args(); ix = index()
    for f in o.func: solve(ix[f], f, o.seconds, o.dry)
