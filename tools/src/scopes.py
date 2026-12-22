"""scopes.py FILE FUNC... [--seconds N] [--dry] | FILE... --all [--min S] [--jobs N]: search for the scope each local is declared in.

-od code gives every scope its own run of stack slots, after those of the function's temporaries, so a function that differs only in [ebp-n]
has its locals declared in other places than the original.  Tried at random, keeping the best few: a declaration moved within its block, into
or out of the block that uses it, joined with its first assignment (at any depth: `sink`) or split from it; a loop counter declared in the `for`; a run of statements
wrapped in a block of its own or unwrapped.  Meaning is unchanged.  See docs of the slot rule in trek/MATCH.md."""
import argparse, contextlib, csv, multiprocessing, os, pathlib, random, re, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
sys.path[:0] = [str(pathlib.Path(__file__).resolve().parent)]
import slots, permute as PM
from permute import N, P, split, body, show, walk
from slots import R
from collections import Counter, defaultdict
from difflib import SequenceMatcher
from put_funcs import span
D = re.compile(r"^((?:(?:unsigned|signed|const|struct|static)\s+)*[A-Za-z_]\w*(?:\s+(?:int|char|short|long))?)(\s*\**\s*|\s+)([A-Za-z_]\w*)((?:\[[^\]]*\])*)(?:\s*=(?!=)\s*(.*))?$", re.S)
NOT = {"return", "goto", "delete", "else", "case", "break", "continue", "new"}
def decl(n):
    """(type, stars, name, array, initialiser) of a declaration statement."""
    if n.k != "s": return None
    m = D.match(n.t)
    if not m or m.group(1).split()[0] in NOT or m.group(1).startswith("static") or not (m.group(2)): return None
    if "," in re.sub(r"\([^()]*\)|\[[^\]]*\]", "", m.group(5) or "") and m.group(5) and "(" not in m.group(5): return None
    return m.groups()
def head(d): return f"{d[0]}{d[1]}{d[2]}{d[3]}"
def uses(n, v): return re.search(r"(?<![\w.>])%s\b" % re.escape(v), show(n)) is not None
def struct_type(d): return d[3] or not re.search(r"\*", d[1]) and re.match(r"[A-Z]", d[0])

