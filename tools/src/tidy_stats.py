"""tidy_stats.py [--files]: how much decompiler residue is left in trek/ (loose prototypes, undefined types, raw offsets, bare case numbers).

Counts are textual (comments and strings removed).  A switch marked `/* plain numbers: what they are */` was reviewed: its cases are real
quantities (rooms, seconds, pixels) and are not counted as bare case numbers.  --files lists the worst files for each measure."""
import collections, pathlib, re, sys
R = pathlib.Path(__file__).resolve().parents[2]
M = {"(...) prototypes": r"^[ \t]*(?:extern\s+)?[\w \*]+?\b\w+\s*\(\s*\.\.\.\s*\)\s*;",
     "undefined return types": r"^undefined\d?\s*\**\s*\w+\s*\([^;{}]*\)\s*\{",
     "undefined types (uses)": r"\bundefined\d?\b",
     "raw offset reads *(T *)(p + n)": r"\*\s*\(\s*(?:un)?\w+(?: \w+)?\s*\**\s*\*\)\s*\(\s*[^()]*?\+\s*(?:0x)?[0-9a-fA-F]+\s*\)",
     "address-of casts *(T *)&x": r"\*\s*\(\s*\w+(?: \w+)?\s*\**\s*\*\)\s*&",
     "bare case numbers": r"\bcase\s+(?:0x[0-9a-fA-F]+|-?\d+)\s*:",
     "(Menu *) casts": r"\(Menu \*\)"}

def clean(t):
    return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"', lambda m: '""' if m[0][0] == '"' else " ", t, flags=re.S)

def plain_switches(t):
    """blank the case numbers of the switches that are marked as real quantities (not those of switches inside them)"""
    for m in reversed(list(re.finditer(r"switch ?\([^\n]*\{ */\* plain numbers:", t))):
        d = 0; e = t.index("{", m.start()); out = []
        for q in re.finditer(r"[{}]|\bcase\s+(?:0x[0-9a-fA-F]+|-?\d+)\s*:", t[e:]):
            d += {"{": 1, "}": -1}.get(q[0], 0)
            if q[0][0] == "c" and d == 1: out.append((e + q.start(), e + q.end()))
            if d == 0: break
        for a, b in reversed(out): t = t[:a] + "case PLAIN:" + t[b:]
    return t

def main():
    T = collections.Counter(); F = collections.defaultdict(collections.Counter)
    for p in sorted((R / "trek").rglob("*")):
        if p.suffix not in (".c", ".cpp", ".h") or p.parent.name in ("hmi", "scitech"): continue
        t = clean(plain_switches(p.read_text("utf-8", "replace")))
        for k, r in M.items():
            n = len(re.findall(r, t, re.M)); T[k] += n; F[k][p.relative_to(R / "trek").as_posix()] += n
    for k in M:
        print(f"{T[k]:6d}  {k}")
        if "--files" in sys.argv:
            print("        " + ", ".join(f"{f} {n}" for f, n in F[k].most_common(14) if n))

if __name__ == "__main__": main()
