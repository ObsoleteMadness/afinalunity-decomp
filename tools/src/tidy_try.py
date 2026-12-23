"""tidy_try.py PASS... [--files a.cpp,b.cpp] [--dry]: apply small source rewrites to trek/ and keep only those that change no compiled byte.

Every function is tested on its own: all its edits at once first, then in halves, so one bad edit does not cost the others.
A rewrite is kept only when the function compiles to exactly the same bytes as before (exact and non-exact functions alike).
Passes: addrof   *(T *)&x           -> x
        casts    (T)x               -> x
        parens   (x) after a removed cast, ((x)) -> x
        ternary  (c) ? 1 : 0        -> c     where only the truth of it counts (the compiler decides: same bytes)
build/w10/tidy_why.tsv gets a line for every rewrite that was refused: the compiler's error, or "bytes" when the code changes.
Uses the compiler of verify_trek.py (TREK_WATCOM); run match checks afterwards with both compilers."""
import os, pathlib, re, subprocess, sys, tempfile, time
R = pathlib.Path(__file__).resolve().parents[2]; os.chdir(R)
sys.path[:0] = ["tools/src", "tools/re", "tools"]
from concurrent.futures import ThreadPoolExecutor
import verify_trek as V, cxx_ast as A
from put_funcs import put_bytes
TMP = pathlib.Path(tempfile.mkdtemp(prefix="tidy_", dir=R / "build/w10"))

SIG = re.compile(r'^((?:(?:static|inline|extern|const|unsigned|signed|struct|class|enum|__\w+)\s+)*[A-Za-z_]\w*(?:\s*\*+\s*|\s+)(?:\*\s*)*(?:(?:const|__\w+)\s+)*)?((?:\w+::)?~?\w+)\s*\(([^;{}]*?)\)\s*(?=\{)', re.M | re.S)

def spans(t):
    """(name, start of body, end) of every function definition."""
    b = A.nopp(A.blank(t)); out = []; p = 0
    for m in SIG.finditer(b):
        if m.start() < p or m[2] in ("if", "while", "for", "switch", "return", "sizeof"): continue
        p = A.match(b, m.end()); p = p[0] if isinstance(p, tuple) else p
        if p is None or p < 0: break
        out.append((m[2], m.end(), p))
    return b, out

def compile_all(files):
    """{file: (errors [(line, text)], [bytes of each code piece by symbol])}"""
    def one(f):
        w = V.compiler_for(f); env = dict(os.environ, WATCOM=str(w), INCLUDE=";".join([str(w / "h"), str(R / "trek/include"), str(R / "src/include")]))
        env["PATH"] = str(w / "binnt") + os.pathsep + env["PATH"]; obj = TMP / (f.parent.name + "_" + f.stem + ".obj")
        d = TMP / (f.parent.name + "_" + f.stem); d.mkdir(exist_ok=True)
        q = subprocess.run([str(w / "binnt" / ("wcc386.exe" if f.suffix == ".c" else "wpp386.exe")), *V.flags_for(f), "-bt=dos", "-zq", "-e2000", "-dPLATFORM_DOS", "-fo=" + str(obj), str(f.resolve())],
                           env=env, capture_output=True, text=True, cwd=str(d))
        if q.returncode:
            er = [(int(m[2]), m[3]) for m in re.finditer(r"^(.*?)\((\d+)\): Error! (.*)", q.stdout + q.stderr, re.M)]
            return f, (er or [(0, (q.stdout + q.stderr)[-300:])], None)
        return f, ([], pieces(obj))
    with ThreadPoolExecutor(10) as ex: return dict(ex.map(one, files))

def pieces(obj):
    text = bytes(V.omf_text(obj)[0]); pub = V.omf_publics(obj)
    out = {}
    for i, (o, n) in enumerate(pub): out[n] = text[o:pub[i + 1][0] if i + 1 < len(pub) else len(text)]
    return out

