"""What is on the CD but never used: writes docs/cutting-room-floor-lists.md (docs/cutting-room-floor.md tells about it).

    python tools/unused_assets.py [--data FOLDER_OF_STTNG.ZIP] [--check]

--check compares with the page instead of writing it.  "Unused" means that no script which a player can reach (reach.py) and no line of src/ names it."""
import argparse, re, sys
from collections import defaultdict
from pathlib import Path

from reach import *

ROOT = Path(__file__).resolve().parent.parent
PAGE = ROOT / "docs" / "cutting-room-floor-lists.md"
ENTERPRISE, SETS_SPRITE = 0x5f0100, 31000                       # its animation is the picture on the bridge's viewscreen
VIEWS_OF_PROGRAM = (0x30b, 0x30f, 0x336, 0x337)
CONVERSATION, TURN_RIGHT, TURN_LEFT, IN_TEXT, OTHERS = 0xfe, 0xfb, 0xfc, 0xfd, 0xff
# No script and no line of src/ names these recordings; what they say was written down by a speech recogniser (Whisper small.en).
TRANSCRIBED = {
    "fe0102d0": "Alert level 2.", "fe0102d1": "Go to Yellow Alert!", "fe0102df": "The ship is drifting.", "fe040240": "Our phaser fire hit the target.",
    "fe040446": "The ship has sustained major damage.", "fe040447": "The ship is trying to hail us.", "fe040449": "Target raising shield.",
    "fe04044b": "Klingon destroyed.", "fe04044c": "The target is out of phaser range.", "fe04044d": "The target is out of photon torpedo range.",
    "fe090072": "Warning, selected destination is an antimatter cloud.", "fe090077": "Warning, entering nebula, reducing speed.",
    "fe0900ac": "Warning, computer core failure imminent.", "fe0900b1": "No beam down coordinates have been entered.",
    "fe0900b2": "Select beam down coordinates.", "fe0900c1": "Warning, antimatter cloud.", "fe09106e": "Warning, selected destination is a quasaroid.",
    "fe09106f": "Warning, selected destination is a subspace vortex.", "fe091070": "Warning, selected destination is an ion storm.",
    "fe091071": "Warning, selected destination is a black hole."}


def source_text():
    parts = [p.read_text("utf-8", "replace") for p in sorted((ROOT / "src").rglob("*")) if p.suffix in (".cpp", ".c", ".h") and "tests" not in p.parts]
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", "\n".join(parts), flags=re.S)


def voice_file(kind, who, voice):
    number, group, subgroup = voice
    if number == -1 or subgroup == -1: return None
    who, number, group = who if 0 <= who <= 9 else OTHERS, number & 0xff, group & 0xff
    if group == CONVERSATION: return f"{group:02x}{who:02x}{subgroup & 0xff:02x}{number:02x}.vac"
    if kind: return f"{group:02x}{kind}{subgroup & 0xf:x}{who:02x}{number:02x}.vac"
    return f"{group:02x}{subgroup & 0xff:02x}{who:02x}{number:02x}.vac"


def people(numbers):
    """The crew members (or OTHERS) that a script means."""
    out = set()
    for n in numbers or {-1}:
        n &= 0xffffffff
        if n in (0x10, 0xffffffff): out |= {*range(10), OTHERS}
        elif 0x20 <= n < 0x40: out.add(n & 0xf if n & 0xf < 10 else OTHERS)
        else: out.add(n if n < 10 else OTHERS)
    return out


def silent_cues(source):
    """The files of the battle reports (g_unit_cues) that no line of the game plays: {file: what it is called in cues.h}."""
    table = (ROOT / "src" / "engineer" / "audio.cpp").read_text("utf-8")
    return {m[1].lower(): m[2] for m in re.finditer(r'"([\w]+\.\w+)"[^\n]*(CUE_\w+) \*/', table) if len(re.findall(rf"\b{m[2]}\b", source)) < 2}


