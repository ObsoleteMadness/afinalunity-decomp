"""Read and rewrite original A Final Unity SAVEGAME.n files (docs/engine/save-games.md).

The writer patches fixed-size fields of a real save in place, so every block stays valid.
A template is needed: any save the original wrote (the game creates SAVEGAME.0 for a new game).

    python -I tools/afu_save.py info  SAVEGAME.0
    python -I tools/afu_save.py beam  SAVEGAME.0 OUT --world 4 --screen 1 --entrance 0
    python -I tools/afu_save.py scene SAVEGAME.0 OUT --world 4 --screen 1 --entrance 0   # start in the scene
    python -I tools/afu_save.py all   SAVEGAME.0 OUTDIR                                   # one save per world/screen

Copy an output over SAVEGAME.1..9 in a game copy and use the admin menu (Esc) -> LOAD -> Save Game n.
New Game ignores the world fields; only LOAD applies them.

Run with -I (it parses binary files).
"""
import argparse
import json
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
AFU_FORMATS = os.environ.get("AFU_FORMATS")          # a clone of https://github.com/discully/afinalunity: its readers of the file formats
if not AFU_FORMATS: sys.exit("set AFU_FORMATS to a clone of https://github.com/discully/afinalunity")
sys.path.insert(0, AFU_FORMATS)
from AFU import SaveGame  # noqa: E402

# Offsets inside the 0x10101010 "world" chunk, relative to the first byte after the tag
# (_readChunksWorld: u8, then u32 fields)
WORLD = {"phaser_level": 1, "team_lead_id": 5, "exit_id": 9, "screen_id": 13, "world_id": 17,
         "entrance_id": 21, "unknown_2c": 25, "mission_screen_id": 29, "mission_world_id": 33,
         "mission_entrance_id": 37}
NONE_WORLD = 0xffffff00
LIST_IDS = ["crew_ship", "crew_away", "crew_stunned", "inventory_away", "inventory_ship"]
# Away crew per world: crew table 0x16119c (6 ints per world), docs/engine/transporter.md. Crew ids: 5 = Crusher.
AWAY_TEAM = {2: [2, 4, 3, 5], 3: [1, 4, 5, 6], 4: [1, 2, 3, 6], 5: [0, 2, 4, 8], 6: [0, 2, 6, 3], 7: [0, 2, 4, 3]}
PHASER, TRICORDER, MED_KIT, MED_TRICORDER = 0x7003, 0x7001, 0x7004, 0x7000


def world_chunk_offset(path):
    """File offset of the first byte after the 0x10101010 tag (found by running the reader)."""
    found = []
    orig = SaveGame._readChunksWorld

    def spy(f):
        found.append(f.pos())
        return orig(f)
    SaveGame._readChunksWorld = spy
    try:
        data = SaveGame.savegame(str(path))
    finally:
        SaveGame._readChunksWorld = orig
    return found[0], data


def info(path):
    off, data = world_chunk_offset(path)
    print("world chunk at", hex(off))
    for k, v in data["objects"]["world"].items():
        print("  %-22s %s" % (k, hex(v) if isinstance(v, int) else v))
    print("  lists:", {k: [hex(i) for i in v] for k, v in data["objects"]["object_lists"].items() if v})
    print("  difficulty:", data["objects"]["world2"]["difficulty"])


def locate(path):
    """File offsets of the world chunk, the object-list run, and the objects block's size field."""
    got = {}
    o_world, o_lists, o_chunks = SaveGame._readChunksWorld, SaveGame._readChunksObjectLists, SaveGame._readBlockChunks

    def w(f):
        got["world"] = f.pos()
        return o_world(f)

    def l(f):
        got["lists"] = f.pos()
        r = o_lists(f)
        got["lists_end"] = f.pos()
        return r

    def c(f, block):
        got["size_field"] = block["data_offset"] - 4
        return o_chunks(f, block)
    SaveGame._readChunksWorld, SaveGame._readChunksObjectLists, SaveGame._readBlockChunks = w, l, c
    try:
        SaveGame.savegame(str(path))
    finally:
        SaveGame._readChunksWorld, SaveGame._readChunksObjectLists, SaveGame._readBlockChunks = o_world, o_lists, o_chunks
    return got


