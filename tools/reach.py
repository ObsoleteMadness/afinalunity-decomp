"""Which rooms, objects and lines of the game can a player reach?  Follows the scripts from the triggers of the ship on.

It asks only whether something could happen, never whether its conditions hold: what it calls out of reach is so, what it calls within reach may still not be."""
import re
from collections import defaultdict

from game_data import *

SHIP, COMBAT, AWAY = 0x5f, 0x10, range(1, 10)
EVERYWHERE = 0xff
BATTLES = (0xa, 0x10, 0x11)               # COMMUNICATE: its conversation is a battle, a screen of world 0x10 (docs/engine/space-combat.md)
PROGRAM_TRIGGERS = (2, 8, 10, 0x15, 0x45, 0x47,        # trigger_find_by_id: the Garidian sector, starbases, orbits, the laboratory
                    207, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223)       # astro_pick_remark: encounters on the way
PROGRAM_OBJECTS = (0x5f0100, 0x5f0106, 0x5f0401)
ADVISERS = ["picard", "riker", "data", "troi", "worf", "crusher", "laforge", "carlstrom", "butler", "anyone"]


def references(text, world):
    """The point of a conversation in a text: (world, conversation, situations)."""
    m = re.match(r"@(?:(\d+)[,.])?(\d+)[,.]\s*(\??)(\d+)", text)
    if not m: return []
    last = int(m[4])
    return [(int(m[1]) if m[1] else world, int(m[2]), s) for s in (range(last + 1) if m[3] else [last])]


