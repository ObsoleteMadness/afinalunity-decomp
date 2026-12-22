"""slotsolve.py FILE FUNC... [--seconds N] [--dry]: compute the declaration order that gives a function the original's stack slots.

Model of Watcom 10.0a -od (from Open Watcom's cg/c/temps.c and cgsrtlst.c, checked against compiled samples): the names of the function scope form a
list, newest first (compiler temporaries of that scope, then the locals from the last declared to the first), followed by the return value and, if
the function has parameters, one more name X.  The list goes through a Shell sort on size (gap = n/2, then gap/2 + 1, gap/2, ... alternately).
Names in front of X get slots in that order; the others get theirs when they are first used.
The number of hidden temporaries is fitted to our own compile; then declaration orders are tried on the model, and only the best are compiled."""
import argparse, pathlib, random, re, sys, tempfile, time
sys.path[:0] = [str(pathlib.Path(__file__).resolve().parent)]
import slots, scopes, permute as PM
from permute import N, split, body
from put_funcs import span
R = slots.R; RX = scopes.RX
STRUCT = {"AstroPoint": 12, "Vec3f": 12, "ScreenPoint": 4, "WinHandler": 20}
SIZE = {"char": 1, "byte": 1, "bool": 1, "short": 2, "word": 2, "double": 8}
def order(a):
    a = list(a); g = n = len(a); adj = 1
    if n < 2: return a
    while 1:
        adj = 1 - adj; g = g // 2 + adj
        for i in range(g, n):
            v = a[i]; j = i
            while j >= g and v[1] < a[j - g][1]: a[j] = a[j - g]; j -= g
            a[j] = v
        if g == 1: return a
def predict(decl, temps, ret, x, use):
    """slot order of the names: decl = [(name, size)] oldest first; temps = hidden names in front"""
    s = order([(f"~{i}", 4) for i in range(temps)] + decl[::-1] + ([("RET", 4)] if ret else []) + ([("X", 4)] if x else []))
    h = [v for v, _ in s]; h = h[:h.index("X")] if x else h
    done = set(h); return h + [v for v in use if v not in done]
def first_use(tokens):
    u = []
    for x in tokens:
        for m in RX.finditer(x):
            k = int(m[1], 0)
            if k not in u: u.append(k)
    return u
