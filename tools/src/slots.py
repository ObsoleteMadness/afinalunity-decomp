"""Order a function's local declarations so its stack slots match the original (-od code lays locals out by declaration position).

  python tools/src/slots.py FILE FUNC [--seconds 45] [--dry]
Every run of consecutive plain declaration lines (`type name;`, any block) is a group. Small groups are tried exhaustively; larger ones by moves and
swaps, keeping the best. Variants are compiled in parallel from temporary copies; the source is rewritten only if the match improves."""
import argparse, itertools, os, pathlib, random, re, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
R = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(R / "tools/src")); sys.path.insert(0, str(R / "tools/re"))
import verify_trek as V, le_loader, omf_locals as OL
from collections import Counter, defaultdict
from difflib import SequenceMatcher
from put_funcs import span
DECL = re.compile(r"^[ \t]+(?!return\b|goto\b|break\b|delete\b|else\b|case\b)(?:(?:unsigned|signed|const|struct|register)\s+)*[A-Za-z_]\w*[\s*]+[A-Za-z_]\w*(?:\[[^\]]*\])*;[ \t]*(?:/[/*].*)?$")

class Target:
    def __init__(s, f, func):
        s.f, s.func = f, func; s.p = V.T / f
        le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL")); s.fixes = set(le.fix); s.le = le
        s.va = next(int(l.split("\t")[0], 16) for l in (V.T / "MERGED.tsv").read_text("utf-8").splitlines()[1:] if l.split("\t")[1:3] == [func, f])
        size = {}
        for t in ("tools/re/tables/funcs.tsv", "tools/src/extra_funcs.tsv"):
            for l in (R / t).read_text().splitlines():
                if l.strip() and not l.startswith("#") and int(l.split("\t")[1]): size[int(l.split("\t")[0], 16)] = int(l.split("\t")[1])
        s.raw = le.read(s.va, size[s.va]); s.asm = f.endswith('.asm'); s.orig = V.normalize(s.va, s.raw, s.fixes, 0, b'', set())[0]; s.ot = V._tokens(s.orig)
    def score(s, text, tmp, k):
        """(similarity, exact) of the function when the file holds `text`."""
        d = pathlib.Path(tempfile.mkdtemp(prefix="v", dir=tmp)); src = d / s.p.name; src.write_text(text, "utf-8", newline="\n"); obj = d / "m.obj"
        ok, s.err = V.compile_obj(src, obj)
        if not ok or not obj.is_file(): return 0.0, False
        code, mask = V.omf_text(obj)
        fl = [(o, n.strip("_")) for o, n in V.omf_publics(obj)] if s.f.endswith(".c") else V.disasm_funcs(obj)
        i = next((i for i, (o, n) in enumerate(fl) if n == s.func), None)
        if i is None: return 0.0, False
        return s.grade(code, mask, fl[i][0], next((o for o, _ in fl[i + 1:] if o > fl[i][0]), len(code)))
    def score_many(s, head, bodies, tmp, k):
        """Scores of several versions of the function from one compile: `head` (the file up to the function) plus one renamed copy per version."""
        d = pathlib.Path(tempfile.mkdtemp(prefix=f"b{k}_", dir=tmp)); src = d / s.p.name; obj = d / "m.obj"   # a new path each time: Windows can hold the old file
        pat = re.compile(r"(?<!\w)%s(?=\s*\()" % re.escape(s.func))
        src.write_text(head + "\n".join(pat.sub(f"{s.func}__v{i:03}", b, 1) for i, b in enumerate(bodies)) + "\n", "utf-8", newline="\n")
        ok, _ = V.compile_obj(src, obj)
        if not ok or not obj.is_file(): return [(0.0, False)] * len(bodies)
        code, mask = V.omf_text(obj)
        fl = sorted(V.omf_publics(obj))                # the versions are the last functions of the file, and public: no disassembler run needed
        out = [(0.0, False)] * len(bodies)
        for i, (o, n) in enumerate(fl):
            m = re.search(r"(?<!\w)(?:W\?)?_?" + re.escape(s.func) + r"__v(\d{3})(?!\w)", n)
            if m: out[int(m.group(1))] = s.grade(code, mask, o, next((q for q, _ in fl[i + 1:] if q > o), len(code)))
        return out
    def wanted(s, text, tmp):
        """{local: (its slot, the original's slot)} from the -d2 symbols and an alignment with [ebp-n] masked."""
        d = pathlib.Path(tempfile.mkdtemp(prefix="w", dir=tmp)); src = d / s.p.name; src.write_text(text, "utf-8", newline="\n"); obj = d / "m.obj"
        ok, _ = V.compile_obj(src, obj)
        if not ok: return {}
        code, mask = V.omf_text(obj); fl = V.disasm_funcs(obj); i = next(i for i, (o, n) in enumerate(fl) if n == s.func); a = fl[i][0]
        m = V._tokens(V.normalize(s.va, s.raw, s.fixes, a, code[a:next((o for o, _ in fl[i + 1:] if o > a), len(code))][:len(s.raw) + 64], mask)[1])
        rx = re.compile(r"\[(?:e\w\w \+ )?ebp - (0x[0-9a-f]+|\d+)\]"); M = lambda t: [rx.sub("[S]", x) for x in t]; votes = defaultdict(Counter)
        for tag, i1, i2, j1, j2 in SequenceMatcher(None, M(s.ot), M(m), autojunk=False).get_opcodes():
            if tag == "equal" or tag == "replace" and i2 - i1 == j2 - j1:
                for x, y in zip(s.ot[i1:i2], m[j1:j2]):
                    x, y = rx.search(x), rx.search(y)
                    if x and y: votes[int(y.group(1), 0)][int(x.group(1), 0)] += 1
        cur = None; out = {}
        for r in OL.records(OL.segdata(str(obj))):
            if r[1] in (0x24, 0x21, 0x25, 0x22): nm = re.findall(rb"[\x20-\x7e]{3,}", r); cur = nm[-1].decode() if nm else "?"
            elif r[1] == 0x11 and cur == s.func and r[2] in (0x10, 0x11, 0x12):
                z = {0x10: 1, 0x11: 2, 0x12: 4}[r[2]]; off = -int.from_bytes(r[3:3 + z], "little", signed=True); nm = r[4 + z + (1 if r[3 + z] & 0x80 else 0):].decode("latin1")
                if votes.get(off): out.setdefault(nm, (off, votes[off].most_common(1)[0][0]))
        return out
    def grade(s, code, mask, a, e):
        m = code[a:e]
        if 0 < len(m) - len(s.raw) <= 3: m = m[:len(s.raw)]
        elif 0 < len(m) - len(s.raw) <= 256:           # the next function's jump table (see verify_module)
            x = m[len(s.raw):]; there = s.le.read(s.va + len(s.raw), len(x))
            if len(there) == len(x) and all(p == q or (a + len(s.raw) + i) in mask for i, (p, q) in enumerate(zip(x, there))): m = m[:len(s.raw)]
        m = V.normalize(s.va, s.raw, s.fixes, a, m, mask)[1]
        if m == s.orig: return 1.0, True
        t = V._tokens(m)
        q = min(V.similarity(s.orig, m), 0.9999)
        return max(q, min(sum(x == y for x, y in zip(t, s.ot)) / len(t), 0.9999)) if len(t) == len(s.ot) else q, False