class Reach:
    def __init__(self, game):
        self.game, a = game, game.archive
        self.active = {t.id for t in game.things.values() if t.is_active}
        self.live, self.rooms, self.said, self.enabled = set(), set(), set(), set()
        self.situations, self.moved, self.why = set(), set(), {}
        self.described = set()                      # things that a script lets somebody describe
        self.triggers = {}
        data, i = a.read("trigger.dat"), 0
        while i < len(data):
            number, kind, target, on = at("<IxxxxIIB", data, i)
            self.triggers[number] = target & 0xffffff, bool(on)
            i += {0: 0x18, 1: 0x20, 2: 0x28, 3: 0x1c}[kind]
        self.fired = {n for n, (_, on) in self.triggers.items() if on}
        self.startups = {}
        for world in {t.world for t in game.things.values()}:
            if f"w_{world:02x}strt.bst" in a:
                data = a.read(f"w_{world:02x}strt.bst")
                for s in range(len(data) // 0x2d): self.startups[world, s] = data[s * 0x2d:(s + 1) * 0x2d]
        self.advice = defaultdict(set)              # world -> (conversation, situation)
        self.hints = []                             # world, level, topic, speaker, text
        for world in range(2, 8):
            topic, level, fresh = None, 0, True
            for line in a.read(f"w{world:03x}a000.dat").decode("cp437").splitlines():
                m = re.match(r"([A-Za-z]+)\s*,\s*(.*)", line)
                if m and m[1].lower() in ADVISERS:
                    self.hints.append((world, level, topic, m[1].lower(), m[2]))
                    self.advice[world].update(references(m[2], world))
                elif "#" in line: fresh, level = True, 0
                elif "~" in line: level = 2
                elif fresh and re.match(r"\s*\d", line): topic, fresh = int(re.match(r"\s*(\d+)", line)[1]), False
        # What the program itself says and does: the stock answers, the hails of ships, Q's words when the game is lost, the talk of the bridge.
        for s in (1, 2, 3, 4, 5, *range(6, 64)): self.enter(SHIP, 34, s, "program")
        self.enter(5, 15, 23, "program")
        for screen in (8, 0x50): self.open(COMBAT, screen, "program")       # a battle that no script names; the attack on a starbase
        for n in PROGRAM_TRIGGERS: self.fired.add(n)
        for n in PROGRAM_OBJECTS: self.wake(n, "program")
        self.run()

    def note(self, key, why): self.why.setdefault(key, why)

    def enter(self, world, conversation, situation, why):
        if (world, conversation, situation) not in self.situations:
            self.situations.add((world, conversation, situation)); self.note((world, conversation, situation), why)

    def wake(self, number, why):
        number &= 0xffffff
        if number in self.game.things and number not in self.live:
            self.live.add(number); self.note(number, why)

    def open(self, world, screen, why):
        if (world, screen) not in self.rooms:
            self.rooms.add((world, screen)); self.note(("room", world, screen), why)

    def run(self):
        done, before = set(), None
        while before != (state := tuple(map(len, (self.active, self.live, self.rooms, self.said, self.enabled, self.situations, self.fired, self.moved)))):
            before = state
            for n in self.fired: self.wake(self.triggers[n][0], f"trigger {n}")
            for t in self.game.things.values():
                if t.id in self.active and (t.world in (0, SHIP) or t.id in self.moved or (t.world, t.screen) in self.rooms
                                            or t.screen == EVERYWHERE and any(w == t.world for w, _ in self.rooms)):
                    self.wake(t.id, "there")
                if t.id in self.live and t.id not in done:
                    done.add(t.id)
                    if t.exit != -1: self.wake(t.exit, f"exit {object_name(t.id)}")
                    for r in references(t.talk, t.world): self.enter(*r, object_name(t.id))
                    for r in t.results: self.do(r, t.world, t)
            for world, screen in self.rooms:
                if (world, "advice") not in done:
                    done.add((world, "advice"))
                    for r in self.advice[world]: self.enter(*r, "hint")
                start = self.startups.get((world, screen))
                if start and ("start", world, screen) not in done:
                    done.add(("start", world, screen))
                    self.wake(at("<I", start, 8)[0], f"room {world:02x}{screen:02x} begins")
            for c in self.game.conversations.values():
                for r in c.responses:
                    key = (c.world, c.number, r.situation, r.id)
                    if key in self.said or key[:3] not in self.situations or not (r.state in (1, 2) or key in self.enabled): continue
                    self.said.add(key)
                    if r.next >= 0: self.enter(c.world, c.number, r.next, c.name)
                    self.enabled.update((c.world, c.number, s, n) for s, n, state in r.changes if state in (1, 2))
                    for result in r.results: self.do(result, c.world, None)

    def do(self, r, world, owner):
        b, why = r.data, f"{r.source} {r.when}"
        here = lambda w: world if w == -1 else w
        if r.kind == "alter":
            target = at("<I", b, 15)[0]
            target = owner.id if target == 0x10 and owner else target & 0xffffff
            flags, timer = at("<Hh", b, 19)
            if flags & (ACTIVATE | 8): self.active.add(target); self.note(("active", target), why)
            if flags & 8: self.moved.add(target)
            text = words(b[0x3d:0xa1])
            if b[28]: self.described.add(target)
            if text[:1] == "1":                     # said at once, in the name of the script's owner
                for ref in references(text[1:], world): self.enter(*ref, why)
            else:                                   # what the target will say
                for ref in references(text, target >> 16 if target in self.game.things else world): self.enter(*ref, why)
        elif r.kind == "react":
            w, s = at("<hh", b, 19)
            self.moved.add(at("<I", b, 15)[0] & 0xffffff)
            if s >= 0: self.open(here(w), s, why)
        elif r.kind == "screen":
            s, (w, ) = b[15], at("<h", b, 20)
            if s < 0x80: self.open(here(w), s, why)
            self.wake(at("<I", b, 24)[0], why)
        elif r.kind == "beam": self.open(here(at("<h", b, 15)[0]), at("<h", b, 33)[0], why)
        elif r.kind == "command":
            for o in (15, 19, 23): self.wake(at("<I", b, o)[0], why)
        elif r.kind == "communicate":
            target = at("<I", b, 15)[0]
            self.wake(target, why)
            c, s = at("<hh", b, 19)
            if b[23] in BATTLES: return self.open(COMBAT, c, why)
            for w in {SHIP, world, target >> 16 & 0xff}:
                if c >= 0 and (w, c) in self.game.conversations: self.enter(w, c, max(s, 0), why)
        elif r.kind == "trigger" and b[19]: self.fired.add(at("<i", b, 15)[0])
        elif r.kind == "conversation":
            w, c, s, n = at("<hhhh", b, 15)
            if b[23] in (1, 2): self.enabled.add((here(w), c, s, n))
        elif r.kind == "choice":
            target = at("<I", b, 0x97)[0]
            self.wake(target, why)
        self.fired &= set(self.triggers)