def solve(f, func, seconds=20, dry=False, verbose=False):
    t = slots.Target(f, func); s = t.p.read_bytes().decode("utf-8"); crlf = "\r\n" in s; s = s.replace("\r\n", "\n"); a, b = span(s, func)
    hd, root, tail = split(s[a:b]); make = lambda r: hd + "{\n" + body(r, 1) + "}" + tail
    par = hd[hd.rindex("("):]; x = not re.match(r"\(\s*(void)?\s*\)", par) or "::" in hd.split("(")[0]
    pull = []
    for i, n in enumerate(root.body):                      # "T v = e;" becomes "T v;" at the top and "v = e;" in place, so that v can move
        d = scopes.decl(n)
        if d and d[4] is not None and not d[3] and not d[4].strip(" =").startswith("{") and "const" not in d[0]:
            pull.append(N("s", t=scopes.head(d))); root.body[i] = N("s", t=f"{d[2]} = {d[4].strip().lstrip('=').strip()}")
    lead = next((j for j, n in enumerate(root.body) if not scopes.decl(n)), 0); late = [n for n in root.body[lead:] if scopes.decl(n) and n not in pull and scopes.decl(n)[4] is None]
    if late: root.body = root.body[:lead] + late + [n for n in root.body[lead:] if not any(n is q for q in late)]
    if pull: k = max([i for i, n in enumerate(root.body[:next((j for j, n in enumerate(root.body) if not scopes.decl(n)), 0)])], default=-1) + 1; root.body[k:k] = pull
    with tempfile.TemporaryDirectory(prefix="slv_", dir=R / "build/w10", ignore_cleanup_errors=True) as tmp:
        src = make(root); top = slots.quick_head(t, s[:a], src, tmp); g = scopes.measure(t, top, [src], tmp, 0)[0]
        if not g[0]: print(func, "does not compile"); return
        if g[1]: print(func, "is exact"); return
        ds = [(i, scopes.decl(n)) for i, n in enumerate(root.body)]; ds = [(i, d) for i, d in ds if d and d[2] in g[2]]
        inner = {}
        off = sorted(g[2].values()); allm = sorted(set(g[3]) | set(off)); size = {}
        for i, d in ds:                                    # size: from the type, or the distance to the next slot
            o = g[2][d[2]]; k = SIZE.get(d[0].split()[-1].replace("undefined1", "char").replace("undefined2", "short")) if not d[1].strip() and not d[3] else None
            base = 4 if "*" in d[1] else SIZE.get(d[0].split()[-1]) or (4 if scopes.FOUR.match(d[0].strip()) else STRUCT.get(d[0].split()[-1])); dims = re.findall(r"\[(\w+)\]", d[3])
            if base and all(re.fullmatch(r"\d+|0x[0-9a-fA-F]+", q) for q in dims):
                k = base
                for q in dims: k *= int(q, 0)
            prev = max([q for q in allm if q < o], default=0); size[d[2]] = k or (4 if "*" in d[1] and not d[3] or scopes.FOUR.match(d[0].strip()) and not d[3] else 0) or o - prev
        name = {v: k for k, v in g[2].items()}; top_names = [d[2] for _, d in ds]
        # the return value: the slot read just before the epilogue
        ro = next((int(RX.search(t.ot[i - 1])[1], 0) for i in range(len(t.ot) - 1, 0, -1) if "mov esp" in t.ot[i] or t.ot[i].startswith("leave") if RX.search(t.ot[i - 1])), None)
        inv = {o: m for m, o in g[3].items()}; rm = inv.get(ro); ret = rm is not None and name.get(rm) is None
        if ret: name[rm] = "RET"
        orig = [name.get(inv.get(o), f"?{o:x}") for o in sorted(first_use(t.ot))]; mine = [name.get(m, f"?{g[3].get(m, m):x}") for m in allm]
        use = [name.get(inv.get(o), f"?{o:x}") for o in first_use(t.ot)]; keep = set(top_names) | ({"RET"} if ret else set())
        dec = [(d[2], size[d[2]]) for _, d in ds]; fit = []; lab = {}
        for k, x in [(k, x) for x in (x, not x) for k in range(0, 60)]:                             # which hidden temporary sits where: the head of the model must cover our own layout
            q = predict(dec, k, ret, x, []); z = {}
            if len(q) > len(mine) or any((v[0] == "~") != (m[0] == "?") or v[0] != "~" and v != m for v, m in zip(q, mine)): continue
            z = {m: v for v, m in zip(q, mine) if v[0] == "~"}
            rest = [v for v in mine[len(q):] if v in keep]
            if rest != [v for v in use if v in keep and v not in q]: continue
            fit.append((k, x)); lab[k, x] = z
        if verbose: print("want", orig, "\nmine", mine, "\ndecl", dec, "ret", ret, "x", x, "fits", fit, lab)
        if not fit: print(f"{func}: the model does not reproduce our own layout ({g[0]:.4f})"); return
        low = [99]; rnd = random.Random(1); t0 = time.time(); found = {}; want0 = orig
        for no, (k, x) in enumerate(fit):
            p = dec[:]; z = lab[k, x]; mark = keep | {f'~{i}' for i in range(k) if f'~{i}' in z.values()}; rel = lambda q: [v for v in q if v in mark]
            want = rel([z.get(v, v) for v in want0]); usek = [z.get(v, v) for v in use]; pos = {v: i for i, v in enumerate(want)}
            def cost(p):
                q = rel(predict(p, k, ret, x, usek)); return sum(pos.get(v, -9) != i for i, v in enumerate(q))
            c = cost(p); end = t0 + seconds * (no + 1) / len(fit); stall = 0; mineq = 0
            while time.time() < end and mineq < max(4, 48 // len(fit)):
                q = p[:]
                for _ in range(rnd.choice((1, 1, 2, 3))):
                    i, j = rnd.randrange(len(q)), rnd.randrange(len(q))
                    if rnd.random() < .5: q[i], q[j] = q[j], q[i]
                    else: q.insert(j, q.pop(i))
                e = cost(q); stall += 1
                if e < low[0]: low = [e, k, [v for v, _ in q], rel(predict(q, k, ret, x, usek))]
                if e < c or e == c and rnd.random() < .5 or rnd.random() < .002:
                    if e < c: stall = 0
                    p, c = q, e
                if c == 0: mineq += tuple(v for v, _ in p) not in found; found.setdefault(tuple(v for v, _ in p), k); p = dec[:]; rnd.shuffle(p); c = cost(p)
                if stall > 3000: p = dec[:]; rnd.shuffle(p); c = cost(p); stall = 0
        if not found and verbose: print("closest", low)
        if not found: print(f"{func}: no declaration order gives the original's layout (temporaries {fit[:6]}); a scope, parameter or type is different"); return
        plain = [i for i, d in ds if d[4] is None]; V = []
        for p in list(found)[:240]:
            r = root.copy(); D = {d[2]: d for _, d in ds}
            if any(D[v][4] is not None for v in p) and [v for v in p if D[v][4] is not None] != [d[2] for _, d in ds if d[4] is not None]: continue
            seq = [v for v in p]; init = [i for i, d in ds if d[4] is not None]
            if init: continue_ok = True
            idx = [i for i, _ in ds]; nodes = {d[2]: root.body[i] for i, d in ds}; ok = True
            if init:                                       # declarations with a value stay where they are; others may only go around them
                r.body = [n for i, n in enumerate(r.body) if i not in plain]; at = {d[2]: next(q for q, n in enumerate(r.body) if n.k == "s" and n.t == root.body[i].t) for i, d in ds if d[4] is not None}
                pend = []; ins = []
                for v in seq:
                    if D[v][4] is None: pend.append(v)
                    else: ins.append((at[v], pend)); pend = []
                last = max(at.values()) + 1; ins.append((last, pend))
                for q, vs in reversed(ins): r.body[q:q] = [N("s", t=scopes.head(D[v])) for v in vs]
            else:
                for i, v in zip(idx, seq): r.body[i] = N("s", t=scopes.head(D[v]))
            V.append(make(r))
        res = []
        for i in range(0, len(V), 12): res += scopes.measure(t, top, V[i:i + 12], tmp, 1 + i)
        if not res: print(f"{func}: orders found, none can be written"); return
        i = max(range(len(V)), key=lambda i: (res[i][1], res[i][0])); print(f"{func}: {g[0]:.4f} -> {'EXACT' if res[i][1] else '%.4f' % res[i][0]} ({len(found)} orders)")
        if not dry and (res[i][1] or res[i][0] > g[0] + .001):
            z = s[:a] + V[i] + s[b:]; t.p.write_bytes((z.replace("\n", "\r\n") if crlf else z).encode("utf-8"))
if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0]); ap.add_argument("file"); ap.add_argument("funcs", nargs="+"); ap.add_argument("--seconds", type=float, default=15); ap.add_argument("--dry", action="store_true"); ap.add_argument("-v", action="store_true"); a = ap.parse_args()
    for x in a.funcs:
        try: solve(a.file, x, a.seconds, a.dry, a.v)
        except Exception as e: print(f"{x}: {type(e).__name__}: {str(e)[:150]}")
