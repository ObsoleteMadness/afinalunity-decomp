"""Recover the true extent of every function of STTNG.OVL, and the functions Ghidra's export misses.

build/dos/funcs.tsv (Ghidra) gives some functions only their first block: `load_savegame` 0x10081 is 6 bytes followed by 478 unlisted
bytes, `main_loop` 0x1319a stops 513 bytes early, `tactics_tactic_engage` ends inside an instruction.  92 game functions (96 KB) end
without a ret/jmp, and 33 KB of code below the runtime library belong to no function.  Every metric (verify_trek, match_report,
semantic_check) compares against that list, so a short extent hides code and a missing function is not counted at all.

Method [asm]: recursive descent with capstone from every entry point (funcs.tsv starts, E8 call targets, relocated code addresses):
follow jcc/jmp/loop inside the function, read `jmp [reg*4 + table]` tables through their LE fixups, stop at ret/iret and at other
functions' entries (a jmp there is a tail call).  A function's extent runs from its entry to the end of the furthest instruction or
table reached (Watcom emits each function contiguously).  Calls to targets that are not yet entries become new functions.

  python tools/src/func_extents.py [--write]      report; --write rewrites build/dos/funcs.tsv (the Ghidra list is kept as
                                                   funcs_ghidra.tsv) and appends new functions to build/dos/func_modules.tsv
                                                   (module of the preceding function).  Run after every Ghidra export."""
import argparse, bisect, hashlib, pathlib, shutil, sys
R = pathlib.Path(__file__).resolve().parents[2]
sys.path[:0] = [str(R / "tools"), str(R / "tools/re")]
import capstone, le_loader

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); MD.detail = True
CODE_LO, CODE_HI = 0x10000, 0xf0000
STOP = {"ret", "retf", "iret", "iretd", "hlt"}
PROLOGUE = bytes.fromhex("5356575589e5")   # push ebx; push esi; push edi; push ebp; mov ebp,esp (Watcom -d2 functions)

def decode(le, a):
    b = le.read(a, 16)
    return next(MD.disasm(b, a, 1), None)

def pointer_table(le, t):
    """Three relocations 4 bytes apart starting in the first 8 bytes: a table of addresses (no instruction holds three).  [data] 0x508d0 is
    one (pairs of dwords and pointers to 0x2102f0.. / 0x50af0..), which Ghidra made a 4-byte function."""
    return any(a in le.fix and a + 4 in le.fix and a + 8 in le.fix for a in range(t, t + 8))

def plausible_entry(le, t):
    """A function starts here: not a shared epilogue (`pop ebx; ret`), not data kept in the code (`00 00`)."""
    i = decode(le, t)
    if i is None or le.read(t, 2) == b"\0\0":
        return False
    if t in le.fix and t + 4 in le.fix:
        return False                                     # a jump table (relocated case addresses), not code
    if pointer_table(le, t):
        return False
    return i.mnemonic not in ("pop", "ret", "leave", "iretd", "retf") and not (i.mnemonic == "mov" and i.op_str.startswith("eax, ebp"))

# Functions whose last `ret` is the one-byte empty function after them (a lock marker, `void fvf_lock_start() {}`): the compiler falls
# through into it, so the extent ends before the ret [asm 0x17466, 0x17999].
SHARED_RET = {0x1737c: 236, 0x17918: 132}

def explore(le, entry, entries, fixes):
    """-> (end, call targets, code refs) of the function at entry."""
    seen, work, end = set(), [entry], entry
    calls, refs = set(), set()
    while work:
        a = work.pop()
        while CODE_LO <= a < CODE_HI and a not in seen:
            if a != entry and a in entries:
                break                                    # fell or jumped into the next function: a tail call / shared epilogue
            i = decode(le, a)
            if i is None:
                break
            seen.add(a)
            end = max(end, a + i.size)
            mn = i.mnemonic
            for p in range(a, a + i.size):
                t = fixes.get(p)
                if t is not None and CODE_LO <= t < CODE_HI and mn not in ("jmp",):
                    refs.add(t)                          # `push offset f`, `mov eax, offset f`: a function pointer
            if mn in STOP:
                break
            if mn == "call":
                if i.operands and i.operands[0].type == capstone.x86.X86_OP_IMM:
                    calls.add(i.operands[0].imm)
                a += i.size; continue
            if mn == "jmp" or mn.startswith("j") or mn.startswith("loop") or mn == "jecxz":
                op = i.operands[0] if i.operands else None
                if op is not None and op.type == capstone.x86.X86_OP_IMM:
                    t = op.imm
                    if mn == "jmp":
                        if t in entries and t != entry:
                            break                        # tail call
                        a = t; continue
                    work.append(t)
                    a += i.size; continue
                if mn == "jmp" and op is not None and op.type == capstone.x86.X86_OP_MEM:
                    tb = op.mem.disp & 0xffffffff
                    if op.mem.index and CODE_LO <= tb < CODE_HI:   # jump table in the code: entries are relocated code addresses
                        k = tb
                        while k in fixes and entry - 0x1000 <= fixes[k] < entry + 0x10000:   # a default case can sit before the entry
                            work.append(fixes[k]); k += 4
                        end = max(end, k)
                    break
                break
            a += i.size
    return end, calls, refs

