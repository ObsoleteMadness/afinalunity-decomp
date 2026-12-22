"""Site-by-site search over the *types* in a function: pointer or integer arithmetic, signedness, field width, truth tests, casts, prefix/postfix.

  python tools/src/retype.py FILE FUNC... [--seconds N] [--dry]      |  python tools/src/retype.py --all [--min S] [--seconds N] [--jobs N]
permute.py rewrites statements; this one rewrites how a value is read.  Each candidate changes one place, every place is scored on its own (24
versions a compile), and all that help are kept together.  Rewrites keep the value: a changed integer type is accepted only for a local or a
parameter whose uses then compile to more of the original's code, so read a changed declaration before relying on it.   [asm]"""
import argparse, contextlib, csv, multiprocessing, os, pathlib, re, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
sys.path[:0] = [str(pathlib.Path(__file__).resolve().parent)]
import slots
from slots import R
from put_funcs import span

INTT = r"(?:unsigned int|unsigned char|unsigned short|unsigned long|signed char|unsigned|undefined[124]?|uint|ushort|byte|short|char|dword|long|int)"
TYPES = ["int", "uint", "long", "unsigned long", "short", "unsigned short", "signed char", "unsigned char"]

def compound_ok(op, rhs):
    """May `x = x op rhs` be written `x op= rhs`?  Not when rhs has an operator of its own that would bind to `x op` first: `x * 120 / 100` is
    not `x *= 120 / 100` (that broke the archive directory and the music volume), nor `x - a + b` `x -= a + b`."""
    d = 0; flat = ""
    for c in rhs:
        d -= c in ")]"; flat += c if d == 0 and c not in "([" else " "; d += c in "(["
    flat = flat.replace("->", "  "); ops = set(re.findall(r"<<|>>|[-+*/%&|^<>=?]", flat.strip().lstrip("-*&!~")))
    return not ops or op in "+-" and ops <= set("*/%")
def close(s, i):
    d = 0
    for j in range(i, len(s)):
        if s[j] in "([": d += 1
        elif s[j] in ")]":
            d -= 1
            if not d: return j
    return -1

def top_split(e, ops="+"):
    d = 0; out = []; last = 0
    for i, c in enumerate(e):
        if c in "([": d += 1
        elif c in ")]": d -= 1
        elif c in ops and not d and i and e[i - 1] == " " and e[i + 1:i + 2] == " ": out.append(e[last:i].strip()); last = i + 1
    return out + [e[last:].strip()]

