"""readme_match.py: write the match figures into src/README.md and a summary into README.md (between their marks).

    python tools/src/verify_trek.py --report build/w10/rows_stock.tsv
    TREK_WATCOM=build/watcom10a_neg python tools/src/verify_trek.py --report build/w10/rows_neg.tsv
    python tools/src/readme_match.py

Counts bytes of the original's code, by function: a function counts only when all its bytes are identical (relocations masked).
  game    - functions of the game's own modules (tools/re/tables/func_modules.tsv)
  library - the third-party code that src/ has source for: the 3D library, FVF video, HMI SOS sound, SciTech display, PM/Lite
  not counted - the Watcom C runtime, which is linked from the compiler's own libraries
Entries of the catalog that are data or padding (size 0 in extra_funcs.tsv) are left out."""
import collections, csv, pathlib, re
R = pathlib.Path(__file__).resolve().parents[2]
BEGIN, END = "<!-- match-figures: written by tools/src/readme_match.py -->", "<!-- /match-figures -->"
SUMMARY, SUMMARY_END = "<!-- match-summary: written by tools/src/readme_match.py -->", "<!-- /match-summary -->"
LIB3D = range(0xb77d0, 0xbff00)          # the 3D library's code: a function there without source counts as not matching


def rows(name):
    with (R / "build/w10" / name).open(encoding="utf-8", newline="") as f:
        return {r["va"]: r for r in csv.DictReader(f, delimiter="\t") if r["va"]}


# C files whose MS-DOS build is inline assembly of the original (their other builds use the C next to it)
INLINE = {p.relative_to(R / "src").as_posix() for p in (R / "src/lib").glob("*.c") if "_asm.h\"" in p.read_text("latin1")}


def main():
    game = {l.split("\t")[0] for l in (R / "tools/re/tables/func_modules.tsv").read_text().splitlines()
            if l.split("\t")[1] not in ("runtime", "?")}
    size = {}
    for l in (R / "tools/re/tables/funcs.tsv").read_text().splitlines():
        va, sz = l.split("\t")[:2]; size[va] = int(sz)
    for l in (R / "tools/src/extra_funcs.tsv").read_text().splitlines():
        p = l.split("\t")
        if l.strip() and l[0] != "#" and p[1] == "0": size.pop(p[0], None)
    data = [("Watcom 10.0a as released", rows("rows_stock.tsv")), ("10.0a with one byte changed", rows("rows_neg.tsv"))]
    for va, r in data[0][1].items():                  # functions the catalog missed
        size.setdefault(va, int(r["size"]))
    C = [collections.defaultdict(collections.Counter) for _ in data]; runtime = collections.Counter()
    for va, sz in size.items():
        if va in game or 0x329B0 <= int(va, 16) < 0x36E54: k = "game"         # 0x329b0-0x36e53: the drawing and hardware routines
        elif va in data[0][1] or int(va, 16) in LIB3D: k = "library"
        else: runtime["n"] += 1; runtime["b"] += sz; continue
        for c, (_, rs) in zip(C, data):
            r = rs.get(va); ok = bool(r) and r["exact"] == "1"
            asm = bool(r) and r["file"].endswith(".asm"); inline = bool(r) and r["file"] in INLINE
            for g in (k, "total"):
                c[g]["n"] += 1; c[g]["b"] += sz; c[g]["xn"] += ok; c[g]["xb"] += sz * ok; c[g]["asm"] += asm; c[g]["asmb"] += sz * asm; c[g]["inl"] += inline; c[g]["inlb"] += sz * inline
    def cell(c, n, b): return f"{c[n]:,} / {c[b]:,} ({c[n] / c[b]:.1%})"
    out = [BEGIN, "Byte-identical to the original `STTNG.OVL`, counted by whole functions:", "",
           "| Code | " + " | ".join(f"{n}: bytes | functions" for n, _ in data) + " |", "|---|---:|---:|---:|---:|"]
    for k, label in (("game", "**Game code**"), ("library", "Library code"), ("total", "Total")):
        out.append(f"| {label} | " + " | ".join(f"{cell(c[k], 'xb', 'b')} | {cell(c[k], 'xn', 'n')}" for c in C) + " |")
    g, l = C[0]["game"], C[0]["library"]
    out += ["", "- **Game code** is the figure that matters for behaving like the original, bugs included.",
            "- **Library code** is third-party: the 3D library, FVF video, HMI SOS sound, SciTech display and PM/Lite.",
            "- The changed byte is our reconstruction of a later 10.0 patch level, not a Watcom release (`tools/src/watcom_neg.py`).",
            f"- Assembly is included: {g['asm']} game functions ({g['asmb']:,} bytes) and {l['asm']} library functions ({l['asmb']:,} bytes) in .asm files, and"
            f" {g['inl']} game functions ({g['inlb']:,} bytes) as inline assembly in {len(INLINE)} C files. It is written out from the original's code, so it matches by construction.",
            f"- Not counted: the Watcom C runtime, about {runtime['n']:,} functions ({runtime['b']:,} bytes), which is linked from the compiler's own libraries.", END]
    p = R / "src/README.md"; t = p.read_bytes().decode("utf-8"); nl = "\r\n" if "\r\n" in t else "\n"; block = nl.join(out)
    if BEGIN in t: t = t[:t.index(BEGIN)] + block + t[t.index(END) + len(END):]
    else: t = t.replace("## Match target and measurement" + nl, "## Match target and measurement" + nl + block + nl + nl, 1)
    p.write_bytes(t.encode("utf-8"))
    s, n = C[0], C[1]
    percent = lambda c, k: f"{c[k]['xb'] / c[k]['b']:.1%}"
    summary = [SUMMARY, f"**{percent(s, 'game')} of the MS-DOS version's game code is byte-identical to the original**, counted in bytes: {s['game']['xn']:,} of its {s['game']['n']:,} functions match completely."
               f" With the third-party libraries it is {percent(s, 'total')}. With a small correction to the compiler, which the releases do not use, the game code reaches"
               f" {percent(n, 'game')}.", SUMMARY_END]
    p = R / "README.md"; t = p.read_bytes().decode("utf-8"); nl = "\r\n" if "\r\n" in t else "\n"
    p.write_bytes((t[:t.index(SUMMARY)] + nl.join(summary) + t[t.index(SUMMARY_END) + len(SUMMARY_END):]).encode("utf-8"))
    for x in out[4:9]: print(x)


main()