def ship_files(source):
    """The pictures and sounds that a ship has of its own: "__PHASER.SPR" with the letter of its kind (geoload_create_combat_ship)."""
    table = re.search(r"g_ship_type_effects\[\d*\]\s*=\s*\{(.*?)\};", source, re.S)[1]
    ends = {1: "_shield.spr", 2: "_phaser.spr", 4: "_photon.spr", 8: "_phaser.mac", 0x10: "_photon.mac"}
    return {chr(int(letter)).lower() + end for letter, own in re.findall(r"\{(\d+),\s*\{0\},\s*(\d+)\}", table) for bit, end in ends.items() if int(own) & bit}


class Unused:
    def __init__(self, folder):
        self.game = game = Game(folder)
        self.reach, self.archive, self.source = Reach(game), game.archive, source_text()
        self.silent, self.of_ships = silent_cues(self.source), ship_files(self.source)
        self.voices(); self.sounds(); self.sprites()

    def is_live(self, result): return result.source[0] == "w" or int(result.source, 16) in self.reach.live

    def name(self, number):
        thing = self.game.things.get(number & 0xffffff)
        return thing.name if thing else ""

    def voices(self):
        """file -> [(who says it, the text, where it stands, can it be reached)]"""
        lines, reach = defaultdict(list), self.reach
        def add(kind, who, voice, text, where, reached, name=""):
            if file := voice_file(kind, who, voice): lines[file].append((CREW[who] if who < 10 else name, text, where, reached))
        for t in self.game.things.values():
            live = t.id in reach.live
            for who, text, voice in t.descriptions:
                for p in people(who): add("l", p, voice, text, f"{object_name(t.id)} {t.name}", live or t.id in reach.described)
            if t.talk:
                for p in people({t.id if t.id < 16 else 0xffff}): add("t", p, t.voice, t.talk, f"{object_name(t.id)} {t.name}", live, t.name)
        for r in self.game.results:
            if r.kind != "alter": continue
            voice, target = at("<iih", r.data, 0xa5), at("<I", r.data, 15)[0]
            if voice[0] != -1:
                for p in (*range(10), OTHERS):
                    for kind in "tl": add(kind, p, voice, words(r.data[0x3d:0xa1])[1:], r.source, self.is_live(r), self.name(target))
        for c in self.game.conversations.values():
            for r in c.responses:
                said, where = (c.world, c.number, r.situation, r.id) in reach.said, f"{c.name[:-4]} {r.situation}.{r.id}"
                if r.voice[1] == IN_TEXT and len(r.text) == 0xfe:
                    for m in re.finditer(r"(\d)([0-9a-fA-F])([0-9a-fA-F]{2})", r.text[r.text.rfind("@", 0, 0xfd) + 1:0xfd]):
                        add(None, int(m[1]), (int(m[3], 16), CONVERSATION, int(m[2], 16)), r.shown, where, said)
                elif r.voice[1] not in (TURN_LEFT, TURN_RIGHT):
                    for p in people(r.speakers): add(None, p, r.voice, r.shown, where, said)
                for text, voice in r.replies:
                    for p in people({r.responder}): add(None, p, voice, text, where, said, self.name(r.responder))
        named = [n.lower() for n in re.findall(r'"(\w+\.vac)"', self.source, re.I)]
        in_source = {n for n in named if n not in self.silent or named.count(n) > 1}
        table = re.search(r"g_transporter_crew_voice_ids\[\d*\]\s*=\s*\{([^}]*)\}", self.source)[1]
        in_source |= {f"fe09{int(n):04x}.vac" for n in table.split(",")}
        hurt = re.search(r"g_crew_hurt_voice\[\d*\]\s*=\s*\{([^}]*)\}", self.source)[1]
        in_source |= {f"fe{who:02x}{int(n):04x}.vac" for who, n in enumerate(hurt.split(",")) if int(n) >= 0}
        self.lines = lines
        self.heard = {f for f, uses in lines.items() if any(u[3] for u in uses)} | in_source
        self.unheard = [f for f in self.archive.ending(".vac") if f not in self.heard]

    def sounds(self):
        cues = {int(m[1]): m[2].lower() for m in re.finditer(r'\{(5\d\d),\s*"([^"]+)"', self.source)}
        played = defaultdict(list)
        for r in self.game.results:
            if r.kind == "general": played[at("<h", r.data, 17)[0]].append(r)
        others = re.sub(r'\{5\d\d,\s*"[^"]+"\}', "", self.source).lower()
        inside = b"\n".join(self.archive.read(n).lower() for n in self.archive.ending(".spr"))
        self.unplayed = []
        for f in self.archive.ending(".mac", ".rac"):
            if f'"{f}"' in others and f not in self.silent or f in self.of_ships or re.fullmatch(r"(ad|zo|lb|s5|ud|h3)int\d\d\.rac", f) or f.encode() in inside: continue
            uses = [r for number, name in cues.items() if name == f for r in played[number]]
            if any(self.is_live(r) for r in uses): continue
            self.unplayed.append((f, next((str(n) for n, name in cues.items() if name == f), ""), sorted({r.source for r in uses})))

    def sprites(self):
        names, shown, by = self.game.sprites, set(), defaultdict(list)
        here = set(self.archive.ending(".spr"))
        def use(number, live, who):
            if 0 <= number < len(names):
                by[names[number]].append(who)
                if live: shown.add(names[number])
        for n in VIEWS_OF_PROGRAM: use(n, True, "program")
        for t in self.game.things.values(): use(t.sprite, t.id in self.reach.live, t.id)
        for r in self.game.results:
            if r.kind != "alter": continue
            target, number = at("<I", r.data, 15)[0] & 0xffffff, at("<h", r.data, 25)[0]
            if number >= SETS_SPRITE: use(number - SETS_SPRITE, self.is_live(r), r.source)
            elif target == ENTERPRISE and number > 0: use(number, self.is_live(r), r.source)
        for m in re.finditer(r"([0-9a-f]+)\s+(\S+\.spr)", self.archive.read("icon.map").decode("cp437").lower()):
            thing = int(m[1], 16)
            by[m[2]].append(thing)
            if thing in self.reach.live or thing >> 16 == 0: shown.add(m[2])
        code = self.source.lower()
        shown |= self.of_ships | {n for n in here if f'"{n}"' in code}
        self.unshown = [(n, n in names, [w for w in by[n] if isinstance(w, int)]) for n in sorted(here - shown)]
        self.absent = [n for n in dict.fromkeys(names) if n not in here]