def sites(s):
    """(start, end, replacement) candidates over the function text `s`."""
    out = []; put = lambda a, b, r: out.append((a, b, r)) if s[a:b] != r else None
    b0 = s.index("{")
    # dereferences *(T *)( sum )
    for m in re.finditer(r"\*\((%s|float|double|\w+(?: \*)?) ?\*\)\(" % INTT, s):
        o = m.end() - 1; c = close(s, o)
        if c < 0 or m.start() < b0: continue
        T = m.group(1); inner = s[o + 1:c]; p = top_split(inner)
        if len(p) >= 2 and "?" not in inner:
            for k in range(len(p)):
                if re.fullmatch(r"0x[0-9a-f]+|\d+", p[k]) or p[k].startswith("(char *)"): continue
                q = p[:]; q[k] = "(char *)" + (p[k] if re.fullmatch(r"[&*]?[\w.\->\[\]]+(\(.*\))?", p[k]) and close(p[k] + ")", 0) else f"({p[k]})"); put(m.start(), c + 1, f"*({T} *)(" + " + ".join(q) + ")")
            for a in range(len(p)):
                for b in range(a + 1, len(p)):
                    q = p[:]; q[a], q[b] = q[b], q[a]; put(m.start(), c + 1, f"*({T} *)(" + " + ".join(q) + ")")
                    for k in (a, b):
                        if not re.fullmatch(r"0x[0-9a-f]+|\d+", q[k]) and not q[k].startswith("(char *)"): z = q[:]; z[k] = f"(char *)({q[k]})"; put(m.start(), c + 1, f"*({T} *)(" + " + ".join(z) + ")")
            sz = {"int": 4, "undefined4": 4, "uint": 4, "float": 4, "short": 2, "undefined2": 2}.get(T, 4 if "*" in T else 0)
            for k in range(len(p)):                                    # base + i * size  ->  ((T *)base)[i]
                mm = re.fullmatch(r"(.+) (?:\* (4|2)|<< (2|1))", p[k])
                if mm and sz and int(mm.group(2) or 0) == sz or mm and sz and mm.group(3) and 1 << int(mm.group(3)) == sz:
                    rest = [x for j, x in enumerate(p) if j != k]; n = [x for x in rest if re.fullmatch(r"0x[0-9a-f]+|\d+", x)]; v = [x for x in rest if x not in n]
                    if len(v) == 1:
                        base = f"((char *){v[0]}" + (f" + {n[0]}" if n else "") + ")"
                        put(m.start(), c + 1, f"(({T} *){base})[{mm.group(1)}]"); put(m.start(), c + 1, f"(({T} *){base})[(int)({mm.group(1)})]"); put(m.start(), c + 1, f"*(({T} *){base} + {mm.group(1)})")
                        if len(n) == 1 and int(n[0], 0) % sz == 0: put(m.start(), c + 1, f"(({T} *){v[0]})[{mm.group(1)} + {int(n[0], 0) // sz}]")
                        w = f"struct {{ char pad[{n[0]}]; {T} item[1]; }}" if n else ""
        # width / shift of a read: *(int *)(p + N) >> 0x18
        t = re.match(r" >> (0x18|24|0x10|16)", s[c + 1:])
        mm = re.fullmatch(r"(.+) \+ (0x[0-9a-f]+|\d+)", inner)
        if t and mm and T in ("int", "undefined4"):
            hi = t.group(1) in ("0x18", "24"); off = int(mm.group(2), 0) + (3 if hi else 2); e = c + 1 + t.end()
            for ty in (("signed char", "char", "unsigned char") if hi else ("short", "unsigned short")):
                for w in ("%s", "(int)%s"): put(m.start(), e, w % f"*({ty} *)({mm.group(1)} + {off:#x})")
        if T in ("undefined1", "char", "byte", "signed char", "unsigned char", "uchar"):
            for ty in ("signed char", "unsigned char", "char"): put(m.start(), c + 1, f"*({ty} *)({inner})")
        if T in ("undefined2", "short", "ushort", "unsigned short"):
            for ty in ("short", "unsigned short"): put(m.start(), c + 1, f"*({ty} *)({inner})")
        if T in ("undefined4", "int", "uint", "unsigned", "unsigned int"):
            for ty in ("int", "unsigned", "long"): put(m.start(), c + 1, f"*({ty} *)({inner})")
        if s[c + 1:c + 2] != "" and not re.match(r"\s*([-+*/|&^]|<<|>>)?=(?!=)", s[c + 1:]) and T != "float":
            put(m.start(), c + 1, "(int)" + s[m.start():c + 1])
    # tests against zero
    for m in re.finditer(r"(\([^()\n]*\)|[\w.\->\[\]]+(?:\([^()\n]*\))?|\*\([^()\n]+\)\([^()\n]*\)) (!=|==) (0|'\\0'|\(char \*\)0x0|\(int \*\)0x0|0x0|\(signed char\)'\\0'|\(char\)0)(?=[ );,?])", s):
        if m.start() < b0: continue
        x = m.group(1); n = "!" if m.group(2) == "==" else ""
        put(*m.span(), n + x); put(*m.span(), f"{x} {m.group(2)} (char)0"); put(*m.span(), f"{x} {m.group(2)} 0"); put(*m.span(), f"(int){x} {m.group(2)} 0"); put(*m.span(), f"(({x} {m.group(2)} 0) ? 1 : 0)")
    for m in re.finditer(r"(?<=[(&|] )?\(([^()]+ & [^()]+)\) (!=|==) 0", s): put(*m.span(), f"(({m.group(1)}) {m.group(2)} 0 ? 1 : 0)"); put(*m.span(), f"((({m.group(1)}) ? 1 : 0) {m.group(2)} 0)")
    # comparisons with a constant one off, and signedness of a compare
    for m in re.finditer(r"([\w.\->\[\]]+) (<=|<|>=|>) (0x[0-9a-f]+|\d+|[\w.\->\[\]]+)(?=[ );])", s):
        if m.start() < b0: continue
        x, op, y = m.groups()
        for k in ("(int)", "(unsigned)"):
            put(*m.span(), f"{k}{x} {op} {y}")
            if not y[0].isdigit(): put(*m.span(), f"{x} {op} {k}{y}"); put(*m.span(), f"{k}{x} {op} {k}{y}")
    # casts that the draft added
    for m in re.finditer(r"\((%s)\)(?=[\w*(&])" % INTT, s):
        if m.start() > b0: put(*m.span(), ""); [put(*m.span(), f"({t})") for t in ("int", "unsigned", "short", "signed char", "unsigned char") if t != m.group(1)]
    # step operators
    for m in re.finditer(r"([\w.\->\[\]]+) (?:\+= -1|= \1 \+ -1|= \1 - 1|-= 1)(?=[;,)])", s): [put(*m.span(), r) for r in (f"{m.group(1)}--", f"--{m.group(1)}", f"{m.group(1)} -= 1", f"{m.group(1)} = {m.group(1)} - 1")]
    for m in re.finditer(r"([\w.\->\[\]]+) (?:\+= 1|= \1 \+ 1)(?=[;,)])", s): [put(*m.span(), r) for r in (f"{m.group(1)}++", f"++{m.group(1)}", f"{m.group(1)} += 1", f"{m.group(1)} = {m.group(1)} + 1")]
    for m in re.finditer(r"(?<![\w)\]])(\+\+|--)([\w.\->\[\]]+)|([\w.\->\[\]]+)(\+\+|--)", s):
        o, v = (m.group(1), m.group(2)) if m.group(1) else (m.group(4), m.group(3)); [put(*m.span(), r) for r in (f"{v}{o}", f"{o}{v}", f"{v} {o[0]}= 1", f"{v} = {v} {o[0]} 1")]
    for m in re.finditer(r"([\w.\->\[\]]+) = \1 ([-+*/|&^]|<<|>>) ([^;,]+)(?=;)", s):
        if compound_ok(m.group(2), m.group(3)): put(*m.span(), f"{m.group(1)} {m.group(2)}= {m.group(3)}")
    for m in re.finditer(r"([\w.\->\[\]]+) ([-+*/|&^]|<<|>>)= ([^;,]+)(?=;)", s): put(*m.span(), f"{m.group(1)} = {m.group(1)} {m.group(2)} ({m.group(3)})")
    # sums of two terms, operand order and pointer-ness, outside a dereference
    for m in re.finditer(r"([\w.\->\[\]]+(?: \* (?:0x[0-9a-f]+|\d+))?) \+ ([\w.\->\[\]]+(?: \* (?:0x[0-9a-f]+|\d+))?)(?=[;,)\]])", s):
        if m.start() > b0: put(*m.span(), f"{m.group(2)} + {m.group(1)}")
    # x / 2**n and shifts, products
    for m in re.finditer(r"([\w.\->\[\]]+) >> ([1-9])(?=[ ;,)])", s): put(*m.span(), f"{m.group(1)} / {1 << int(m.group(2))}")
    for m in re.finditer(r"([\w.\->\[\]]+) << ([1-9])(?=[ ;,)])", s): put(*m.span(), f"{m.group(1)} * {1 << int(m.group(2))}")
    # declared types of locals and parameters
    for m in re.finditer(r"(?m)^([ \t]+(?:for \()?)(%s) (?=\w+(?:;| =|\[|,))" % INTT, s):
        if m.start() > b0: [put(m.start(2), m.end(2), t) for t in TYPES if t != m.group(2)]
    i = s.rfind("*/", 0, b0); i = 0 if i < 0 else i
    for m in re.finditer(r"(?<=[(,])(\s*)(%s) (?=\w+\s*[,)])" % INTT, s[i:b0]): [put(i + m.start(2), i + m.end(2), t) for t in TYPES if t != m.group(2)]
    m = re.search(r"(?m)^(%s)(?=\s+\w+\()" % INTT, s[i:b0])
    if m: [put(i + m.start(1), i + m.end(1), t) for t in ("int", "unsigned char", "signed char", "short", "uint") if t != m.group(1)]
    # statement that keeps a call's result only to test or return it
    seen = set(); return [x for x in out if not (x in seen or seen.add(x))]

