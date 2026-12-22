"""typeflip.py FUNC... [--seconds N] [--dry] | --all [--min S] [--jobs N]: search the types and operand orders that decide -od register choice.

Watcom -od picks eax or edx for an operand by its declared signedness and by the order of the operands, so a wrong `unsigned` shows up as
swapped registers.  Tried one at a time, then combined: a global read as int/unsigned (`(*(int *)&g)`), a local or parameter declared the
other way, `*(int *)` against `*(unsigned *)`, an `(int)` cast removed, the operands of a sum or comparison swapped, `a = a + b` against
`a += b`.  Improvements are written; the meaning can change for comparisons, shifts and divisions, but there the instruction itself differs."""
import argparse, csv, multiprocessing, pathlib, random, re, sys, tempfile, time
sys.path[:0] = [str(pathlib.Path(__file__).resolve().parent)]
import slots, scopes
from declperm import index
from put_funcs import span
R = slots.R
ATOM = r"(?:\*\s*\([\w ]+\*+\s*\)\s*\((?:[^()]|\([^()]*\))*\)|\(\w+(?: \*)?\)\s*\w+|[A-Za-z_][\w.]*(?:->\w+)*(?:\[[^\[\]]*\])*|\d\w*)"
SUM = re.compile(r"(?<![*&)\-/%] )(?<![\w.>*&)])(" + ATOM + r") \+ (" + ATOM + r")(?!\s*[*/%(\[.]|\w|->)")
CMP = re.compile(r"(?:(?<=[(])|(?<=[&|] ))(" + ATOM + r") (<=|>=|<|>|==|!=) (" + ATOM + r")(?=\s*(?:\)|&&|\|\||;))")
FLIP = {"<": ">", ">": "<", "<=": ">=", ">=": "<=", "==": "==", "!=": "!="}
def edits(src, head):
    """[(start, end, text)] single changes of the function text."""
    out = []; br = src.index("{", src.index("(", src.rindex("*/", 0, src.index("{")) if "*/" in src[:src.index("{")] else 0)); body = src[br:]
    glob = set(re.findall(r"\bDAT_\w+", body)); macro = dict(re.findall(r"^#define[ \t]+(\w+)[ \t]+\(?(DAT_\w+)\)?[ \t]*(?:/\*.*)?$", head, re.M))
    for m in re.finditer(r"\b(\w+)\b", body):
        n = m.group(1); g = n if n in glob else macro.get(n)
        if not g: continue
        p, q = body[:m.start()].rstrip(), body[m.end():].lstrip()
        if p.endswith("&") and not p.endswith("&&") or q[:1] in "[.(" or q[:2] == "->": continue
        for ty in ("int", "unsigned"): out.append((br + m.start(), br + m.end(), f"(*({ty} *)&{g})"))
    for m in re.finditer(r"\b(unsigned int|undefined4|unsigned|uint|int)(?= \w+(?:;| = |,|\)))", src):
        if src.rfind("/*", 0, m.start()) > src.rfind("*/", 0, m.start()): continue
        out.append((m.start(), m.end(), "unsigned" if m.group(1) == "int" else "int"))
    for m in re.finditer(r"\*\s*\((unsigned int|undefined4|unsigned|uint|int)\s*\*\s*\)", body): out.append((br + m.start(), br + m.end(), "*(unsigned *)" if m.group(1) == "int" else "*(int *)"))
    for m in re.finditer(r"\((?:int|uint|unsigned|undefined4)\)\s*(?=[\w(*])", body): out.append((br + m.start(), br + m.end(), ""))
    for m in SUM.finditer(body): out.append((br + m.start(), br + m.end(), f"{m.group(2)} + {m.group(1)}"))
    for m in CMP.finditer(body): out.append((br + m.start(), br + m.end(), f"{m.group(3)} {FLIP[m.group(2)]} {m.group(1)}"))
    for m in re.finditer(r"(?m)^(\s*)([\w.\->\[\]]+) = \2 ([+\-*|&]) ([^;]+);", body): out.append((br + m.start(), br + m.end(), f"{m[1]}{m[2]} {m[3]}= {m[4]};"))
    for m in re.finditer(r"(?m)^(\s*)([\w.\->\[\]]+) ([+\-*|&])= ([^;]+);", body): out.append((br + m.start(), br + m.end(), f"{m[1]}{m[2]} = {m[2]} {m[3]} {m[4]};"))
    return out
def apply(src, es):
    for a, b, x in sorted(es, reverse=True): src = src[:a] + x + src[b:]
    return src
