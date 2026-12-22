"""tidy_stats.py [--files]: how much decompiler residue is left in trek/ (loose prototypes, undefined types, raw offsets, bare case numbers).

Counts are textual (comments and strings removed).  --files lists the worst files for each measure."""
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

def main():
    T = collections.Counter(); F = collections.defaultdict(collections.Counter)
    for p in sorted((R / "trek").rglob("*")):
        if p.suffix not in (".c", ".cpp", ".h") or p.parent.name in ("hmi", "scitech"): continue
        t = clean(p.read_text("utf-8", "replace"))
        for k, r in M.items():
            n = len(re.findall(r, t, re.M)); T[k] += n; F[k][p.relative_to(R / "trek").as_posix()] += n
    for k in M:
        print(f"{T[k]:6d}  {k}")
        if "--files" in sys.argv:
            print("        " + ", ".join(f"{f} {n}" for f, n in F[k].most_common(14) if n))

if __name__ == "__main__": main()
