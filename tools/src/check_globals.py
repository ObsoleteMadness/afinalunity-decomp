"""Report names that src/ declares for two different original addresses.

  python tools/src/check_globals.py
`extern T name; /**< DOS 0xADDR ... */` ties a name to an address; the linker only sees the name, so a second address under the same name
silently shares the first one's storage (g_screen_width was both the display and lib3d's canvas: load_screen read 0 and wiped the data segment).
Exits 1 when there are any."""
import collections, pathlib, re, sys
R = pathlib.Path(__file__).resolve().parents[2]

def conflicts():
    at = collections.defaultdict(lambda: collections.defaultdict(set))
    for p in (q for q in (R / "src").rglob("*") if q.parent.name != "tests" and ("platform" not in q.parts or q.parent.name == "dos")):
        if p.suffix not in (".cpp", ".c", ".h") or p.parent.name in ("hmi", "scitech"): continue
        for n, l in enumerate(p.read_text("utf-8", "replace").splitlines(), 1):
            where = f"{p.relative_to(R).as_posix()}:{n}"
            m = re.match(r"\s*extern\b[^;(]*?\b(\w+)\s*(?:\[[^;]*)?;.*?DOS (?:VA )?0x([0-9a-fA-F]{5,6})\b", l)
            if m: at[m[1]][int(m[2], 16)].add(where)
            m = re.match(r"#define\s+(g_\w+)\s+.*?\bDAT_([0-9a-fA-F]{8})\b", l)
            if m: at[m[1]][int(m[2], 16)].add(where)
    return {k: v for k, v in at.items() if len(v) > 1}

def main():
    bad = conflicts()
    for k, v in sorted(bad.items()):
        print(f"{k}: " + "; ".join(f"0x{a:x} ({', '.join(sorted(w)[:3])})" for a, w in sorted(v.items())))
    print(f"{len(bad)} names with more than one address")
    return 1 if bad else 0

if __name__ == "__main__": sys.exit(main())
