"""Generate named DOS save slots from a fresh Ensign SAVEGAME.0.

    python tools/world_saves.py
    python tools/world_saves.py --template path/to/SAVEGAME.0 --out build/world_saves
    python tools/src/dos_load_save.py --world "World Morassia"

The output directory contains SAVEGAME.1 through SAVEGAME.8 and SAVEGAME.IDX.
The title and in-game Load menus read those files from the guest's SAVEGAME
directory. The fixtures start at beam-in with a fresh game's story state.
"""

import argparse
import os
import shutil
import struct
import sys
from contextlib import closing
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
AFU_FORMATS = os.environ.get("AFU_FORMATS")          # a clone of https://github.com/discully/afinalunity: its readers of the file formats
if not AFU_FORMATS: sys.exit("set AFU_FORMATS to a clone of https://github.com/discully/afinalunity")
sys.path.insert(0, AFU_FORMATS)
from AFU import SaveGame, World  # noqa: E402

DATA = ROOT / "original/stunity/cd/STTNG"
RUN_SAVES = ROOT / "build/dos_run/STTNG/SAVEGAME"
OUTPUT = ROOT / "build/world_saves"
NONE = 0xFFFFFFFF
CORE = 2
CORE_SIZE = 0xE4
SLOT_COUNT, NAME_SIZE = 9, 31  # src/main/adminmnu.cpp

MED_TRICORDER, TRICORDER, COMMUNICATOR, PHASER, MED_KIT = range(0x7000, 0x7005)
CREW_RANK = (0, 1, 2, 6, 5, 4, 3, 7, 8)
STARTUP_ACTIONS = (0, 1, 2, 1, 4, 5, 0)  # g_startup_actions, DOS 0x1683d0

# BEAMDOWN destinations from the story VM and Ensign teams from the DOS
# g_mission_crew table (0x16119c, indexed by world - 1). Extras are the
# equipment from its list that is in the mission's locker when it beams down.
# Morassia's t35 removes the phaser. Crusher adds both medical items.
MISSIONS = {
    2: ("Allanor", 1, (0, 2, 6, 7), (MED_KIT,)),
    3: ("Morassia", 3, (2, 4, 3, 5), (MED_KIT, MED_TRICORDER)),
    4: ("Mertens Orbital Station", 1, (1, 4, 5, 6), (MED_KIT, MED_TRICORDER)),
    5: ("Frigis", 1, (1, 2, 3, 6), ()),
    6: ("Unity Device", 1, (0, 2, 4, 8), ()),
    7: ("Horst III", 1, (0, 2, 6, 3), (0x050114, 0x050116)),
    8: ("Frigis II", 1, (0, 2, 4, 3), ()),
}


def slot_names(directory):
    path = directory / "SAVEGAME.IDX"
    raw = path.read_bytes() if path.exists() else b""
    return raw[:SLOT_COUNT * NAME_SIZE].ljust(SLOT_COUNT * NAME_SIZE, b"\0")


def slot_name(index, slot):
    offset = (slot - 1) * NAME_SIZE
    return index[offset:offset + NAME_SIZE].split(b"\0", 1)[0].decode("cp437")


def set_slot_name(index, slot, name):
    offset = (slot - 1) * NAME_SIZE
    field = name.encode("cp437")
    if len(field) >= NAME_SIZE:
        raise ValueError(f"Save name exceeds {NAME_SIZE - 1} bytes: {name}")
    return index[:offset] + field.ljust(NAME_SIZE, b"\0") + index[offset + NAME_SIZE:]


def find_slot(directory, name):
    index = slot_names(directory)
    for slot in range(1, SLOT_COUNT + 1):
        if slot_name(index, slot).casefold() == name.casefold():
            return slot
    raise ValueError(f"No save named {name!r} in {directory}")