def shorten(head):
    """`head` with the bodies of ordinary functions left out (a declaration stays), so that the many compiles of a search are quick."""
    out = []; i = 0
    for m in re.finditer(r"^[A-Za-z_][^\n;{}=#]*\([^;{}#]*\)[^\n;{}()]*\n?\{[^\n]*\n.*?^\}[ \t]*\n", head, re.M | re.S):
        t = m.group(); sig = t[:t.index("{")].rstrip()
        if m.start() < i or re.search(r"\binline\b|\bpragma\b", sig) or "#" in t: continue
        out.append(head[i:m.start()]); i = m.end()
        out.append("" if "::" in sig else re.sub(r"//[^\n]*", "", sig) + ";\n")
    return "".join(out) + head[i:]

def quick_head(t, head, body, tmp):
    """The shortened head when the function still scores the same after it, else the full one."""
    h = shorten(head); a, b = t.score_many(head, [body], tmp, 0)[0], t.score_many(h, [body], tmp, 0)[0]
    return h if a == b else head

def s_f_is_asm(f): return f.endswith((".asm", ".c"))

def groups(lines):
    g = []; i = 0
    while i < len(lines):
        j = i
        while j < len(lines) and DECL.match(lines[j]): j += 1
        if j - i > 1: g.append((i, j))
        i = max(j, i + 1)
    return g