def clash(es): z = sorted(es); return any(z[i][1] > z[i + 1][0] for i in range(len(z) - 1))
def solve(f, func, seconds, dry=False):
    t = slots.Target(f, func); s = t.p.read_bytes().decode("utf-8"); crlf = "\r\n" in s; s = s.replace("\r\n", "\n"); a, b = span(s, func); src = s[a:b]
    end = time.time() + seconds; k = 0; rnd = random.Random(1); tried = 0
    with tempfile.TemporaryDirectory(prefix="typ_", dir=R / "build/w10", ignore_cleanup_errors=True) as tmp:
        top = slots.quick_head(t, s[:a], src, tmp); g = scopes.measure(t, top, [src], tmp, 0)[0]
        if not g[0] or g[1]: return f"{func}: {'does not compile' if not g[0] else 'is exact'}"
        def run(ts):                                     # a version that does not compile spoils its file: split until found
            nonlocal k, tried
            if not ts: return []
            k += 1; tried += len(ts); r = scopes.measure(t, top, ts, tmp, k)
            if any(x[0] for x in r) or len(ts) == 1 or time.time() > end: return r
            h = len(ts) // 2; return run(ts[:h]) + run(ts[h:])
        first = best = g[:2]
        for _ in range(8):                               # all single changes, then the good ones together
            es = edits(src, s[:a]); res = []
            for i in range(0, len(es), 24):
                if time.time() > end: break
                part = es[i:i + 24]; res += [(r[0], r[1], e) for r, e in zip(run([apply(src, [e]) for e in part]), part)]
            good = sorted((x for x in res if x[0] > best[0] + 1e-7), key=lambda x: -x[0]); flat = [x[2] for x in res if best[0] - 1e-7 <= x[0] <= best[0] + 1e-7]
            if any(x[1] for x in res): src = apply(src, [next(x[2] for x in res if x[1])]); best = (1.0, True); break
            sets = []
            if good:
                acc = []
                for x in good:
                    if not clash(acc + [x[2]]): acc.append(x[2]); sets.append(list(acc))
            pool = [x[2] for x in good[:12]] + flat + [x[2] for x in res if best[0] - .02 < x[0] < best[0] - 1e-7]
            for _ in range(120):
                if len(pool) > 1:
                    c = rnd.sample(pool, min(len(pool), rnd.choice((2, 2, 3, 4)))); c += [x[2] for x in good[:1] if x[2] not in c]
                    if not clash(c): sets.append(c)
            up = None
            for i in range(0, len(sets), 24):
                if time.time() > end: break
                for c, r in zip(sets[i:i + 24], run([apply(src, c) for c in sets[i:i + 24]])):
                    if r[:2] > best and r[0] > best[0] + 1e-7: best = r[:2]; up = c
            if up is None and good: up = [good[0][2]]; best = good[0][:2]
            if up is None: break
            src = apply(src, up)
            if best[1] or time.time() > end: break
    if best[0] > first[0] and not dry:
        s = t.p.read_bytes().decode("utf-8").replace("\r\n", "\n"); a, b = span(s, func); s = s[:a] + src + s[b:]; t.p.write_bytes((s.replace("\n", "\r\n") if crlf else s).encode("utf-8"))
    return f"{func}: {first[0]:.4f} -> {'EXACT' if best[1] else '%.4f' % best[0]} ({tried} versions)"
def job(x):
    f, fs, sec, dry = x
    for n in fs:
        try: print(solve(f, n, sec, dry), flush=True)
        except Exception as e: print(f"{n}: {type(e).__name__} {e}", flush=True)
if __name__ == "__main__":
    ap = argparse.ArgumentParser(); ap.add_argument("func", nargs="*"); ap.add_argument("--seconds", type=float, default=30); ap.add_argument("--dry", action="store_true")
    ap.add_argument("--all", action="store_true"); ap.add_argument("--min", type=float, default=.8); ap.add_argument("--jobs", type=int, default=6)
    o = ap.parse_args(); ix = index(); by = {}
    if o.all:
        for r in csv.reader(open(R / "build/w10/match_rows.tsv", encoding="utf-8"), delimiter="\t"):
            if r[0].endswith(".cpp") and r[5] != "1" and int(r[2], 16) < 0xb0acc and float(r[4]) >= o.min: by.setdefault(r[0], []).append(r[1])
    for n in o.func: by.setdefault(ix[n], []).append(n)
    with multiprocessing.Pool(min(o.jobs, max(1, len(by)))) as p: p.map(job, [(f, v, o.seconds, o.dry) for f, v in sorted(by.items(), key=lambda x: -len(x[1]))], chunksize=1)