def solve(f, func, seconds, dry):
    t = slots.Target(f, func); raw = t.p.read_bytes(); crlf = b"\r\n" in raw; s = raw.decode("utf-8").replace("\r\n", "\n"); a, b = span(s, func); cur = s[a:b]
    t0 = time.time(); n = 0
    with tempfile.TemporaryDirectory(prefix="ret_", dir=R / "build/w10", ignore_cleanup_errors=True) as tmp, ThreadPoolExecutor(2) as pool:
        first = best = t.score(s, tmp, 0)
        if first[1] or not first[0]: print(f"{func}: {'already exact' if first[1] else 'does not compile'}", flush=True); return
        def many(bodies):
            parts = [bodies[x:x + 24] for x in range(0, len(bodies), 24)]
            def run(kp):
                k, p = kp
                if time.time() - t0 > seconds: return [(0.0, False)] * len(p)
                r = t.score_many(s[:a], p, tmp, k)
                if len(p) > 1 and not any(x[0] for x in r): h = len(p) // 2; return run((k, p[:h])) + run((k, p[h:]))
                return r
            return [x for r in pool.map(run, enumerate(parts)) for x in r]
        tried = set()
        while not best[1] and time.time() - t0 < seconds:
            c = [(x, cur[:x[0]] + x[2] + cur[x[1]:]) for x in sites(cur)]; c = [x for x in c if x[1] not in tried]; tried |= {x[1] for x in c}
            if not c: break
            r = many([x[1] for x in c]); n += len(c); good = sorted(((q, x[0]) for q, x in zip(r, c) if (q[1], q[0]) > (best[1], best[0] + 1e-9)), key=lambda z: (-z[0][1], -z[0][0]))
            if not good: break
            # all helpful, non-overlapping changes together, then fall back to fewer
            take = []
            for q, x in good:
                if all(x[1] <= y[0] or x[0] >= y[1] for y in take): take.append(x)
            sets = [take[:k] for k in sorted({1, 2, 3, 4, 6, 8, 12, 16, 24, 32, len(take)}) if k <= len(take)]
            def app(xs):
                z = cur
                for p, e, w in sorted(xs, reverse=True): z = z[:p] + w + z[e:]
                return z
            bs = [app(x) for x in sets]; q = many(bs); k = max(range(len(bs)), key=lambda i: (q[i][1], q[i][0]))
            if (q[k][1], q[k][0]) <= (best[1], best[0]): k = 0; bs = [app(good[0][1:2])]; q = [good[0][0]]
            cur = bs[k]; best = q[k]
        final = t.score(s[:a] + cur + s[b:], tmp, 0)
        ok = (final[1], final[0]) > (first[1], first[0])
    print(f"{func}: {first[0]:.4f} -> {'EXACT' if final[1] else format(final[0], '.4f')} ({time.time() - t0:.0f}s, {n})", flush=True)
    if ok and not dry:
        with LOCK or contextlib.nullcontext():
            z = t.p.read_bytes().decode("utf-8").replace("\r\n", "\n"); a, b = span(z, func); z = z[:a] + cur + z[b:]; t.p.write_bytes((z.replace("\n", "\r\n") if crlf else z).encode("utf-8"))

