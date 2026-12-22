"""Try candidate edits on trek/ functions and keep the ones that raise the match with the original.

  python tools/src/try_edits.py SPEC [--dry]
SPEC is a Python file that calls  E("function", old, new1, new2, ...)  : `old` must occur in the function (or, failing that, in its file);
the best alternative is kept when the similarity rises or the function becomes exact.  Edits of one function are tried in order, each on
top of the ones kept.  F(...) takes the same arguments but keeps the best alternative even when the score does not rise (a step that only
pays off with the next edit).  G("function", [(old, new), ...], [(old, new), ...]) tries whole groups of replacements at once (FG forces).  Files run in parallel.   [asm]"""
import sys, pathlib, tempfile, collections
R = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(R / "tools/src"))
from concurrent.futures import ThreadPoolExecutor
import slots
from put_funcs import span

def main():
    dry = "--dry" in sys.argv; spec = [a for a in sys.argv[1:] if a[:2] != "--"][0]
    idx = {p[1]: p[2] for p in (l.split("\t") for l in (R / "trek/MERGED.tsv").read_text("utf-8").splitlines()[1:]) if len(p) > 2}
    byfile = collections.OrderedDict()
    def add(force):
        def f(func, old, *new): byfile.setdefault(idx[func], []).append((func, old, new, force))
        return f
    exec(compile(pathlib.Path(spec).read_text("utf-8"), spec, "exec"), {"E": add(False), "F": add(True),
          "G": lambda func, *groups: byfile.setdefault(idx[func], []).append((func, None, groups, False)),
          "FG": lambda func, *groups: byfile.setdefault(idx[func], []).append((func, None, groups, True))})
    def one(item):
        f, edits = item; log = []; targets = {}; best = {}
        path = R / "trek" / f; raw = path.read_bytes().decode("utf-8"); text = raw.replace("\r\n", "\n")
        with tempfile.TemporaryDirectory(dir=R / "build/w10", ignore_cleanup_errors=True) as tmp, ThreadPoolExecutor(3) as ex:
            for func, old, new, force in edits:
                t = targets.get(func) or targets.setdefault(func, slots.Target(f, func))
                if func not in best: best[func] = t.score(text, tmp, 0) or (0, False)
                a, b = span(text, func); c = []
                for n in new:
                    if old is None:
                        body = text[a:b]
                        for x, y in n:
                            if x not in body: log.append((func, "NOT FOUND " + x[:70].replace("\n", " "))); break
                            body = body.replace(x, y)
                        else: c.append(text[:a] + body + text[b:])
                        continue
                    if old in text[a:b]: c.append(text[:a] + text[a:b].replace(old, n) + text[b:])
                    elif text.count(old) >= 1: c.append(text.replace(old, n, 1))
                    else: log.append((func, "NOT FOUND " + old[:70].replace("\n", " "))); break
                if not c: continue
                s = list(ex.map(lambda i: t.score(c[i], tmp, i) or (0, False), range(len(c))))
                if not all(x[0] for x in s): log.append((func, "compile error: " + next((l for l in str(t.err).splitlines() if "Error" in l), "")[-110:]))
                k = max(range(len(c)), key=lambda i: (s[i][1], s[i][0]))
                if (s[k][1], s[k][0]) > (best[func][1], best[func][0]) or force and s[k][0]:
                    log.append((func, f"{best[func][0]:.4f} -> {'EXACT' if s[k][1] else format(s[k][0], '.4f')}  [{k}]")); text = c[k]; best[func] = s[k]
                else: log.append((func, f"{best[func][0]:.4f} no gain {[round(x[0], 4) for x in s]}  {str(new[0])[:50]!r}"))
        if not dry and text != raw.replace("\r\n", "\n"):
            now = path.read_bytes().decode("utf-8").replace("\r\n", "\n")          # another tool may have written the file meanwhile
            if now != raw.replace("\r\n", "\n"):
                for func in best:
                    a, b = span(text, func); c, d = span(now, func); now = now[:c] + text[a:b] + now[d:]
                text = now
            path.write_bytes((text.replace("\n", "\r\n") if "\r\n" in raw else text).encode("utf-8"))
        return f, log
    with ThreadPoolExecutor(4) as ex:
        for f, log in ex.map(one, byfile.items()):
            print("#", f)
            for x in log: print("  ", *x)

if __name__ == "__main__":
    main()