def stage_world(name, source=OUTPUT, target=RUN_SAVES):
    """Make a named fixture available in the guest's Load menu."""
    src_slot = find_slot(source, name)
    label = slot_name(slot_names(source), src_slot)
    index = slot_names(target)
    slots = range(1, SLOT_COUNT + 1)
    slot = next((n for n in slots if slot_name(index, n) == label), None)
    if slot is None:
        slot = next((n for n in slots if not (target / f"SAVEGAME.{n}").exists()), None)
    if slot is None:
        raise ValueError(f"No free slot in {target} for {label}")
    target.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source / f"SAVEGAME.{src_slot}", target / f"SAVEGAME.{slot}")
    (target / "SAVEGAME.IDX").write_bytes(set_slot_name(index, slot, label))
    return slot


def template_state(path):
    # Parse only the VM block. The other blocks are copied verbatim, including
    # the computer block, which differs between original and rebuilt saves.
    raw = path.read_bytes()
    reader = SaveGame.File(str(path))
    with closing(reader.f):
        if reader.readString() != "STTNG_GAME":
            raise ValueError(f"Invalid save header in {path}")
        block = SaveGame.readBlockHeaders(reader)[6]
        state = SaveGame._readBlockChunks(reader, block)["objects"]
        lists = state["object_lists"]
        if (state["world"]["world_id"] != 0x5F or state["world2"]["difficulty"] != 0
                or lists["crew_ship"] != list(range(9))
                or lists["inventory_ship"] != list(range(0x7000, 0x7005))
                or state["diffs"] or state["walk_queue_1"] or state["walk_queue_2"]
                or state["crew_away_diffs"] or state["crew_stunned_diffs"]
                or state["unknown_a4_diffs"]):
            raise ValueError("Expected a fresh Ensign restart save (SAVEGAME.0)")
        # Empty diff chain, world fields, empty queues, three empty crew lists.
        reader.setPosition(block["data_offset"] + 12 + 45 + 16 + 4 + 3 * CORE_SIZE)
        if reader.readUInt32() != 0x20202020:
            raise ValueError("Unexpected VM list layout")
        SaveGame._readChunksObjectLists(reader)
        tail = raw[reader.pos():block["end_offset"]]
    return raw, block, state, tail


def object_record(data_dir, object_id, *, screen=None, position=None, state=None, flags=None):
    """Map a BST object header into the on-disk CoreDiff from newobj/diff.cpp."""
    header = (data_dir / f"o_{object_id:06x}.bst").read_bytes()[4:4 + 0x128]
    width, height = struct.unpack_from("<2H", header, 6)
    base_x, base_y, z, ux, uy, uz = struct.unpack_from("<6h", header, 0x0A)
    layer, animation, sprite = struct.unpack_from("<3H", header, 0x16)
    unused_28, unused_2c = struct.unpack_from("<2h", header, 0xBC)
    record = bytearray(CORE_SIZE)
    struct.pack_into("<4I", record, 0, object_id, CORE, 0, 0)
    struct.pack_into("<IBBHHH", record, 0x10,
                     header[0x20] if flags is None else flags,
                     header[0x21] if state is None else state,
                     0, layer, animation if position is None else 0x18, sprite)
    x, y = position if position is not None else (base_x, base_y)
    struct.pack_into("<8i", record, 0x1C, x, y, z, ux, uy, uz, unused_28, unused_2c)
    record[0x3C] = header[4] if screen is None else screen
    record[0x3D:0x3F] = header[0xCE:0xD0]
    record[0x40:0x4A] = header[0xC4:0xCE]  # voice
    struct.pack_into("<HH", record, 0x4A, 0xFFFF if width == 1 else width, 0xFFFF if height == 1 else height)
    record[0x4E:0x62] = header[0x28:0x3C]  # name
    record[0x62:0xC6] = header[0x58:0xBC]  # talk text
    record[0xC6:0xC8] = header[0xD0:0xD2]
    record[0xC8:0xCC] = header[0x1C:0x20]  # region
    record[0xCC:0xCE] = bytes((header[0x25], header[0x26]))
    record[0xD0:0xD4] = header[0x3C:0x40]  # transition
    record[0xD4:0xD8] = header[0x54:0x58]  # skills and timer
    return bytes(record)


