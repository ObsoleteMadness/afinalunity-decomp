"""Writes tools/re/symbols.tsv: every name we have for an address of STTNG.OVL, for Ghidra (ImportSymbols.java) or any other tool.

  python tools/re/make_symbols.py            writes the file from the tables and the source
  python tools/re/make_symbols.py --check    only tells whether it is up to date (exit code 1 when not)
  python tools/re/make_symbols.py --library build/libmatch.tsv build/libmatch_externs.tsv
                                             first renews tables/library.tsv from the output of tools/src/libmatch.py

Where a name comes from, the first that has one:
  functions   src/MERGED.tsv; tables/library.tsv (Watcom's runtime, by its own symbols); labels.txt; else a function without a name
  data        tools/src/globals.txt; tables/library.tsv; labels.txt
Prototypes, types and descriptions are read from src/ (the definition and its @brief, the `extern` line).
"""
import collections, csv, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
RE = ROOT / "tools/re"
OUT = RE / "symbols.tsv"
DATA = 0xf0000
AUTOMATIC = re.compile(r"^(FUN_|caseD_|thunk_|switchD)")


def rows(path):
    return [l.split("\t") for l in path.read_text("utf-8").splitlines()]


def hand_kept(path):
    """{address: (name, rest of the line)} of labels.txt or globals.txt."""
    found = {}
    for line in path.read_text("utf-8").splitlines():
        m = re.match(r"([0-9a-fA-F]{4,8})\s+(\S+)\s*(.*)", line)
        if m: found[int(m[1], 16)] = (m[2], m[3])
    return found


def renew_library(matches, externs):
    """Watcom's own names: of modules found at one place only, and of the data and functions they refer to."""
    names = {}
    for r in csv.DictReader(open(matches, encoding="utf-8"), delimiter="\t"):
        if r["unique"] != "1": continue
        for p in r["publics"].split():
            name, offset = p.rsplit("@", 1)
            names.setdefault(int(r["va"], 16) + int(offset, 16), (name, r["library"], r["module"]))
    votes = collections.defaultdict(dict)
    for r in csv.DictReader(open(externs, encoding="utf-8"), delimiter="\t"): votes[r["name"]][int(r["va"], 16)] = int(r["votes"])
    for name, places in votes.items():
        best = sorted(places.items(), key=lambda p: -p[1])
        if len(best) > 1 and best[0][1] < 3 * best[1][1]: continue     # two modules' own symbols of the same name
        names.setdefault(best[0][0], (name, "", ""))
    text = "va\tname\tlibrary\tmodule\n" + "".join("%x\t%s\t%s\t%s\n" % (a, *names[a]) for a in sorted(names))
    (RE / "tables/library.tsv").write_text(text, "utf-8", newline="\n")


def one_line(text): return re.sub(r"\s+", " ", text).strip()


def blanked(text):
    """The text with spaces in place of its comments, so that every position stays the same."""
    return re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: re.sub(r"[^\n]", " ", m[0]), text, flags=re.S)


def described(comment):
    """The @brief of a Doxygen comment, or its first sentence."""
    text = one_line(re.sub(r"\n\s*\*(?!/)", " ", re.sub(r"^/\*+<?|\*/$", "", comment.strip())))
    text = re.split(r"(?<!^)\s@(?!brief)", re.sub(r"^@brief\s+", "", text))[0]
    return "" if text.startswith("@") else re.sub(r"^DOS 0x[0-9a-f]+:?\s*", "", text)


def definitions(path):
    """{name: [(prototype, brief)]} of the functions defined in a source file."""
    found = {}; text = path.read_text("utf-8", "replace"); code = blanked(text)
    pattern = r"^(?=[A-Za-z_~])([^;{}()=#]*?[\s*&])??((?:\w+::)?(?:operator[^\s(]+|~?\w+))[ \t]*(\([^;{}]*?\))\s*(?::[^;{}]*)?(?:const\s*)?\{"
    for m in re.finditer(pattern, code, re.M):
        before = text[:m.start()].rstrip()
        brief = described(before[before.rfind("/*"):]) if before.endswith("*/") else ""
        found.setdefault(m[2], []).append((one_line((m[1] or "") + m[2] + m[3]), brief))
    return found


