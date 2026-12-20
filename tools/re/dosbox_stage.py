"""Which game files does the original (running in dosbox-automation) have open right now?

    python -I tools/re/dosbox_stage.py [--watch SECONDS] [--interval 0.5] [--state]

--state also prints the VM state block (the 0xec-byte "WorldObj" allocation `DAT_002115b8`, see find_state()):
screen, world, beam-down target, lists. Needed because DOS4GW pages the data object non-contiguously, so a global's
address cannot be turned into a physical one; the block is found by its field pattern instead (cached per run).

The original builds the full path (`D:\\title.fvf`) of whatever it is streaming in heap RAM, which the
emulator's memory API can read. Polling those strings tells you where the original's execution is up to: the movie being played
(*.FVF), the voice line being streamed (*.VAC), the screen/sprite resources (*.SPR/*.IMG/*.SCR),
the script data (*.BST) and so on. Prints a line each time the set changes, with a timestamp.
docs/engine/debug-and-launch.md §7 maps the names to boot stages.
"""
import argparse
import re
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from dosbox_mono import read  # noqa: E402

EXT = (b"FVF", b"VAC", b"SPR", b"IMG", b"SCR", b"MAC", b"RAC", b"BST", b"MRG", b"DAT", b"FON", b"SPT", b"OVL",
       b"AST", b"DB ", b"3DV", b"3DR", b"MTL", b"BIN", b"PIC", b"LOG", b"IDX", b"ZIP")
PAT = re.compile(rb"([A-Z0-9_\$\-]{1,8}) {0,7}(" + b"|".join(re.escape(e) for e in EXT) + rb")")


PATH_RE = re.compile(rb"[A-Za-z]:\\[A-Za-z0-9_\\\.\-]{3,40}\.(?:FVF|fvf|VAC|vac|SPR|spr|IMG|img|SCR|scr|BST|bst|MAC|mac|RAC|rac)")


def open_files(start=0x400000, end=0x800000):
    """Paths the game has built to open recently ('D:\\title.fvf', ...) that are still in the heap (0x400000-0x800000).
    The FVF player keeps the movie path inside its 0x298-byte state struct while the movie plays (verified:
    'D:\\title.fvf' at physical 0x668f94 during the title movie); the DOS System File Table is useless here because the
    movies are not held open."""
    found = set()
    for off in range(start, end, 0x10000):
        for m in PATH_RE.finditer(read(off, 0x10000)):
            found.add(m.group(0).decode("ascii", "replace"))
    return found


STATE_FIELDS = {  # offset: name   [dec object_0aaa9c 0xaaa9c, result_0a49bb, shiploop_01319a]
    0x04: "team_lead", 0x08: "selected_member", 0x18: "phaser", 0x1c: "field_1c", 0x20: "screen",
    0x24: "world", 0x28: "entrance", 0x2c: "field_2c", 0x30: "beam_screen", 0x34: "beam_world", 0x38: "beam_entrance",
}
STATE_LISTS = {0x74: "list_74", 0x78: "list_78", 0x7c: "inventory/stunned", 0x80: "list_80", 0x88: "action_squares",
               0xa8: "timed_objects", 0xd4: "regions", 0xd8: "region_types"}
_state_addr = None


SND_RE = re.compile(rb"[0-9A-Za-z_]{3,12}\.(?:vac|rac|mac)\x00")


def sounds(start=0x400000, end=0x800000):
    """Sound file names found in RAM *outside* the static name table (the table's entries sit at 32-byte stride,
    address % 32 == 24, in two copies). `sounds_022708` copies the file name into the 0x88+ byte sample block it
    allocates (+0x78), so a name here means a voice/effect sample was loaded for playing; blocks are not cleared when
    freed, so recent lines linger. Returns {name: [addresses]}."""
    out = {}
    for off in range(start, end, 0x10000):
        for m in SND_RE.finditer(read(off, 0x10000)):
            a = off + m.start()
            if a % 32 == 24:
                continue
            out.setdefault(m.group(0)[:-1].decode(), []).append(a)
    return out


_trace_addrs = None