def startup_action(data_dir, world, screen, lead):
    # load_screen(..., reload=1) skips the startup action. Put it in the
    # action queue so the VM runs it when the resumed mission begins.
    startup = (data_dir / f"w_{world:02x}strt.bst").read_bytes()
    target, action, actor, other, x, y = struct.unpack_from("<IBIIhh", startup, screen * 45 + 8)
    if target == NONE:
        return struct.pack("<II", 0x04040404, 0)
    if actor == 0x10:
        actor = lead
    return struct.pack("<IIB3xIIIii", 0x04040404, 1, STARTUP_ACTIONS[action],
                       target, other, actor, x, y)


def mission_save(template, data_dir, mission, screen, crew, extras):
    raw, block, state, tail = template
    world = 5 if mission == 8 else mission  # shiploop.cpp loads world 5 for Frigis II
    lead = next(member for member in CREW_RANK if member in crew)
    entrances = World.worldSlScr(str(data_dir / f"sl{world:03d}.scr"))["screens"]
    room = next(room for room in entrances if room["id"] == screen)
    points = next(e["vertices"] for e in room["entrances"] if e["entrance_id"] == 0)
    kit = [TRICORDER] if mission == 3 else [PHASER, TRICORDER]
    kit.extend((*extras, COMMUNICATOR))
    roster = state["object_lists"]["crew_ship"]
    locker = state["object_lists"]["inventory_ship"]

    objects = bytearray(struct.pack("<II", 0x01010101, state["current_time"]))
    if mission == 8:  # t71-mid Laraq hail selects the second Frigis visit.
        objects += struct.pack("<I", CORE) + object_record(data_dir, 0x5F060A, state=1)
    elif mission == 3:  # Keep the disabled phaser loaded without placing it in the kit.
        objects += struct.pack("<I", CORE) + object_record(data_dir, PHASER, flags=0x06)
    objects += struct.pack("<II", NONE, 0x10101010)
    # flag, phaser setting, selected crew, team lead, screen, world,
    # next entrance, current entrance, and the three BEAMDOWN fields.
    objects += struct.pack("<B10I", 0, 0, lead, NONE, screen, world, 0, 0, screen, mission, 0)
    objects += struct.pack("<II", 0x40404040, 0)
    objects += startup_action(data_dir, world, screen, lead)
    objects += struct.pack("<I", 0x02020202)
    for member, point in zip(crew, points, strict=True):
        objects += object_record(data_dir, member, screen=screen, position=(point["x"], point["y"]))
    objects += (struct.pack("<I", NONE) + bytes(CORE_SIZE - 4)) * 3

    objects += struct.pack("<I", 0x20202020)
    for kind, item_ids in (
        (0, (member for member in roster if member not in crew)),
        (3, kit),
        (4, (item for item in locker if item not in kit and (mission != 3 or item != PHASER))),
        (7, (PHASER,) if mission == 3 else ()),
    ):
        for item in item_ids:
            objects += struct.pack("<II", kind, item)
    objects += struct.pack("<II", 0x11, NONE)
    objects += tail
    return (raw[:block["data_offset"] - 4] + struct.pack("<I", len(objects) + 4)
            + objects + raw[block["end_offset"]:])


def generate(template_path, output, data_dir=DATA):
    template = template_state(template_path)
    saves = [(f"World {name}", mission_save(template, data_dir, world, screen, crew, extra))
             for world, (name, screen, crew, extra) in MISSIONS.items()]
    saves.append(("World USS Enterprise", template[0]))
    output.mkdir(parents=True, exist_ok=True)
    index = bytes(SLOT_COUNT * NAME_SIZE)
    for slot, (name, data) in enumerate(saves, 1):
        (output / f"SAVEGAME.{slot}").write_bytes(data)
        index = set_slot_name(index, slot, name)
        print(f"SAVEGAME.{slot}  {name}")
    (output / "SAVEGAME.IDX").write_bytes(index)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--template", type=Path, default=RUN_SAVES / "SAVEGAME.0")
    parser.add_argument("--data-dir", type=Path, default=DATA)
    parser.add_argument("--out", type=Path, default=OUTPUT)
    args = parser.parse_args()
    try:
        generate(args.template, args.out, args.data_dir)
    except (AssertionError, EOFError, OSError, ValueError, struct.error) as exc:
        parser.exit(1, f"Could not generate world saves from {args.template}: {exc}\n")


if __name__ == "__main__":
    main()