BASE = {"int", "char", "short", "long", "unsigned", "float", "double", "void", "bool", "undefined", "undefined1", "undefined2", "undefined4", "undefined8", "byte", "word", "dword", "uint", "ushort", "ulong", "uchar", "code"}
def types_of():
    T = set(BASE)
    for p in [*(R / "trek").rglob("*"), *(R / "src/include").rglob("*")]:
        if p.suffix in (".h", ".cpp", ".c"):
            b = A.blank(p.read_bytes().decode("latin1"))
            T |= set(re.findall(r"\b(?:struct|class|union|enum)\s+(\w+)", b)) | set(re.findall(r"\}\s*(\w+)\s*;", b)) | set(re.findall(r"\btypedef\b[^;{}]*?\b(\w+)\s*;", b))
    return T
CAST = re.compile(r"(?<![\w\])>])(?:(?<=return)\s*)?\(\s*((?:(?:const|unsigned|signed|struct|class)\s+)*)([A-Za-z_]\w*)((?:\s+(?:int|char|short))?)\s*(\**)\s*\)\s*(?=[\w(*&!~\"'.-])")

def castspans(b, T):
    for m in re.finditer(r"\(\s*((?:(?:const|unsigned|signed|struct|class)\s+)*)([A-Za-z_]\w*)((?:\s+(?:int|char|short))?)\s*((?:\*\s*)*)\)\s*(?=[\w(*&!~\"'.-])", b):
        if m[2] not in T: continue
        q = b[:m.start()].rstrip()
        if re.search(r"[\])]$", q): continue
        w = re.search(r"(\w+)$", q)
        if w and w[1] not in ("return", "case", "else"): continue
        yield m

def pass_addrof(b, t, T):
    for m in castspans(b, T):
        q = b[:m.start()].rstrip()
        if m[4] == "*" and q.endswith("*") and b[m.end()] == "&" and re.match(r"&\s*[A-Za-z_(]", b[m.end():]):
            i = len(q) - 1; r = q[:-1].rstrip()
            if re.search(r"[\w\])]$", r) and not re.search(r"\b(return|case)$", r): continue        # a multiplication
            yield i, m.end() + 1, ""

def pass_starand(b, t, T):
    for m in re.finditer(r"\*\s*&\s*(?=[A-Za-z_])", b):
        q = b[:m.start()].rstrip()
        if not re.search(r"[\w\])]$", q) or re.search(r"\breturn$", q): yield m.start(), m.end(), ""

def pass_casts(b, t, T):
    for m in castspans(b, T):
        if not m[4] and m[2] not in ("float", "double"):          # a float cut to a whole number: the cast tells the reader so
            e = m.end() + re.match(r"(?:\s*\([\w *]+\))*", b[m.end():]).end(); q = A.match(b, m.end()) if b[m.end()] == "(" else None
            x = b[m.end():(q or 0) + 1 if q else e + 60].split(";")[0]
            if re.search(r"\d\.\d|\(float\)|\(double\)|\bf\b|scale|factor|percent|\d\.f", x): continue
        yield m.start(), m.end(), ""

def pass_parens(b, t, T):
    for m in re.finditer(r"\(", b):
        q = b[:m.start()].rstrip()
        if re.search(r"[\w\])>]$", q) and not re.search(r"\breturn$", q): continue
        r = re.match(r"\(\s*((?:[A-Za-z_]\w*|0x[\da-fA-F]+|\d+)(?:(?:->|\.)\w+|\[[\w]+\])*)\s*\)", b[m.start():])
        if r:
            if r[1] in T or r[1] in ("this",): continue
            n = b[m.start() + r.end():].lstrip()[:1]
            yield m.start(), m.start() + r.end(), t[m.start() + r.start(1):m.start() + r.end(1)]
        elif re.search(r"(?:[^=!<>]=|\breturn|[(,])$", q) and A.match(b, m.start()) and re.match(r"\s*[;,)]", b[A.match(b, m.start()) + 1:]):
            e = A.match(b, m.start()) + 1; yield m.start(), e, t[m.start() + 1:e - 1] if not q.endswith("return") else " " * (b[m.start() - 1] == "n") + t[m.start() + 1:e - 1]
        elif b[m.start() + 1:m.start() + 2] == "(":
            e = A.match(b, m.start()); f = A.match(b, m.start() + 1)
            if e and f and e == f + 1: yield m.start(), e + 1, t[m.start() + 1:e]

