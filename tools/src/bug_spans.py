"""bug_spans.py: is each `FIX_1995_BUGS` span a bug of the 1995 program, or a mistake of ours?

  python tools/src/bug_spans.py [file ...]        (about a minute; names relative to src/)
Compiles every file once for each of its spans, with the fixed branch in place of the original's, and compares the machine code with that of
the untouched file.  A span that does not compile alone is tried with one other span of its file, then with all of them.  `same` means that Watcom makes the same code of both: then the program has no bug there, and the source can use the
fixed form (or the span only concerns data: look).  `differs` means that the original's bytes need the form with the bug.  Evidence tag: [asm]."""
import itertools, os, pathlib, re, shutil, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
R = pathlib.Path(__file__).resolve().parents[2]; os.chdir(R); sys.path[:0] = ["tools/src", "tools/re", "tools"]
import verify_trek as V

OPEN = re.compile(r"\s*#\s*(if|ifdef|ifndef)\b"); FIX = re.compile(r"\s*#\s*if\s+(!?)\s*defined\(FIX_1995_BUGS\)\s*(/\*.*)?$"); number = itertools.count()

def spans(lines):
    """(first, else or None, last, the condition is negated) of every span that depends on FIX_1995_BUGS alone"""
    for i, l in enumerate(lines):
        m = FIX.match(l)
        if not m: continue
        depth = 0; other = None
        for j in range(i, len(lines)):
            if OPEN.match(lines[j]): depth += 1
            elif re.match(r"\s*#\s*else\b", lines[j]) and depth == 1: other = j
            elif re.match(r"\s*#\s*endif\b", lines[j]):
                depth -= 1
                if depth == 0: yield i, other, j, bool(m[1]); break

def fixed(lines, span):
    a, e, b, negated = span; first = lines[a + 1:e or b]; second = lines[e + 1:b] if e else []; take = second if negated else first
    return lines[:a] + ["\n"] + take + ["\n"] * (b - a - len(take)) + lines[b + 1:]     # the same line numbers

def together(lines, chosen):
    for s in chosen: lines = fixed(lines, s)
    return lines

def code(path, lines, tmp):
    d = tmp / str(next(number)); d.mkdir()
    for h in path.parent.glob("*.h"): shutil.copy(h, d)
    c = d / path.name; c.write_bytes("".join(lines).encode("latin1")); o = d / "m.obj"; ok, log = V.compile_obj(c, o)
    if not ok: return None, next((l for l in log.splitlines() if "Error" in l), log.strip()[-160:])
    text, mask = V.omf_text(o)
    return bytes(0 if i in mask else x for i, x in enumerate(text)) if isinstance(mask, (set, frozenset)) else (bytes(text), repr(mask)), ""

def main():
    files = [R / "src" / a for a in sys.argv[1:]] or sorted(p for p in (R / "src").rglob("*.c*") if not {"platform", "tests"} & set(p.relative_to(R / "src").parts))
    jobs = []; tmp = pathlib.Path(tempfile.mkdtemp(prefix="bs_", dir=R / "build/w10"))
    for p in files:
        lines = p.read_bytes().decode("latin1").replace("\r\n", "\n").splitlines(True); s = list(spans(lines))
        if s: jobs += [(p, lines, None)] + [(p, lines, x) for x in s]
    try:
        with ThreadPoolExecutor(8) as pool: done = list(pool.map(lambda j: code(j[0], j[1] if j[2] is None else fixed(j[1], j[2]), tmp), jobs))
        base = None; again = []
        for k, ((p, lines, s), (made, log)) in enumerate(zip(jobs, done)):
            if s is None: base = k
            elif made is None:
                others = [j[2] for j in jobs if j[0] == p and j[2] not in (None, s)]
                again += [(k, sorted((s, t))) for t in others] + [(k, sorted([s] + others))]
        with ThreadPoolExecutor(8) as pool: more = list(pool.map(lambda a: code(jobs[a[0]][0], together(jobs[a[0]][1], a[1]), tmp), again))
        for (k, chosen), (made, log) in zip(again, more):
            if done[k][0] is None and made is not None: done[k] = made, "with " + ", ".join(str(c[0] + 1) for c in chosen if c != jobs[k][2])
    finally: shutil.rmtree(tmp, ignore_errors=True)
    base = None; count = {}
    for (p, lines, s), (made, log) in zip(jobs, done):
        if s is None: base = made; continue
        verdict = "no compile" if made is None or base is None else "same" if made == base else "differs"; count[verdict] = count.get(verdict, 0) + 1
        if verdict != "differs": print(f"{verdict:10} {p.relative_to(R / 'src').as_posix()}:{s[0] + 1}  {' '.join(x.strip() for x in lines[s[0] + 1:s[2]])[:130]}  {log}")
    print(", ".join(f"{v} {k}" for k, v in count.items()))

if __name__ == "__main__": main()