def cell(text): return " ".join(text.replace("|", "\\|").replace("_", "\\_").split())


def speech(text): return cell(text.replace("[", "-"))           # the font has a dash in the place of "["


def page(u):
    game, reach, out = u.game, u.reach, []
    put = out.append
    put("# Cutting-room floor: the lists\n")
    put("Written by `tools/unused_assets.py`; do not edit. What it means, with pictures and doubts: [cutting-room-floor.md](cutting-room-floor.md).\n")

    put(f"## Recordings that are never heard ({len(u.unheard)} of {len(u.archive.ending('.vac'))})\n")
    groups = defaultdict(list)
    said_by_cue = dict(re.findall(r'(CUE_\w+) = \w+,\s*/\*\*< "([^"]*)"', (ROOT / "src" / "include" / "cues.h").read_text("utf-8")))
    for f in u.unheard:
        uses = u.lines.get(f)
        if f in u.silent:
            groups["Battle reports that no code plays"].append((f, CREW[int(f[2:4], 16)] if f[:2] == "fe" else "Computer", said_by_cue[u.silent[f]], u.silent[f]))
            continue
        if not uses: groups["Named by nothing"].append((f, CREW[int(f[2:4], 16)], TRANSCRIBED.get(f[:8], "?"), "")); continue
        who, text, where, _ = max(uses, key=lambda use: (bool(use[1].strip()), bool(use[0])))
        head = f"Conversation {where.split()[0]}" if where[0] == "w" else "Descriptions and remarks"
        groups[head].append((f, who, text, where.split(" ", 1)[1] if where[0] == "w" else where))
    for head in sorted(groups, key=lambda h: (h != "Named by nothing", h[0] == "C", h)):
        world = head.split()[-1] if head[0] == "C" else ""
        extra = ""
        if world:
            c = game.conversations[int(world[1:4], 16), int(world[5:8])]
            n = sum((c.world, c.number, r.situation, r.id) in reach.said for r in c.responses)
            extra = ": never opened" if n == 0 else ""
        put(f"### {head}{extra}\n")
        put("| Recording | Who | Text | " + ("Situation" if world else "Where") + " |\n|---|---|---|---|")
        for f, who, text, where in groups[head]: put(f"| `{f}` | {cell(who)} | {speech(text)} | {cell(where)} |")
        put("")

    put("## Conversations that are never opened\n")
    put("| File | Lines | Who | First words |\n|---|---:|---|---|")
    for c in sorted(game.conversations.values(), key=lambda c: c.name):
        if any((c.world, c.number, r.situation, r.id) in reach.said for r in c.responses) or not c.responses: continue
        who = list(dict.fromkeys(filter(None, (u.name(r.responder) if r.responder > 0xffff else "" for r in c.responses))))
        first = next((t for r in c.responses for t in (r.shown, *(x for x, _ in r.replies)) if t.strip()), "")
        put(f"| `{c.name}` | {len(c.responses)} | {cell(', '.join(who[:4]))} | {speech(first[:120])} |")
    put("")

    put("## Things that never appear\n")
    put("Objects that are switched off in their files and that nothing within reach switches on, and those of rooms that nobody enters. Left out are\n"
        "nameless ones, and those that only hold a number for scripts.\n")
    put("| Object | Name | Picture | What is said about it |\n|---|---|---|---|")
    for t in sorted(game.things.values(), key=lambda t: t.id):
        picture = game.sprites[t.sprite] if 0 <= t.sprite < len(game.sprites) else ""
        said = next((text for _, text, _ in t.descriptions if text.strip()), "")
        if t.id in reach.live or t.id in reach.described or t.world == COMBAT or not t.name.strip(" -") or "empty" in t.name: continue
        if picture or said or t.results or t.talk: put(f"| `{object_name(t.id)}` | {cell(t.name)} | {picture} | {speech(said)} |")
    put("")

    put(f"## Sounds that are never played ({len(u.unplayed)})\n")
    put("| File | Sound id | Named by |\n|---|---|---|")
    for f, cue, by in u.unplayed: put(f"| `{f}` | {cue} | {', '.join(by) or 'nothing'} |")
    put("")

    put(f"## Sprites that are never shown ({len(u.unshown)})\n")
    put("| File | In `sprite.lst` | Belongs to |\n|---|---|---|")
    for n, listed, by in u.unshown: put(f"| `{n}` | {'yes' if listed else 'no'} | {cell(', '.join(f'{object_name(i)} {u.name(i)}' for i in by))} |")
    put("")
    put(f"## Sprites that `sprite.lst` names, but the CD lacks ({len(u.absent)})\n")
    put(", ".join(f"`{n[:-4]}`" for n in u.absent) + "\n")
    return "\n".join(out)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--data", default=ROOT / "original" / "stunity" / "cd", help="the folder with STTNG.ZIP")
    p.add_argument("--check", action="store_true")
    a = p.parse_args()
    text = page(Unused(a.data))
    if a.check: sys.exit(0 if PAGE.read_text("utf-8") == text else f"{PAGE.name} is out of date")
    PAGE.write_text(text, "utf-8", newline="\n")


if __name__ == "__main__": main()