def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--verbose", action="store_true", help="list every new game function with its first instructions")
    args = ap.parse_args()
    le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL"))
    fixes = dict(le.fix)
    stamp = R / "build/dos/funcs_extents.sha"
    def sha(p):
        return hashlib.sha1(p.read_bytes()).hexdigest() if p.exists() else ""
    cur = R / "build/dos/funcs.tsv"
    if stamp.exists() and stamp.read_text().split()[0] != sha(cur):
        # funcs.tsv is not the file this tool wrote: a fresh Ghidra export, which becomes the new baseline
        shutil.copy(cur, R / "build/dos/funcs_ghidra.tsv")
        shutil.copy(R / "build/dos/func_modules.tsv", R / "build/dos/func_modules_ghidra.tsv")
        print("new Ghidra export: baseline lists refreshed")
    src = R / "build/dos/funcs_ghidra.tsv"
    if not src.exists():
        src = cur
    rows = [l.split("\t") for l in src.read_text().splitlines() if l.strip()]
    ghidra = {int(r[0], 16): (int(r[1]), r[2]) for r in rows}
    tables = {e for e in ghidra if (e in fixes and e + 4 in fixes and CODE_LO <= fixes[e] < CODE_HI) or pointer_table(le, e)}
    entries = set(ghidra) - tables                       # Ghidra made a few jump tables into "functions" (FUN_00015120 is 59 case addresses)
    new = set()
    ext = {}
    # iterate: new call targets become entries, which can shorten others (stop points) and find more targets
    for rnd in range(12):
        found = set()
        ext = {}
        for e in sorted(entries):
            end, calls, refs = explore(le, e, entries, fixes)
            ext[e] = end
            for t in calls | refs:
                if CODE_LO <= t < CODE_HI and t not in entries:
                    i = decode(le, t)
                    if i is not None:
                        found.add(t)
        # relocated code addresses anywhere in the image (vtables and callback tables in the data object) that no function covers
        spans = sorted((e, ext[e]) for e in entries)
        sk = [a for a, _ in spans]
        for src_, t in fixes.items():
            if CODE_LO <= t < CODE_HI and t not in entries:
                k = bisect.bisect_right(sk, t) - 1
                if k < 0 or t >= spans[k][1]:
                    found.add(t)
        # unreferenced code in the gaps (Watcom links whole modules: a function nothing calls is still in the image):
        # after alignment padding, a run that decodes cleanly to a ret is a function
        for k, (e, x) in enumerate(spans):
            nxt = spans[k + 1][0] if k + 1 < len(spans) else None
            if nxt is None or nxt >= 0xb0a00 or nxt - x < 8:
                continue
            g = x
            while g < nxt and le.read(g, 1) in (b"\x00", b"\x90", b"\xcc"):
                g += 1
            # Watcom's alignment filler is one no-op instruction up to the next 4-byte boundary: `mov eax,eax` (8b c0) or
            # `lea eax,[eax+0]` (8d 40 00) [asm 0x15951: the function starts at 0x15954]
            for f in (b"\x8d\x40\x00", b"\x8b\xc0"):
                if (g + len(f)) % 4 == 0 and le.read(g, len(f)) == f:
                    g += len(f)
                    break
            if nxt - g < 8:
                continue
            ok, a, n = False, g, 0
            for i in MD.disasm(le.read(g, nxt - g), g):
                n += 1
                if i.mnemonic in STOP:
                    ok = n >= 3; break
                a = i.address + i.size
            if ok:
                found.add(g)
            # a gap that starts with data (an address table in the code, 0x508d0): the debug build's full prologue
            # `push ebx; push esi; push edi; push ebp; mov ebp,esp` marks the functions after it
            gap = le.read(x, nxt - x)
            p = gap.find(PROLOGUE)
            while p >= 0:
                found.add(x + p)
                p = gap.find(PROLOGUE, p + 1)
        found -= entries
        found = {t for t in found if plausible_entry(le, t)}
        # a target inside a function Ghidra listed is a label of that function (0x42d34 is inside FUN_00042d20), not an entry
        gs = sorted(ghidra)
        def inside_ghidra(t):
            k = bisect.bisect_right(gs, t) - 1
            return k >= 0 and gs[k] < t < gs[k] + ghidra[gs[k]][0] and gs[k] not in tables
        found = {t for t in found if not inside_ghidra(t)}
        if not found:
            break
        entries |= found; new |= found
    ext = {e: explore(le, e, entries, fixes)[0] for e in entries}     # final extents with every entry known
    starts = sorted(entries)
    if tables:
        print("jump tables Ghidra listed as functions (dropped): %s" % " ".join("%x" % t for t in sorted(tables)))
    out = {}
    for k, e in enumerate(starts):
        nxt = starts[k + 1] if k + 1 < len(starts) else None
        end = ext[e]
        if nxt is not None and end > nxt:
            end = nxt                                    # never overlap the next entry
        size = end - e
        if nxt is not None and nxt < 0xb0a00 and end < nxt:
            g = end
            while g < nxt and le.read(g, 1) in (b"\x00", b"\x90", b"\xcc"):
                g += 1
            if g < nxt and not plausible_entry(le, g):
                size = nxt - e                           # a shared epilogue / tail block reached only by a computed jump
        if e in ghidra and size < ghidra[e][0]:
            size = ghidra[e][0] if nxt is None or e + ghidra[e][0] <= nxt else nxt - e
        size = SHARED_RET.get(e, size)
        out[e] = (size, ghidra[e][1] if e in ghidra else "FUN_%08x" % e)
    grown = [(e, ghidra[e][0], out[e][0]) for e in ghidra if e in out and out[e][0] > ghidra[e][0]]
    gb = sum(n - o for _, o, n in grown)
    game = {int(l.split("\t")[0], 16) for l in (R / "build/dos/func_modules.tsv").read_text().splitlines() if l.strip()}
    newgame = sorted(e for e in new if e < 0xb0a00)
    print("functions: %d listed, %d new (%d below the runtime library, %d bytes)" % (len(ghidra), len(new), len(newgame), sum(out[e][0] for e in newgame)))
    print("extents grown: %d functions, +%d bytes (%d game functions, +%d bytes)" % (
        len(grown), gb, sum(1 for e, _, _ in grown if e in game), sum(n - o for e, o, n in grown if e in game)))
    for e, o, n in sorted(grown, key=lambda x: x[1] - x[2])[:12]:
        print("  %x %-30s %5d -> %5d" % (e, ghidra[e][1][:30], o, n))
    for e in (newgame if args.verbose else newgame[:12]):
        head = " ; ".join(i.mnemonic + " " + i.op_str for i in list(MD.disasm(le.read(e, min(out[e][0], 24)), e))[:3])
        print("  new %x %5d  %s" % (e, out[e][0], head))
    if args.write:
        if not (R / "build/dos/funcs_ghidra.tsv").exists():
            shutil.copy(R / "build/dos/funcs.tsv", R / "build/dos/funcs_ghidra.tsv")
        (R / "build/dos/funcs.tsv").write_text("".join("%x\t%d\t%s\n" % (e, out[e][0], out[e][1]) for e in starts), "utf-8", newline="\n")
        fm = R / "build/dos/func_modules.tsv"
        if not (R / "build/dos/func_modules_ghidra.tsv").exists():
            shutil.copy(fm, R / "build/dos/func_modules_ghidra.tsv")
        mrows = [l.split("\t") for l in (R / "build/dos/func_modules_ghidra.tsv").read_text().splitlines() if l.strip()]
        mod = {int(r[0], 16): r for r in mrows}
        keys = sorted(mod)
        for e in newgame:
            k = bisect.bisect_left(keys, e) - 1
            if k >= 0:
                m = mod[keys[k]][1]
                mod[e] = ["%x" % e, m, "%s_%x" % (m, e), "extent"]
        for e in tables:
            mod.pop(e, None)                             # address tables Ghidra listed as functions are not code
        fm.write_text("".join("\t".join(mod[e]) + "\n" for e in sorted(mod)), "utf-8", newline="\n")
        stamp.write_text(sha(cur) + "  funcs.tsv as written by tools/src/func_extents.py\n")
        print("wrote build/dos/funcs.tsv and func_modules.tsv")

if __name__ == "__main__":
    main()
