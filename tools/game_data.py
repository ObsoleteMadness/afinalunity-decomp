"""Read the game's scripts, conversations and rooms (STTNG.ZIP), for tools that ask what refers to what.

The layouts are those of docs/engine/world-database.md, script-vm.md and conversations.md."""
import re, struct, zipfile
from pathlib import Path

ACTIVE = 0x20                               # flag of an object: it is there
ACTIVATE = 0x100                            # ALTER: make it so
CREW = ["Picard", "Riker", "Data", "Troi", "Worf", "Crusher", "La Forge", "Carlstrom", "Butler", "Computer"]
MARKS = {0x1123, 0x1125, 0x1126, 0x1127}    # records without a length
LISTS = {0x1102: "use", 0x1103: "get", 0x1104: "look", 0x1105: "timer", 0x1135: "said", 0x1136: "stun", 0x1137: "gtp", 0x1138: "kill"}
KINDS = {0x1106: "condition", 0x1107: "alter", 0x1108: "react", 0x1109: "command", 0x1110: "screen", 0x1111: "path", 0x1113: "general",
         0x1114: "conversation", 0x1115: "beam", 0x1116: "trigger", 0x1117: "communicate", 0x1118: "choice"}
RESPONSE_SIZE = 0x136
at = struct.unpack_from


def words(raw):
    return raw.split(b"\0")[0].decode("cp437")


def object_name(number):
    return f"{number & 0xffffff:06x}"


class Archive:
    def __init__(self, folder):
        path = next(p for p in Path(folder).iterdir() if p.name.lower() == "sttng.zip")
        self.zip = zipfile.ZipFile(path)
        self.names = {i.filename.lower().split("/")[-1]: i for i in self.zip.infolist() if not i.is_dir()}

    def __contains__(self, name): return name in self.names

    def read(self, name): return self.zip.read(self.names[name])

    def ending(self, *ends): return sorted(n for n in self.names if n.endswith(ends))


class Result:
    """One step of a script: its kind and the bytes of its record."""
    def __init__(self, kind, data, source, when):
        self.kind, self.data, self.source, self.when = kind, data, source, when

    def ids(self):
        """The objects that it names."""
        where = {"alter": [15], "react": [15], "command": [15, 19, 23], "communicate": [15], "condition": [15, 19, 0x17, 0x2a, 0x3d, 0x50],
                 "screen": [24, 29, 33], "choice": [0x97]}.get(self.kind, [])
        return {at("<I", self.data, o)[0] for o in where if o + 4 <= len(self.data)} - {0xffffffff}


def read_list(data, i, source):
    """The results of the lists of a file, wherever they stand."""
    when, out = "", []
    while i + 2 <= len(data):
        tag, = at("<H", data, i); i += 2
        if tag in MARKS: continue
        if tag in LISTS:
            when = LISTS[tag]; i += 1
            continue
        if tag == 0x1128:
            i += 2 + RESPONSE_SIZE
            continue
        size, = at("<H", data, i); i += 2
        if tag in KINDS: out.append(Result(KINDS[tag], data[i:i + size], source, when))
        i += size
    return out


class Thing:
    """An object: o_WWSSNN.bst, and what phasers do to it."""
    def __init__(self, archive, name):
        data = archive.read(name)
        b = data[4:]
        self.id = at("<I", b, 0)[0] & 0xffffff
        self.world, self.screen, self.exit = self.id >> 16, b[4], at("<i", b, 0x40)[0]
        self.sprite, = at("<h", b, 0x1a)
        self.flags, self.state = b[0x20], b[0x21]
        self.name, self.talk = " ".join(words(b[0x28:0x40]).split()), words(b[0x58:0xbc])
        self.voice = at("<iih", b, 0xc4)
        self.descriptions = []
        i = 4 + at("<H", data, 2)[0]
        while i + 4 <= len(data) and at("<H", data, i)[0] == 0x1101:
            size, = at("<H", data, i + 2)
            who, text = [s for s in data[i + 4:i + 19] if s != 0xff], words(data[i + 19:i + 19 + 150])
            i += 4 + size
            voice = (-1, -1, -1)
            if i + 4 <= len(data) and at("<H", data, i)[0] == 0x1140:
                voice = at("<iih", data, i + 4)
                i += 4 + at("<H", data, i + 2)[0]
            self.descriptions.append((who, text, voice))
        self.results = read_list(data, i, object_name(self.id))
        shot = name.replace("o_", "p_")
        if shot in archive: self.results += read_list(archive.read(shot), 0, object_name(self.id))

    @property
    def is_active(self): return bool(self.flags & ACTIVE)


class Response:
    def __init__(self, body):
        self.situation, self.id = None, at("<H", body, 0)[0]
        self.text, self.state, self.next = words(body[2:257]), body[257], at("<h", body, 264)[0]
        self.responder, self.voice = at("<i", body, 286)[0], at("<iih", body, 300)
        self.speakers, self.replies, self.changes, self.results = set(), [], [], []

    @property
    def shown(self): return re.sub(r"\s*@[^@]*@$", "", self.text) if len(self.text) == 0xfe else self.text


class Conversation:
    """wWWWcNNN.bst"""
    CHANGES = {0x1130: 3, 0x1131: 1, 0x1132: 2, 0x1133: 4}

    def __init__(self, archive, name):
        self.name, self.world, self.number = name, int(name[1:4], 16), int(name[5:8])
        data = archive.read(name)
        self.responses, i, last = [], 0, None
        while i + 4 <= len(data):
            tag, = at("<H", data, i); i += 2
            if tag in MARKS: continue
            if tag in LISTS: i += 1; continue
            if tag == 0x1128:
                last = Response(data[i + 2:i + 2 + RESPONSE_SIZE]); last.situation, = at("<H", data, i)
                self.responses.append(last); i += 2 + RESPONSE_SIZE
                continue
            size, = at("<H", data, i); i += 2
            b = data[i:i + size]; i += size
            if tag == 0x1129: last.speakers.add(at("<i", b, 0)[0])
            elif tag == 0x1134: last.replies.append((words(b[:0x103]), at("<iih", b, 0x103)))
            elif tag in KINDS: last.results.append(Result(KINDS[tag], b, name, "said"))
            elif tag in self.CHANGES: last.changes.append((*at("<HH", b, 0), self.CHANGES[tag]))

    @property
    def results(self): return [result for response in self.responses for result in response.results]


class Game:
    def __init__(self, folder):
        self.archive = a = Archive(folder)
        self.things = {t.id: t for t in (Thing(a, n) for n in a.ending(".bst") if n.startswith("o_"))}
        self.conversations = {(c.world, c.number): c for c in (Conversation(a, n) for n in a.ending(".bst") if re.fullmatch(r"w[0-9a-f]{3}c\d{3}\.bst", n))}
        self.results = [r for t in self.things.values() for r in t.results] + [r for c in self.conversations.values() for r in c.results]
        self.sprites = [n.decode("ascii").lower() + ".spr" for n in a.read("sprite.lst")[4:].split(b"\0") if n]
        self.rooms = {}
        for name in a.ending(".scr"):
            if not name.startswith("sl"): continue
            data, world = a.read(name), int(name[2:5])
            for k in range(at("<H", data)[0]):
                screen, offset = at("<ii", data, 2 + 8 * k)
                self.rooms[world, screen] = words(data[offset + 1:offset + 14]).lower(), words(data[offset + 15:offset + 28]).lower()
