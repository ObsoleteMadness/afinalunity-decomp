"""Patch a COPY of STTNG.OVL so the original game's built-in debug code can be switched on.

    python -I tools/re/patch_ovl.py <in STTNG.OVL> <out STTNG.OVL> debug-menu[,mono-ram][,hook-loadworld|hook-loadscreen|hook-0x<VA of a dbgmenu_* handler in tools/re/labels.txt>] [--check]

Patches (see docs/engine/debug-and-launch.md for what they do and their limits):

  debug-menu   win_030701 (0x30701) = "is a mono debug monitor attached?". The shipped build
               tests a static flag (0x1896ac, always 0) and then probes the MDA CRTC at ports
               0x3b4/0x3b5. The patch makes it return 1 (`mov al,1 / ret`), so the text-mode
               debug menu bar (lib\\win.cpp, 'lists_02b9e4') and the away-team "Debug" menu are
               built. The menu itself is drawn into 0xB0000 (monochrome text page), so it is
               only *visible* on a real MDA/Hercules second monitor. Untested at run time.

  start-beam   (--slot=N, default 1; --scene = resume the saved scene instead of the transporter) Starts the game by loading SAVEGAME.N and entering the transporter room.
               Write the save with `tools/afu_save.py beam`; the game's own logic then assembles the team and
               beams down. No debug menu or mouse is needed. Works on the unpatched binary.

  start-load   (--slot=N) Replaces the title-screen admin menu call in bridge_061d75 with load_savegame(N-1): the
               game starts directly in the scene saved in SAVEGAME.N (no mouse needed, no debug gate).

  sound-trace  Logs the name of every sample the game starts (voices, effects) into a 32-slot ring in RAM with a
               'VLOG' header; read it with `tools/re/dosbox_stage.py --trace`. Combine with any other patch.

  mono-ram     Every mono-text routine (VA 0x27f00-0x30a00: win/MonoPrint/debug menu) writes the
               text page at the fixed linear address 0xB0000. Under a VGA/VESA machine (DOSBox) that
               address belongs to the video adapter, so the menu is invisible and cannot be read back.
               This retargets those immediates (0xB0000..0xB0FA0) to 0xD0000 (upper-memory RAM), where
               the menu can be read with a debugger / memory read as 80x25 char+attr cells.

  hook-loadworld / hook-loadscreen
               Both mouse buttons then run "Load World" / "Load Screen" directly (they prompt for a
               number in the mono window and call loader_0a0c14 / screen_0a139a). Use with
               debug-menu,mono-ram so the prompt can be read and answered.

The input file is never modified. Run with -I (it parses a binary).
"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from le_loader import LE  # noqa: E402

PATCHES = {
    # name: (virtual address, expected original bytes, replacement bytes)
    "debug-menu": (0x30701, bytes.fromhex("5356575589e5"), bytes.fromhex("b001c3909090")),
    # The both-mouse-buttons trigger (sprite_027bff) calls the modal menu loop win_02c2ce. These retarget
    # that one call to a menu item's handler, so no mouse-driven menu is needed (keyboard prompt only).
    "hook-loadworld": (0x27d37, bytes.fromhex("e892450000"), bytes.fromhex("e82a890000")),   # FUN_00030666 "Which world?"
    "hook-loadscreen": (0x27d37, bytes.fromhex("e892450000"), bytes.fromhex("e86f890000")),  # FUN_000306ab "Which screen?"
}


def file_offset(le: LE, va: int) -> int:
    d, h = le.raw, le.h
    u = lambda o: struct.unpack_from("<I", d, h + o)[0]
    pgmap = h + u(0x48)
    datapages = u(0x80) + le.inner
    for o in le.objs:
        if o["base"] <= va < o["base"] + o["vsize"]:
            rel = va - o["base"]
            gp = o["pi"] + rel // le.pgsz
            e = d[pgmap + (gp - 1) * 4: pgmap + gp * 4]
            pn = (e[0] << 16) | (e[1] << 8) | e[2]
            return datapages + (pn - 1) * le.pgsz + rel % le.pgsz
    raise ValueError("address %#x is not in the image" % va)


def start_beam_patch(slot, scene=False):
    """shiploop_01319a (0x1328b): replace 'create SAVEGAME.0 if missing' by 'load SAVEGAME.<slot>, then start in the
    transporter room' (screen code 1 in local_34 = [ebp-0x24]). The transporter then reads the beam-down target from
    the save's mission fields, auto-assembles the team and, at difficulty Ensign, beams down by itself."""
    va = 0x1328b
    old = bytes.fromhex("b867080000" "50e815e9000083c40484c0750a6aff" "e8c1cfffff83c404")
    new = bytes([0x6a, slot - 1]) + b"\xe8" + struct.pack("<i", 0x10081 - (va + 2 + 5)) + bytes.fromhex("83c404") \
        + (bytes.fromhex("8945dc") if scene else bytes.fromhex("c745dc01000000"))  # scene: local_34 = load result
    new += b"\x90" * (len(old) - len(new))
    return va, old, new