def solve(f, func, seconds=45, dry=False, quiet=False):
    t = Target(f, func); raw = t.p.read_bytes(); crlf = b"\r\n" in raw; s = raw.decode("utf-8").replace("\r\n", "\n")
    a, b = span(s, func); lines = s[a:b].split("\n"); t0 = time.time()
    join = lambda ls: s[:a] + "\n".join(ls) + s[b:]
    W = max(1, min(8, (os.cpu_count() or 2) // 2))
    with tempfile.TemporaryDirectory(prefix="slots_", dir=R / "build/w10", ignore_cleanup_errors=True) as tmp, ThreadPoolExecutor(W) as pool:
        best = t.score(join(lines), tmp, 0); start = best[0]
        if not start: print(f"{func}: does not compile or not found"); return best
        tried = {tuple(lines)}; head = quick_head(t, s[:a], "\n".join(lines), tmp)
        def batch(cands):
            nonlocal lines, best
            up = False; cands = [c for c in cands if tuple(c) not in tried]
            for q in range(0, len(cands), 24 * W):
                if best[1] or time.time() - t0 > seconds: break
                part = cands[q:q + 24 * W]; tried.update(map(tuple, part)); sub = [part[x:x + 24] for x in range(0, len(part), 24)]
                res = pool.map(lambda kc: t.score_many(head, ["\n".join(c) for c in kc[1]], tmp, kc[0]), enumerate(sub))
                for cs, rs in zip(sub, res):
                    for c, r in zip(cs, rs):
                        if r > best: best, lines, up = r, c, True
            return up
        gs = groups(lines); name = lambda l: re.search(r"(\w+)(?:\[[^\]]*\])*;", l).group(1)
        for _ in range(12):                        # directed: at each position put the local whose wanted slot that position produces
            if best[1] or s_f_is_asm(f): break
            w = t.wanted(join(lines), tmp); step = lines[:]
            for i, j in gs:
                cur = lines[i:j]; pos = [w.get(name(l), (None, None))[0] for l in cur]; new = [None] * len(cur); left = list(cur)
                for p, m in enumerate(pos):
                    c = next((l for l in left if m is not None and w.get(name(l), (0, -1))[1] == m), None)
                    if c: new[p] = c; left.remove(c)
                step[i:j] = [n if n else left.pop(0) for n in new]
            if not batch([step]): break
        while not best[1] and time.time() - t0 < seconds:
            up = False
            for i, j in gs:
                n = j - i; cur = lines[i:j]
                put = lambda o: lines[:i] + list(o) + lines[j:]
                if n <= 4: c = [put(o) for o in itertools.permutations(cur)]
                else:
                    c = [put(cur[::-1])]
                    for x in range(n):
                        for y in range(n):
                            if x < y: o = cur[:]; o[x], o[y] = o[y], o[x]; c.append(put(o))
                            if x != y: o = cur[:]; o.insert(y, o.pop(x)); c.append(put(o))
                    if n == 5: c += [put(o) for o in itertools.permutations(cur)]
                up |= batch(c)
            if not up: break
        final = t.score(join(lines), tmp, 0)                # the winner, compiled in the whole file
    best = final
    if not quiet: print(f"{func}: {start:.4f} -> {'EXACT' if best[1] else '%.4f' % best[0]} ({time.time() - t0:.0f}s, {len(tried)} variants)")
    if best[0] > start and not dry: r = join(lines); t.p.write_bytes((r.replace("\n", "\r\n") if crlf else r).encode("utf-8"))
    return best

if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0]); ap.add_argument("file"); ap.add_argument("funcs", nargs="+"); ap.add_argument("--seconds", type=int, default=20); ap.add_argument("--dry", action="store_true")
    a = ap.parse_args()
    for x in a.funcs: solve(a.file, x, a.seconds, a.dry)