def mutate(root, rnd):
    """One random change of a copy of the tree, or None."""
    c = root.copy(); bs = list(walk(c)); parent = {}
    for b in bs:
        for x in b.body:
            for y in (x if x.k == "block" else None, getattr(x, "a", None), getattr(x, "b", None)):
                if isinstance(y, N) and y.k == "block": parent[id(y)] = (b, x)
    ds = [(b, i, decl(x)) for b in bs for i, x in enumerate(b.body) if decl(x)]
    kind = rnd.choice(("move", "move", "move", "in", "in", "out", "join", "split", "wrap", "unwrap", "for", "inall", "sink", "sink", "sink"))
    if kind in ("wrap", "unwrap"):
        if kind == "unwrap":
            q = [(b, i) for b in bs for i, x in enumerate(b.body) if x.k == "block"]
            if not q: return None
            b, i = rnd.choice(q); names = {decl(x)[2] for x in b.body if decl(x)}
            if any(decl(x) and decl(x)[2] in names for x in b.body[i].body): return None
            b.body[i:i + 1] = b.body[i].body; return c
        b = rnd.choice(bs) if rnd.random() < .4 else c
        n = len(b.body); i = rnd.randrange(n) if n else 0; j = n - (1 if n and re.match(r"return\b", getattr(b.body[-1], "t", "") or "") else 0) if rnd.random() < .7 else rnd.randint(i, n)
        if j - i < 1 or any(x.k == "label" for x in b.body[i:j]): return None
        for x in b.body[i:j]:
            if decl(x) and any(uses(y, decl(x)[2]) for y in b.body[j:]): return None
        b.body[i:j] = [N("block", body=b.body[i:j], tail="")]; return c
    if not ds: return None
    b, i, d = rnd.choice(ds); v = d[2]; n = b.body[i]
    if kind == "move":
        if d[4] is not None: return None
        f = next((k for k, x in enumerate(b.body) if k != i and uses(x, v)), len(b.body))
        b.body.pop(i); f -= f > i; same = [k for k in range(f + 1) if k == 0 or decl(b.body[k - 1]) or k == f] ; j = rnd.choice(same)
        if j == i: return None
        b.body.insert(j, n); return c
    if kind == "in":
        if d[4] is not None: return None
        q = [x for k, x in enumerate(b.body) if k != i and uses(x, v)]
        if len(q) != 1 or q[0].k == "s": return None
        x = q[0]; kids = [y for y in (x if x.k == "block" else None, getattr(x, "a", None), getattr(x, "b", None)) if isinstance(y, N)]
        kk = [y for y in kids if any(uses(z, v) for z in y.body)]
        if not kk or hasattr(x, "c") and re.search(r"\b%s\b" % v, x.c) : return None
        b.body.pop(i)
        for y in kk:
            if len(kk) == 1 and x.k == "switch": pass
            y.body.insert(0, N("s", t=n.t))
        return c
    if kind == "inall":                                    # every pointer or counter that one block alone uses goes there
        done = 0
        for k in range(len(c.body) - 1, -1, -1):
            z = decl(c.body[k])
            if not z or z[4] is not None: continue
            q = [x for m, x in enumerate(c.body) if m != k and uses(x, z[2])]
            if len(q) == 1 and q[0].k == "if" and not re.search(r"\b%s\b" % z[2], q[0].c) and rnd.random() < .6:
                kk = [y for y in (q[0].a, q[0].b) if isinstance(y, N) and any(uses(w, z[2]) for w in y.body)]; t = c.body.pop(k).t; done += 1
                for y in kk: y.body.insert(0, N("s", t=t))
        return c if done else None
    if kind == "out":
        if id(b) not in parent: return None
        pb, px = parent[id(b)]
        if any(decl(x) and decl(x)[2] == v for x in pb.body) or any(uses(x, v) for x in pb.body if x is not px): return None
        if d[4] is not None:
            if d[3]: return None
            b.body[i] = N("s", t=f"{v} = {d[4]}", lead=n.lead)
        else: b.body.pop(i)
        k = next(k for k, x in enumerate(pb.body) if x is px); s = [k] + [z for z in range(k) if decl(pb.body[z])]; pb.body.insert(rnd.choice(s), N("s", t=head(d))); return c
    if kind == "join":
        if d[4] is not None or d[3]: return None
        q = next((k for k, x in enumerate(b.body) if k > i and uses(x, v)), None)
        if q is None or b.body[q].k != "s": return None
        m = re.match(r"^%s = (.*)$" % re.escape(v), b.body[q].t, re.S)
        if not m or re.search(r"\b%s\b" % v, m.group(1)) or any(x.k == "label" for x in b.body[q:]): return None
        b.body[q].t = f"{head(d)} = {m.group(1)}"; b.body.pop(i); return c
    if kind == "split":
        if d[4] is None or d[3] or d[4].startswith("{") or "&" in d[1]: return None
        b.body[i] = N("s", t=f"{v} = {d[4]}", lead=n.lead); s = [z for z in range(i + 1) if z == 0 or z == i or decl(b.body[z - 1])]
        b.body.insert(rnd.choice(s), N("s", t=head(d))); return c
    if kind == "sink":                                     # declared where it is first set, however deep: its slot then follows the temporaries made before
        if d[4] is not None or d[3]: return None
        at = b; b.body.pop(i); spots = []
        while True:
            q = [k for k, x in enumerate(at.body) if uses(x, v)]
            if not q: break
            m = re.match(r"^%s = (.*)$" % re.escape(v), at.body[q[0]].t, re.S) if at.body[q[0]].k == "s" else None
            if m:
                if not re.search(r"\b%s\b" % v, m.group(1)) and not any(x.k == "label" for x in at.body[q[0]:]): spots.append((at, q[0], m.group(1)))
                break
            x = at.body[q[0]]; kids = [y for y in (x if x.k == "block" else None, getattr(x, "a", None), getattr(x, "b", None)) if isinstance(y, N) and any(uses(z, v) for z in y.body)]
            if len(q) != 1 or len(kids) != 1 or hasattr(x, "c") and re.search(r"\b%s\b" % v, x.c): break
            at = kids[0]
        if not spots: return None
        at, q, e = spots[0]; at.body[q] = N("s", t=f"{head(d)} = {e}", lead=getattr(at.body[q], "lead", "")); return c
    if kind == "for":
        if d[4] is not None or d[3]: return None
        q = [x for k, x in enumerate(b.body) if k != i and uses(x, v)]
        if not q or q[0].k != "for" or not re.match(r"\s*%s = " % v, q[0].c): return None
        q[0].c = f"{head(d)}{q[0].c.strip()[len(v):]}"; b.body.pop(i); return c
    return None