def pass_ternary(b, t, T):
    for m in re.finditer(r"\s*\?\s*1\s*:\s*0(?=\s*[)&|;])", b): yield m.start(), m.end(), ""

PASSES = {k[5:]: v for k, v in list(globals().items()) if k.startswith("pass_")}

UNDO = R / "build/w10/tidy_undo"

def save_undo(S):
    """keep the sources as they were: a run writes trial edits into trek/, and one that dies would leave them there"""
    clear_undo()
    for f, t in S.items():
        u = UNDO / f.relative_to(R); u.parent.mkdir(parents=True, exist_ok=True); u.write_bytes(t.encode("latin1"))

def clear_undo():
    import shutil; shutil.rmtree(UNDO, ignore_errors=True)

def restore_undo():
    """put back what an interrupted run left behind"""
    fs = [u for u in UNDO.rglob("*") if u.is_file()] if UNDO.exists() else []
    for u in fs: put_bytes(R / u.relative_to(UNDO), u.read_bytes())
    clear_undo(); return len(fs)

def run(gen, files, log=print, pair=None, rounds=1000):
    """gen(blanked text, text, types) yields (start, end, new) edits of a whole file."""
    T = types_of(); S = {}; F = {}; total = 0
    for f in files:
        t = f.read_bytes().decode("latin1"); b, sp = spans(t); ed = sorted(set(gen(b, t, T))); S[f] = t
        for n, s, e in sp:
            x = [q for q in ed if s <= q[0] and q[1] <= e]
            if x: F[(f, s)] = dict(name=n, s=s, e=e, ok=[], todo=[x], cur=None, why=[]); total += len(x)
    fs = sorted({k[0] for k in F}); save_undo({f: S[f] for f in fs}); log("edits", total, "in", len(F), "functions of", len(fs), "files")
    if not fs: return 0
    base = compile_all(fs)
    for f in fs:
        if base[f][0]: log("does not compile before:", f, base[f][0][:2]); F = {k: v for k, v in F.items() if k[0] != f}
    def emit(f, which):
        out = []; p = 0; t = S[f]; pos = {}
        for (g, s), v in sorted(((k, v) for k, v in F.items() if k[0] == f), key=lambda z: z[0][1]):
            a = sum(x.count("\n") for x in out) + t.count("\n", p, s) + 1; out.append(t[p:s]); q = s
            for i, j, new in sorted(v["ok"] + (v["cur"] or [] if which else [])):
                if i < q: continue
                out.append(t[q:i]); out.append(new); q = j
            out.append(t[q:v["e"]]); p = v["e"]; pos[(g, s)] = (a, sum(x.count("\n") for x in out) + 1)
        out.append(t[p:]); return "".join(out), pos
    for it in range(rounds):
        act = [k for k, v in F.items() if v["todo"]]
        if not act: break
        for k in act: F[k]["cur"] = F[k]["todo"].pop()
        todo = sorted({k[0] for k in act}); P = {}
        for f in todo: u, P[f] = emit(f, True); put_bytes(f, u.encode("latin1"))
        good = set(); left = list(todo); banned = set()
        while left:                       # a file with errors is compiled again without the functions that hold them
            C = compile_all(left); again = []
            for f in left:
                er, pc = C[f]
                if er:
                    hit = {k for k, (a, z) in P[f].items() for l, _ in er if a <= l <= z and F[k]["cur"]}
                    if not hit: hit = {k for k in P[f] if F[k]["cur"]}; log("unplaced error", f, er[0])
                    for k in hit:
                        v = F[k]; a = P[f][k][0]; L = {l for l, _ in er}; on = {}
                        for q in v["cur"]:
                            l = a + S[f].count("\n", v["s"], q[0])
                            if l in L: on.setdefault(l, []).append(q)
                        if not on: split(v, "error"); continue
                        v["cur"] = [q for q in v["cur"] if not any(q in x for x in on.values())] or None
                        for x in on.values():
                            if len(x) > 1: h = len(x) // 2; v["todo"] += [x[h:], x[:h]]
                            else: v["why"].append((x[0], "error", next(e for l, e in er if a + S[f].count("\n", v["s"], x[0][0]) == l)))
                    if any(F[k]["cur"] for k in P[f]): again.append(f); u, P[f] = emit(f, True); put_bytes(f, u.encode("latin1"))
                    continue
                old = base[f][1]; names = {}
                for k in P[f]: names.setdefault(F[k]["name"], []).append(k)
                for n, ks in names.items():
                    ks = [k for k in ks if F[k]["cur"]]
                    if not ks: continue
                    own = n.split("::")[-1]; same = [s for s in old if re.search(r"(?:^|[?_])" + re.escape(own) + r"(?:$|\$|_$)", s)]
                    fine = bool(same) and all(pc.get(s) == old[s] for s in same) or (not same and pc == old)
                    for k in ks:
                        if fine: F[k]["ok"] += F[k]["cur"]; F[k]["cur"] = None
                        else: split(F[k], "bytes")
            left = again
        log("round", it, "active", len(act), "kept", sum(len(v["ok"]) for v in F.values()), "waiting", sum(len(x) for v in F.values() for x in v["todo"]))
    n = 0
    for f in fs:
        if not any(k[0] == f for k in F): continue
        u, _ = emit(f, False); put_bytes(f, u.encode("latin1"))
    C = compile_all(fs); bad = [f for f in fs if C[f][0] or C[f][1] != base[f][1]]
    for f in bad: log("not identical in the end, restored:", f, C[f][0][:1]); put_bytes(f, S[f].encode("latin1"))
    clear_undo()
    n = sum(len(v["ok"]) for k, v in F.items() if k[0] not in bad); log("kept", n, "of", total)
    with open(R / "build/w10/tidy_why.tsv", "a", encoding="utf-8") as o:      # why each remaining one stays
        for (f, _), v in F.items():
            for q, why, msg in v["why"]: o.write(f"{f.relative_to(R / 'trek')}\t{S[f].count(chr(10), 0, q[0]) + 1}\t{v['name']}\t{why}\t{' '.join(S[f][q[0]:q[1]].split())}\t{' '.join(S[f][q[1]:q[1] + 50].split())}\t{msg}\n")
    return n

def split(v, why):
    c = v["cur"]; v["cur"] = None
    if len(c) == 1: v["why"].append((c[0], why, ""))
    if len(c) > 1: h = len(c) // 2; v["todo"] += [c[h:], c[:h]]

if __name__ == "__main__":
    a = [x for x in sys.argv[1:] if not x.startswith("-")]; sel = None
    if "--files" in sys.argv: sel = sys.argv[sys.argv.index("--files") + 1].split(","); a.remove(",".join(sel))
    fs = [p for p in sorted((R / "trek").rglob("*")) if p.suffix in (".c", ".cpp") and p.parent.name not in ("hmi", "scitech", "sdl") and (not sel or p.name in sel)]
    t0 = time.time()
    if "--undo" in sys.argv: print("restored", restore_undo(), "files"); sys.exit()
    if UNDO.exists(): sys.exit("an earlier run was interrupted: tidy_try.py --undo restores the sources it was editing")
    try:
        for n in a: print("==", n, flush=True); run(PASSES[n], fs, log=lambda *x: print(*x, flush=True)); print(round(time.time() - t0, 1), "s", flush=True)
    except BaseException: print("failed: restored", restore_undo(), "files", flush=True); raise
    import shutil; shutil.rmtree(TMP, ignore_errors=True)