def trace_log():
    """Entries of the `sound-trace` ring (patch_ovl.py sound-trace): (counter, [names oldest..newest]) or None.
    The ring (header 'VLOG', u32 counter, 32 slots of 32 bytes) is located by its magic once per run."""
    import struct
    global _trace_addrs
    if not _trace_addrs:
        _trace_addrs = []
        for off in range(0x100000, 0x1000000, 0x10000):
            buf = read(off, 0x10000)
            i = buf.find(b"VLOG")
            while i != -1:
                if i % 16 == 0 and buf[i + 8:i + 16] == b"\0" * 8:   # 'VLOG', counter (any), 8 reserved zero bytes
                    _trace_addrs.append(off + i)
                i = buf.find(b"VLOG", i + 1)
            # (a match may straddle a chunk end; the header never does in practice: it is 16-byte aligned)
    best = None
    for a in _trace_addrs:
        b = read(a, 16 + 1024)
        n = struct.unpack_from("<I", b, 4)[0]
        if best is None or n > best[0]:
            best = (n, b)
    if best is None:
        return None
    n, b = best
    names = []
    for k in range(max(0, n - 32), n):
        slot = b[16 + (k % 32) * 32: 16 + (k % 32) * 32 + 32]
        names.append(slot.split(b"\0")[0].decode("ascii", "replace"))
    return n, names


def find_state():
    """Physical address of the VM state block (0xec bytes), or None. Pattern: +0x14/+0x18 = 0, +0x1c = -1,
    +0x40, +0x48..+0x54 = -1 (their power-on values; stay -1 until a conversation/flag changes them)."""
    global _state_addr
    import struct
    if _state_addr:
        b = read(_state_addr, 0xec)
        if b[0xc0:0xd0] == b"\xff" * 16:
            return _state_addr
        _state_addr = None
    # +0x3c..0x5f of the block as object_0aaa9c initialises it: ffff0000 ffffffff ff000000 (ffffffff)x5 ffffff00,
    # followed at +0xc0 by four -1 words; the heap guard "BRDG" follows the block at +0xe8 (debug heap).
    pat = re.compile(rb"\xff\xff\x00\x00\xff\xff\xff\xff\xff\x00\x00\x00(?:\xff\xff\xff\xff){5}\xff\xff\xff\x00", re.S)
    for off in range(0x100000, 0x1000000, 0x10000):
        buf = read(off, 0x10000)
        for m in pat.finditer(buf):
            a = off + m.start() - 0x3c
            if a % 4:
                continue
            blk = read(a, 0xec)
            if blk[0xc0:0xd0] == b"\xff" * 16:
                _state_addr = a
                return a
    return None


def state():
    import struct
    a = find_state()
    if a is None:
        return None
    b = read(a, 0xec)
    d = {name: struct.unpack_from("<i", b, off)[0] for off, name in STATE_FIELDS.items()}
    for off, name in STATE_LISTS.items():
        d[name] = "0x%x" % struct.unpack_from("<I", b, off)[0]
    d["_addr"] = "phys 0x%x" % a
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--watch", type=float, default=0, help="keep polling for this many seconds")
    ap.add_argument("--interval", type=float, default=0.5)
    ap.add_argument("--state", action="store_true", help="also report the VM state block")
    ap.add_argument("--trace", action="store_true", help="report new names from the sound-trace ring (patched OVL)")
    ap.add_argument("--sounds", action="store_true", help="also report sound/voice names loaded for playing")
    a = ap.parse_args()
    t0 = time.time()
    prev = None
    prev_counts = None
    last_n = 0
    while True:
        cur = open_files()
        st = state() if a.state else None
        snd = None
        if a.sounds:
            counts = {k: len(v) for k, v in sounds().items()}
            snd = {k: (counts.get(k, 0) - prev_counts.get(k, 0)) for k in set(counts) | set(prev_counts)
                   if counts.get(k, 0) != prev_counts.get(k, 0)} if prev_counts is not None else {}
            prev_counts = counts
        if a.trace:
            tr = trace_log()
            if tr and tr[0] != last_n:
                new = tr[1][-(tr[0] - last_n):] if last_n else tr[1]
                print("%6.1fs  sound #%d: %s" % (time.time() - t0, tr[0], new), flush=True)
                last_n = tr[0]
        sig = (cur, repr(st), repr(sorted(snd.items())) if snd else "")
        if sig != prev:
            print("%6.1fs  +%s  -%s" % (time.time() - t0, sorted(cur - (prev[0] if prev else set())),
                                       sorted((prev[0] if prev else set()) - cur)), flush=True)
            if st:
                print("        state:", {k: v for k, v in st.items() if k in STATE_FIELDS.values() or k == "_addr"})
            if snd:
                print("        sound blocks +/-:", dict(sorted(snd.items())))
            prev = sig
        if time.time() - t0 >= a.watch:
            break
        time.sleep(a.interval)


if __name__ == "__main__":
    main()