def patch(src, dst, away=None, lists=None, **fields):
    """Rewrite fields of the world chunk. `lists` = {list name: [object ids]} replaces those object lists
    (the run is variable length, so the objects block's size field is fixed up)."""
    at = locate(src)
    b = bytearray(Path(src).read_bytes())
    for k, v in fields.items():
        if v is not None:
            struct.pack_into("<I", b, at["world"] + WORLD[k], v & 0xffffffff)
    if lists:
        _, data = world_chunk_offset(src)
        cur = {k: list(v) for k, v in data["objects"]["object_lists"].items()}
        cur.update(lists)
        names = list(data["objects"]["object_lists"].keys())
        old_end = b[at["lists_end"] - 8:at["lists_end"]]  # terminator pair (0x11, x)
        run = bytearray()
        for lid, name in enumerate(names):
            for oid in cur[name]:
                run += struct.pack("<II", lid, oid)
        run += bytes(old_end)
        delta = len(run) - (at["lists_end"] - at["lists"])
        b[at["lists"]:at["lists_end"]] = run
        size = struct.unpack_from("<I", b, at["size_field"])[0]
        struct.pack_into("<I", b, at["size_field"], size + delta)
    Path(dst).parent.mkdir(parents=True, exist_ok=True)
    Path(dst).write_bytes(b)
    SaveGame.savegame(str(dst))  # re-parse: refuses to leave a save the reader rejects
    return dst


def scene_save(src, dst, world, screen, entrance, team_lists=False):
    """Start in a scene. With team_lists, also put the crew table's team and kit in the away lists.
    EXPERIMENTAL: the original hangs on a black screen when crew_away is set without per-member object diffs
    (0x02020202 section: screen, position, ...), so this is off by default; the away panel then starts empty."""
    team = AWAY_TEAM.get(world) if team_lists else None
    lists = {}
    lead = None
    if team:
        kit = [PHASER, TRICORDER] + ([MED_KIT, MED_TRICORDER] if 5 in team else [])
        lists = {"crew_away": team, "crew_away_original": team, "inventory_away": kit}
        lead = team[0]
    return patch(src, dst, lists=lists, world_id=world, screen_id=screen, entrance_id=entrance, team_lead_id=lead)


def all_scenes():
    """(world, screen, entrance) for every screen in assets/screens (tools/screen_index.py)."""
    out = []
    for d in sorted((ROOT / "assets" / "screens").glob("world_*")):
        for f in sorted(d.glob("s[0-9]*.json")):
            j = json.loads(f.read_text())
            if not (isinstance(j, dict) and "screen" in j and "world" in j):
                continue
            ents = [e["id"] for e in j.get("entrances", [])]
            out.append((j["world"], j["screen"], ents[0] if ents else 0))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["info", "beam", "scene", "all"])
    ap.add_argument("src")
    ap.add_argument("out", nargs="?")
    ap.add_argument("--world", type=lambda x: int(x, 0))
    ap.add_argument("--screen", type=lambda x: int(x, 0), default=1)
    ap.add_argument("--team", action="store_true", help="experimental: fill the away lists (hangs the original)")
    ap.add_argument("--entrance", type=lambda x: int(x, 0), default=0)
    a = ap.parse_args()
    if a.cmd == "info":
        return info(a.src)
    if a.cmd == "beam":
        patch(a.src, a.out, mission_world_id=a.world, mission_screen_id=a.screen, mission_entrance_id=a.entrance)
    elif a.cmd == "scene":
        scene_save(a.src, a.out, a.world, a.screen, a.entrance, a.team)
    elif a.cmd == "all":
        outdir = Path(a.out or "build/saves")
        index = []
        for w, sc, en in all_scenes():
            name = "w%02x_s%02x.sav" % (w, sc)
            scene_save(a.src, outdir / name, w, sc, en, a.team)
            index.append(name)
        print("wrote %d saves to %s" % (len(index), outdir))
        return
    print("wrote", a.out)


if __name__ == "__main__":
    main()