def start_load_patch(slot):
    """bridge_061d75 (0x6200d): the call `adminmnu_01200d(1)` (the title-screen admin menu, whose result is what the
    bridge loop returns) becomes `crt_010081(slot-1)` = load SAVEGAME.<slot> exactly as the admin menu's LOAD does,
    but after the bridge world is initialised. The main loop then resumes the saved scene."""
    va = 0x6200d
    old = bytes([0x6a, 0x01, 0xe8]) + struct.pack("<i", 0x1200d - (va + 7))
    new = bytes([0x6a, slot - 1, 0xe8]) + struct.pack("<i", 0x10081 - (va + 7))
    return va, old, new


TRACE_CAVE, TRACE_LOG = 0xE8900, 0xE8A00   # free padding at the end of the code object's last page (0xe889a..0xe9000)


def sound_trace_edits(le):
    """[(va, bytes)] that log every sample name started or loaded by the sound code into a 32-slot ring at TRACE_LOG.
    Two hooks share the ring: sounds_022708 (0x22708, play-by-name: effects, ambience one-shots, crew-damage voices;
    name = 2nd argument) and sounds_021f54 (0x21f54, load-by-name: every speech bubble and conversation line loads its
    `.vac` here before sounds_022350 plays it; name = 1st argument).
    Ring header: 'VLOG' + u32 counter (+8 reserved), then 32 slots of 32 bytes (NUL-terminated name). Each hook runs at
    function entry, saves the registers it uses, copies the name argument, counts, then re-executes the 7 overwritten
    prologue bytes (push ebx/esi/edi/ebp; sub esp,N) and jumps back. Position-independent (call/pop), no relocation."""
    out = []
    for k, (f, name_disp, sub_imm) in enumerate(((0x22708, 0x1c, 0x04), (0x21f54, 0x18, 0x30))):
        cave = TRACE_CAVE + 0x80 * k
        code = bytearray()
        code += bytes.fromhex("50 51 52 56 57")            # push eax,ecx,edx,esi,edi
        code += bytes.fromhex("e8 00 00 00 00")            # call next
        nxt = cave + len(code)
        code += b"\x5f"                                    # pop edi  (edi = address of 'next')
        code += b"\x81\xc7" + struct.pack("<i", TRACE_LOG - nxt)   # add edi, LOG-next
        code += bytes([0x8b, 0x74, 0x24, name_disp])       # mov esi,[esp+name_disp]  (the name argument)
        code += bytes.fromhex("8b 57 04")                  # mov edx,[edi+4]      (counter)
        code += bytes.fromhex("89 d1 83 e1 1f c1 e1 05")   # mov ecx,edx; and ecx,31; shl ecx,5
        code += bytes.fromhex("8d 4c 0f 10")               # lea ecx,[edi+ecx+16]
        code += bytes.fromhex("b4 1f")                     # mov ah,31
        code += bytes.fromhex("8a 06 88 01 46 41 84 c0 74 04 fe cc 75 f2")   # copy loop
        code += bytes.fromhex("c6 01 00")                  # mov byte [ecx],0
        code += bytes.fromhex("ff 47 04")                  # inc dword [edi+4]
        code += bytes.fromhex("5f 5e 5a 59 58")            # pop edi,esi,edx,ecx,eax
        code += bytes.fromhex("53 56 57 55 83 ec") + bytes([sub_imm])   # original 7 bytes
        code += b"\xe9" + struct.pack("<i", (f + 7) - (cave + len(code) + 5))
        out.append((cave, bytes(code)))
        out.append((f, b"\xe9" + struct.pack("<i", cave - (f + 5)) + b"\x90\x90"))
    out.append((TRACE_LOG, b"VLOG" + b"\x00" * 12 + b"\x00" * 1024))
    return out


MONO_RANGE = (0x27f00, 0x30a00)
MONO_OLD, MONO_NEW = 0xB0000, 0xD0000