def variables_of_source():
    """{variable: (type, description)}: from the `extern` lines of the headers and the definitions."""
    found = {}
    files = sorted((ROOT / "src").rglob("*.h")) + sorted((ROOT / "src").rglob("*.c*"))
    for path in files:
        if any(part in ("tests", "scummvm", "sdl", "web", "win", "shared", "hmi", "scitech") for part in path.parts): continue
        pattern = r"^(?:extern[ \t]+)?(?:\"C\"[ \t]+)?(?:static[ \t]+)?([A-Za-z_][\w \t*:]*?[ \t*])(\w+)[ \t]*((?:\[[^\]\n]*\])*)[ \t]*(?:=[^\n]*|;)[ \t]*(/\*[*!]<.*?\*/)?"
        for m in re.finditer(pattern, path.read_text("utf-8", "replace"), re.M | re.S):
            if m[1].split()[0] in ("return", "typedef", "goto", "using", "else", "case"): continue
            old = found.get(m[2], ("", "")); text = described(m[4]) if m[4] else ""
            kind = one_line(m[1]) + m[3]
            found[m[2]] = (kind if not old[0] or "[]" in old[0] and m[3] else old[0], old[1] or text)
    return found


def make():
    labels = hand_kept(RE / "labels.txt"); variables = hand_kept(ROOT / "tools/src/globals.txt")
    library = {int(r[0], 16): r[1:] for r in rows(RE / "tables/library.tsv")[1:]}
    listed = {int(r[0], 16): r[2] for r in rows(RE / "tables/funcs.tsv")}
    sizes = {int(r[0], 16): int(r[1]) for r in rows(RE / "tables/funcs.tsv")}
    types = variables_of_source(); lines = {}; sources = {}; used = collections.Counter()

    def note(address):
        text = labels[address][1] if address in labels else ""
        return one_line(text.lstrip("# "))

    for r in rows(ROOT / "src/MERGED.tsv")[1:]:
        address, name, file = int(r[0], 16), r[1].split("#")[0], r[2]
        if file not in sources:
            path = ROOT / "src" / file
            sources[file] = definitions(path) if path.is_file() else {}
        found = sources[file].get(name, [])
        prototype, brief = found[min(used[file, name], len(found) - 1)] if found else ("", "")
        used[file, name] += 1
        lines[address] = ("function", name, file, prototype, brief or note(address))
    for address, (name, lib, module) in library.items():
        if address in lines: continue
        kind = "data" if address >= DATA or (address not in listed and not lib) or name.startswith("W?$Wt") else "function"      # W?$Wt...: C++ type signatures
        lines[address] = (kind, name, f"{lib}({module})" if lib else "Watcom runtime", "", note(address))
    for address, (name, rest) in variables.items():
        kind, _, comment = rest.partition("#")
        known, text = types.get(name, ("", "")); kind = kind.strip()
        lines[address] = ("data", name, "", known or ("" if kind == "?" else kind), one_line(comment) or text)
    for address, (name, _) in labels.items():
        if address in lines: continue
        entry = address in listed and not listed[address].startswith("caseD_")
        lines[address] = ("data" if address >= DATA else "function" if entry else "label", name, "", "", note(address))
    for address, name in listed.items():
        if address in lines or not AUTOMATIC.match(name) or name.startswith("caseD_"): continue
        if not any(a in lines for a in range(address + 1, address + sizes[address])): lines[address] = ("function", "", "", "", "")
    head = ("# Names for STTNG.OVL 1.01a (tools/re/checksums.tsv), loaded by tools/re/le_loader.py at 0x10000. Made by tools/re/make_symbols.py: do not edit.\n"
            "va\tkind\tname\tfile\ttype\tnote\n")
    return head + "".join("%x\t%s\n" % (a, "\t".join(lines[a])) for a in sorted(lines))


def main():
    a = sys.argv[1:]
    if a[:1] == ["--library"]: renew_library(a[1], a[2])
    text = make()
    if a == ["--check"]:
        if OUT.read_text("utf-8") != text: sys.exit("tools/re/symbols.tsv is not up to date: run tools/re/make_symbols.py")
        return
    OUT.write_text(text, "utf-8", newline="\n")
    kinds = collections.Counter(l.split("\t")[1] + (" without a name" if not l.split("\t")[2] else "") for l in text.splitlines()[2:])
    print("; ".join(f"{n} {k}" for k, n in kinds.most_common()))


if __name__ == "__main__": main()
