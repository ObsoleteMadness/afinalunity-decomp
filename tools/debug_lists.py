"""Write the lists of the debug monitor's manual from the game's own index files (sttng.zip: worlname.bst, w_WWscrn.bst, wWWSSobj.bst).

    python tools/debug_lists.py            rewrite docs/debug-monitor-objects.md and the world and screen tables in docs/debug-monitor.md
    python tools/debug_lists.py --check    exit code 1 when they are not up to date"""
import argparse, os, pathlib, re, struct, sys, zipfile

R = pathlib.Path(__file__).resolve().parents[1]
MANUAL, OBJECTS = R / "docs/debug-monitor.md", R / "docs/debug-monitor-objects.md"
BEGIN, END = "<!-- tools/debug_lists.py: begin -->", "<!-- tools/debug_lists.py: end -->"
ENTRY = 27                      # a world or screen: number, number again, 0 (16 bits each), name
RECORD, NAME, NOTE = 296, 6, 36  # an object: its number in the screen, its id (32 bits), name, the designers' note
# worlname.bst only says "World 4"
WORLDS = {0x00: "Crew and carried items", 0x02: "Allanor (Brinus Zeta III)", 0x03: "Morassia (Euterpe Epsilon II)",
          0x04: "Mertens Orbital Station (Cymkoe IV)", 0x05: "Frigis (Shonoisho Epsilon VI)", 0x06: "Unity Device", 0x07: "Horst III",
          0x10: "Space combat: one screen for each battle", 0x5F: "USS Enterprise"}


def text(raw):
    return " ".join(raw.split(b"\0")[0].decode("cp437").split()).replace("|", "\\|").replace("*", "\\*").replace("<", "&lt;")


def read(game):
    path = next(p for p in pathlib.Path(game).iterdir() if p.name.lower() == "sttng.zip")
    with zipfile.ZipFile(path) as z:
        files = {i.filename.lower(): i for i in z.infolist()}
        index = lambda name: [(struct.unpack_from("<H", b, o)[0], text(b[o + 6:o + ENTRY]))
                              for b in [z.read(files[name])] for o in range(0, len(b) - ENTRY + 1, ENTRY)]
        worlds = index("worlname.bst")
        screens = {w: index(f"w_{w:02x}scrn.bst") for w, _ in worlds}
        objects = {}
        for name in files:
            if re.fullmatch(r"w[0-9a-f]{4}obj\.bst", name):
                data = z.read(files[name])
                for o in range(0, len(data) - RECORD + 1, RECORD):
                    objects[struct.unpack_from("<I", data, o + 2)[0]] = text(data[o + NAME:o + NOTE]), text(data[o + NOTE:o + RECORD])
        single = {int(m[1], 16) for m in (re.fullmatch(r"o_([0-9a-f]{6})\.bst", n) for n in files) if m}
        if single != set(objects): sys.exit(f"the index files do not list the object files: {sorted(single ^ set(objects))[:5]}")
    return worlds, screens, objects


def tables(worlds, screens, objects):
    count = lambda w, s=None: sum(1 for i in objects if i >> 16 == w and s in (None, i >> 8 & 255))
    out = ["### Worlds", "", "| Type this | In object ids | World | Name in the game's file | Objects |", "|---|---|---|---|---|"]
    out += [f"| {w} | `{w:02x}` | {WORLDS[w]} | {name} | {count(w)} |" for w, name in worlds]
    for w, name in worlds:
        out += ["", f"### Screens of world {w} (`{w:02x}`): {WORLDS[w]}", "", "| Type this | In object ids | Screen | Objects |", "|---|---|---|---|"]
        out += [f"| {s} | `{w:02x}{s:02x}` | {title or '(no name)'} | {count(w, s)} |" for s, title in screens[w]]
    return "\n".join(out)


def object_list(worlds, screens, objects):
    out = ["# The game's objects", "",
           f"All {len(objects)} objects, by world and screen, for the prompts of the [debug monitor](debug-monitor.md#objects). "
           "Written by `tools/debug_lists.py` from the game's index files; do not edit.", "",
           "- **Id** is hexadecimal: type it at Display Object and Display Object Name.",
           "- **Decimal** is the same number for Load Object, which reads decimal numbers.",
           "- **Designers' note** is the comment in the game's file. Flag objects keep their value in the state (`Obj_state`).", ""]
    out += [f"- [World {w} (`{w:02x}`): {WORLDS[w]}](#world-{w})" for w, _ in worlds]
    for w, _ in worlds:
        out += ["", f'<a id="world-{w}"></a>', "", f"## World {w} (`{w:02x}`): {WORLDS[w]}"]
        titles = dict(screens[w])
        for s in sorted({i >> 8 & 255 for i in objects if i >> 16 == w}):
            out += ["", f"### {titles.get(s) or '(no name)'} (screen {s}, `{w:02x}{s:02x}`)", "", "| Id | Decimal | Name | Designers' note |", "|---|---|---|---|"]
            out += [f"| `{i:06x}` | {i} | {objects[i][0]} | {objects[i][1]} |" for i in sorted(objects) if i >> 8 == w << 8 | s]
    return "\n".join(out) + "\n"


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--game", default=os.environ.get("TREK_GAME") or str(R / "original/stunity/cd"))
    p.add_argument("--check", action="store_true")
    a = p.parse_args()
    data = read(a.game)
    manual = MANUAL.read_text("utf-8")
    new = {OBJECTS: object_list(*data),
           MANUAL: manual[:manual.index(BEGIN) + len(BEGIN)] + "\n\n" + tables(*data) + "\n\n" + manual[manual.index(END):]}
    old = [f for f, s in new.items() if not f.is_file() or f.read_text("utf-8") != s]
    for f in old:
        print(("not up to date: " if a.check else "wrote ") + f.relative_to(R).as_posix())
        if not a.check: f.write_text(new[f], "utf-8", newline="\n")
    return a.check and bool(old)


if __name__ == "__main__":
    sys.exit(main())