def mono_ram_edits(le):
    """[(file offset, old dword, new dword)] for every 0xB0000..0xB0FA0 immediate in the mono-text routines."""
    base = le.objs[0]["base"]
    edits = []
    for va in range(MONO_RANGE[0], MONO_RANGE[1] - 3):
        off = file_offset(le, va)
        if file_offset(le, va + 3) != off + 3:
            continue  # straddles a non-contiguous page
        v = struct.unpack_from("<I", le.raw, off)[0]
        if MONO_OLD <= v <= MONO_OLD + 0xFA0:
            edits.append((va, off, v, v - MONO_OLD + MONO_NEW))
    return edits


def main(argv):
    args = [a for a in argv if not a.startswith("--")]
    def _hookva(n):
        return int(n[7:], 16) if n.startswith("hook-0x") else None
    if len(args) != 3 or not all(n in PATCHES or n in ("mono-ram", "start-beam", "start-load", "sound-trace") or _hookva(n)
                                 for n in args[2].split(",")):
        print(__doc__)
        return 2
    src, dst, names = args
    le = LE(src)
    out = bytearray(le.raw)
    slot = 1
    for a in argv:
        if a.startswith("--slot="):
            slot = int(a.split("=")[1])
    for name in names.split(","):
        if name == "start-beam":
            va, old, new = start_beam_patch(slot, "--scene" in argv)
            off = file_offset(le, va)
            if le.raw[off:off + len(old)] != old:
                print("refusing: bytes at %#x are %s" % (va, le.raw[off:off + len(old)].hex()))
                return 1
            print("start-beam: VA %#x load SAVEGAME.%d then start in the transporter" % (va, slot))
            out[off:off + len(new)] = new
            continue
        if _hookva(name):  # hook-0x<VA>: both mouse buttons call any debug-menu handler directly
            tgt = _hookva(name)
            off = file_offset(le, 0x27d37)
            if le.raw[off:off + 5] != bytes.fromhex("e892450000"):
                print("refusing: hook site already patched or different")
                return 1
            out[off:off + 5] = b"\xe8" + struct.pack("<i", tgt - (0x27d37 + 5))
            print("hook: both mouse buttons now call VA %#x" % tgt)
            continue
        if name == "sound-trace":
            edits = sound_trace_edits(le)
            for fva, tail in ((0x22708, "04"), (0x21f54, "30")):
                if le.raw[file_offset(le, fva):file_offset(le, fva) + 7] != bytes.fromhex("53565755 83ec" + tail):
                    print("refusing: prologue at %#x differs" % fva)
                    return 1
            page0 = file_offset(le, 0xE8800)   # the cave is in the same (last) page as 0xE8800
            if any(b != 0 for b in le.raw[page0 + 0x9a:page0 + 0x9a + 0x766]):
                print("refusing: padding at 0xe889a is not empty")
                return 1
            for va, data in edits:
                o = file_offset(le, va) if va in (0x22708, 0x21f54) else page0 + (va - 0xE8800)
                out[o:o + len(data)] = data
            print("sound-trace: hooks at 0x22708 and 0x21f54 -> caves %#x/%#x, log ring at %#x (VLOG magic)" % (TRACE_CAVE, TRACE_CAVE + 0x80, TRACE_LOG))
            continue
        if name == "start-load":
            va, old, new = start_load_patch(slot)
            off = file_offset(le, va)
            if le.raw[off:off + len(old)] != old:
                print("refusing: bytes at %#x are %s" % (va, le.raw[off:off + len(old)].hex()))
                return 1
            out[file_offset(le, 0x61feb):file_offset(le, 0x61feb) + 2] = b"\x90\x90" if le.raw[file_offset(le, 0x61feb):file_offset(le, 0x61feb) + 2] == b"\x74\x3a" else b"??"  # skip the savegame.idx existence test
            print("start-load: VA %#x load SAVEGAME.%d from inside the bridge loop" % (va, slot))
            out[off:off + len(new)] = new
            continue
        if name == "mono-ram":
            edits = mono_ram_edits(le)
            for va, off, old, new in edits:
                out[off:off + 4] = struct.pack("<I", new)
            print("mono-ram: %d immediates %#x -> %#x" % (len(edits), MONO_OLD, MONO_NEW))
            continue
        va, old, new = PATCHES[name]
        off = file_offset(le, va)
        cur = le.raw[off:off + len(old)]
        if cur != old:
            print("refusing: bytes at %#x (file %#x) are %s, expected %s" % (va, off, cur.hex(), old.hex()))
            return 1
        print("%s: VA %#x = file offset %#x  %s -> %s" % (name, va, off, old.hex(), new.hex()))
        out[off:off + len(new)] = new
    if "--check" in argv:
        return 0
    Path(dst).write_bytes(out)
    print("wrote", dst)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