RX = re.compile(r"\[(?:e\w\w \+ )?ebp - (0x[0-9a-f]+|\d+)\]")
def measure(t, top, texts, tmp, k):
    """[(score, exact, {local: slot}, {my slot: the original's slot})] of several versions, from one compile."""
    V = slots.V; d = pathlib.Path(tempfile.mkdtemp(prefix=f"m{k}_", dir=tmp)); src = d / t.p.name; obj = d / "m.obj"
    pat = re.compile(r"(?<!\w)%s(?=\s*\()" % re.escape(t.func)); bad = [(0.0, False, {}, {})] * len(texts)
    src.write_text(top + "\n".join(pat.sub(f"{t.func}__v{i:03}", b, count=1) for i, b in enumerate(texts)) + "\n", "utf-8", newline="\n")
    ok, _ = V.compile_obj(src, obj)
    if not ok or not obj.is_file(): return bad
    code, mask = V.omf_text(obj); fl = sorted(V.omf_publics(obj)); loc = defaultdict(dict); cur = None; out = list(bad)
    for r in slots.OL.records(slots.OL.segdata(str(obj))):
        if r[1] in (0x24, 0x21, 0x25, 0x22):
            nm = re.findall(rb"%s__v(\d{3})" % re.escape(t.func).encode(), r); cur = int(nm[-1]) if nm else None
        elif r[1] == 0x11 and cur is not None and r[2] in (0x10, 0x11, 0x12):
            z = {0x10: 1, 0x11: 2, 0x12: 4}[r[2]]; off = -int.from_bytes(r[3:3 + z], "little", signed=True)
            if off > 0: loc[cur][r[4 + z + (1 if r[3 + z] & 0x80 else 0):].decode("latin1")] = off
    M = lambda x: [RX.sub("[S]", y) for y in x]; mo = M(t.ot)
    for i, (o, n) in enumerate(fl):
        m = re.search(r"(?<!\w)(?:W\?)?_?" + re.escape(t.func) + r"__v(\d{3})(?!\w)", n)
        if not m: continue
        v = int(m.group(1)); e = next((q for q, _ in fl[i + 1:] if q > o), len(code)); g = t.grade(code, mask, o, e); votes = defaultdict(Counter)
        if not g[1]:
            mine = V._tokens(V.normalize(t.va, t.raw, t.fixes, o, code[o:e][:len(t.raw) + 64], mask)[1])
            for tag, i1, i2, j1, j2 in SequenceMatcher(None, mo, M(mine), autojunk=False).get_opcodes():
                if i2 - i1 == j2 - j1 and tag in ("equal", "replace"):
                    for x, y in zip(t.ot[i1:i2], mine[j1:j2]):
                        x, y = RX.search(x), RX.search(y)
                        if x and y: votes[int(y.group(1), 0)][int(x.group(1), 0)] += 1
        out[v] = (g[0], g[1], loc[v], {a: c.most_common(1)[0][0] for a, c in votes.items()})
    return out
FOUR = re.compile(r"(?:(?:unsigned|signed|const)\s*)*(?:int|long|unsigned|uint|dword|undefined4|float|size_t|ulong)?$")
def size(d):
    if d[3]: return d[0] + d[3]
    return 4 if "*" in d[1] or FOUR.match(d[0].strip()) else 2 if re.search(r"short|word|undefined2", d[0]) else 1 if re.search(r"char|byte|bool|undefined1", d[0]) else d[0]
def assign(root, loc, m):
    """Rearranges same-sized declarations so that each local moves to the place whose slot the original gives it: the slot only depends on the place."""
    c = root.copy(); place = {}
    for b in walk(c):
        for i, x in enumerate(b.body):
            d = decl(x)
            if d and d[4] is None and d[2] in loc and d[2] not in place: place[d[2]] = (b, i, d)
    at = {loc[v]: v for v in place}; want = {v: m.get(loc[v], loc[v]) for v in place}; new = {}
    for v, w in want.items():
        u = at.get(w)
        if u and u != v and size(place[u][2]) == size(place[v][2]) and place[u][0] is place[v][0]: new[v] = u
    free = [v for v in place if v not in new.values() and v in new or v in new.values() and v not in new]      # open chains: close them
    if not new: return None
    tgt = dict(new); taken = set(new.values())
    for v in place:
        if v in taken and v not in tgt:                  # its place is taken: give it one that nobody wants
            u = next((x for x in tgt if x not in taken and size(place[x][2]) == size(place[v][2]) and place[x][0] is place[v][0]), None)
            if u is None: return None
            tgt[v] = u; taken.add(u)
    if sorted(tgt) != sorted(set(tgt.values())): return None
    old = {v: place[v] for v in tgt}
    for v, u in tgt.items(): old[u][0].body[old[u][1]] = N("s", t=head(old[v][2]))
    return c

LOCK = None
def init(l):
    global LOCK; LOCK = l