LOCK = None
def init(l):
    global LOCK; LOCK = l
def safe(a):
    try: solve(*a)
    except Exception as e: print(f"{a[1]}: {type(e).__name__}: {str(e)[:100]}", flush=True)

if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0]); ap.add_argument("args", nargs="*"); ap.add_argument("--seconds", type=int, default=20); ap.add_argument("--dry", action="store_true")
    ap.add_argument("--all", action="store_true"); ap.add_argument("--min", type=float, default=0.0); ap.add_argument("--jobs", type=int, default=6); a = ap.parse_args()
    if a.all:
        rows = [r for r in csv.DictReader(open(R / "build/w10/match_rows.tsv", encoding="utf-8"), delimiter="\t") if r["exact"] != "1" and float(r["similarity"]) >= a.min and r["file"].endswith(".cpp") and (not a.args or r["file"] in a.args)]
        rows.sort(key=lambda r: -float(r["similarity"])); work = [(r["file"], r["name"], a.seconds, a.dry) for r in rows]
    else: work = [(a.args[0], x, a.seconds, a.dry) for x in a.args[1:]]
    with multiprocessing.Pool(min(a.jobs, max(1, len(work))), init, (multiprocessing.Lock(),)) as pool:
        for _ in pool.imap_unordered(safe, work, 1): pass