def solve(f, func, seconds, dry=False, extra=0):
    t = slots.Target(f, func); raw = t.p.read_bytes(); crlf = b"\r\n" in raw; s = raw.decode("utf-8").replace("\r\n", "\n"); a, b = span(s, func)
    try: hd, root, tail = split(s[a:b])
    except (PM.Bad, AssertionError, IndexError, AttributeError) as e: print(f"{func}: not parsed ({type(e).__name__})", flush=True); return
    if extra:                                              # parameters nobody uses still take part in the sort: a wrong count moves the locals
        i = hd.rindex(")"); j = hd.rindex("(", 0, i); old = hd[j + 1:i].strip()
        if extra > 0: hd = hd[:j + 1] + ", ".join(([] if old in ("", "void") else [old]) + [f"int unused_arg{k + 1}" for k in range(extra)]) + hd[i:]
    make = lambda r: hd + "{\n" + body(r, 1) + "}" + tail
    t0 = time.time(); rnd = random.Random(len(func) * 7919 + int(t0)); n = 0
    with tempfile.TemporaryDirectory(prefix="scp_", dir=R / "build/w10", ignore_cleanup_errors=True) as tmp:
        first = t.score(s, tmp, 0); base = t.score(s[:a] + make(root) + s[b:], tmp, 0)
        if first[1]: return
        if extra: first = (first[0], False)
        if not base[0] or base[0] < first[0] - (.4 if extra else .03): print(f"{func}: rewritten form differs ({first[0]:.4f} vs {base[0]:.4f})", flush=True); return
        top = slots.quick_head(t, s[:a], make(root), tmp); pool = [(base[1], base[0], root)]; seen = {make(root)}; k = 0
        def run(part):
            r = measure(t, top, [x[0] for x in part], tmp, k)
            if not any(x[0] for x in r):
                if len(part) == 1 or time.time() - t0 > seconds: return r
                h = len(part) // 2; return run(part[:h]) + run(part[h:])
            return r
        def agree(g): return sum(p == q for p, q in g[3].items()) / max(1, len(g[3]))
        pool = [(base[1], base[0], root)]; fixes = [root]
        while not pool[0][0] and time.time() - t0 < seconds:
            k += 1; cand = []; tries = 0
            for r in fixes[:20]:
                x = make(r)
                if x not in seen or r is root and k == 1: seen.add(x); cand.append((x, r))
            fixes = []
            while len(cand) < 24 and tries < 600:
                tries += 1; r = rnd.choice(pool[:1 + min(len(pool) - 1, tries % 8)])[2]
                for _ in range(rnd.choice((1, 1, 1, 2, 2, 3, 4))): r = mutate(r, rnd) or r
                x = make(r)
                if x not in seen: seen.add(x); cand.append((x, r))
            if not cand: break
            for (x, r), g in zip(cand, run(cand)):
                if g[0]:
                    pool.append((g[1], g[0], r)); n += 1
                    f = None if g[1] else assign(r, g[2], g[3])
                    if f: fixes.append(f)
            pool.sort(key=lambda x: (-x[0], -x[1])); pool = pool[:10]
        e = pool[0]; final = t.score(s[:a] + make(e[2]) + s[b:], tmp, 0)
    good = final[1] or not extra and final[0] > first[0] + .002
    print(f"{func}{'+%d args' % extra if extra else ''}: {first[0]:.4f} -> {'EXACT' if final[1] else '%.4f' % final[0]} ({time.time() - t0:.0f}s, {n})", flush=True)
    if good and not dry:
        with LOCK or contextlib.nullcontext():
            cur = t.p.read_bytes().decode("utf-8").replace("\r\n", "\n"); a, b = span(cur, func); r = cur[:a] + make(e[2]) + cur[b:]; t.p.write_bytes((r.replace("\n", "\r\n") if crlf else r).encode("utf-8"))
def safe(a):
    try: solve(*a)
    except Exception as e: print(f"{a[1]}: {type(e).__name__}: {str(e)[:120]}", flush=True)
if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0]); ap.add_argument("names", nargs="+"); ap.add_argument("--seconds", type=int, default=40); ap.add_argument("--jobs", type=int, default=5)
    ap.add_argument("--dry", action="store_true"); ap.add_argument("--all", action="store_true"); ap.add_argument("--args", type=int, default=0, help="also try with 1..N more (unused) parameters"); ap.add_argument("--min", type=float, default=.85); ap.add_argument("--skip", help="file of VAs to leave out"); a = ap.parse_args()
    if a.all:
        skip = set(open(a.skip).read().split()) if a.skip else set()
        rows = [r for r in csv.DictReader(open(R / "build/w10/match_rows.tsv", encoding="utf-8"), delimiter="\t") if r["exact"] != "1" and r["file"] in a.names and float(r["similarity"]) >= a.min and r["va"].lstrip("0") not in skip]
        work = [(r["file"], r["name"], a.seconds, a.dry) for r in rows]
    else: work = [(a.names[0], x, a.seconds, a.dry) for x in a.names[1:]]
    if a.args: work = [w + (k,) for w in work for k in range(1, a.args + 1)]
    with multiprocessing.Pool(min(a.jobs, len(work) or 1), init, (multiprocessing.Lock(),)) as p:
        for _ in p.imap_unordered(safe, work, 1): pass
