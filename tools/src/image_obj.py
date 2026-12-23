"""Write the parts of STTNG.OVL that trek/ does not yet provide as a linkable OMF object (build/dos_link/orig_image.obj).

The DOS build of trek/ links the hand-merged and drafted game code with this object, which supplies, straight from the original image:
  * ORIGDATA: the whole data object (0xf0000, 0x1821b0 bytes) with its initial values: every global the trek/ code references is
    published at its original address, under each C++-mangled name the compiled objects ask for;
  * ORIGLIB (+ ORIGL<va> pieces): the library region of the code object (0xb0acc-0xe889a: Watcom runtime, PM/Lite, HMI SOS, UVBELib, FVF codec, 3D renderer) minus the library code trek/ supplies (fvfcodec.asm),
    so the runtime state (heap, FILE table, x87 emulator, DOS/4GW glue) is the original's own;
  * one ORIGFn segment per game function that trek/ does not have yet.
Every LE fixup and every rel32 branch that leaves its range becomes an OMF fixup: to a segment of this object, or to the trek/ symbol
defined for the target address.  Unresolvable targets are reported (they need a name in trek/ first).

Evidence tag: [asm] (bytes and fixups copied from the original).
    python tools/src/image_obj.py            (run tools/src/link_trek.py first: it reads the compiled objects in build/dos_link)"""
import bisect
import collections
import os
import pathlib
import pickle
import re
import struct
import sys

R = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(R / "tools/re")); sys.path.insert(0, str(R / "build/re"))
import le_loader
from omfsyms import syms, base, args_empty
import capstone

OUT = R / "build/dos_link"
LIB_LO, LIB_HI = 0xB0ACC, 0xE889A
CODE_BASE, DATA_BASE = 0x10000, 0xF0000
# Ranges always taken from the original (a function Ghidra split, whose pieces share one stack frame); none now.
FORCED_RANGES = []


# ---------------------------------------------------------------- OMF writer
class Omf:
    def __init__(self, name):
        self.recs = []; self.lnames = []; self.exts = {}; self.ext_list = []
        self.rec(0x80, self.s(name))

    @staticmethod
    def s(x):
        x = x.encode("latin1"); assert len(x) < 256, x
        return bytes([len(x)]) + x

    @staticmethod
    def idx(i):
        return bytes([i]) if i < 0x80 else bytes([0x80 | (i >> 8), i & 0xFF])

    def rec(self, t, body):
        body = bytes(body); ln = len(body) + 1
        r = bytes([t]) + struct.pack("<H", ln) + body
        r += bytes([(-sum(r)) & 0xFF])
        self.recs.append(r)

    def lname(self, n):
        self.lnames.append(n); self.rec(0x96, self.s(n)); return len(self.lnames)

    def ext(self, n):
        if n not in self.exts:
            self.ext_list.append(n); self.exts[n] = len(self.ext_list)
            self.rec(0x8C, self.s(n) + b"\0")
        return self.exts[n]

    def bytes(self):
        return b"".join(self.recs)


# placeholder classes that stand for a constructor whose class is not declared in that file: the constructor's address
PLACEHOLDER_CTORS = {"NEW_game_window": 0x1ae45, "NEW_newwins_button": 0x1c959, "NEW_mrg_file": 0x21aa9, "NEW_sprite": 0x23ce6,
                     "NEW_astro_course": 0x5223d, "newwins_window_init": 0x1ae45, "astro_box_ctor": 0x51f64,
                     "astro_coord_pair_ctor": 0x51ad4, "encountr_globe_params_init": 0x588b0, "warp_state_init": 0x638dd}

def main():
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--orig", default="", help="comma-separated trek/ function names to take from the original instead (bisecting a "
                    "runtime fault): their bytes are supplied here and published under the trek/ names; link this object first")
    ap.add_argument("--orig-from", default="", help="file with one entry per line: a trek/ function name, or file:<glob> for every "
                    "function a trek/ source matching the glob defines (e.g. file:*_near*.cpp)")
    args = ap.parse_args()
    orig_names = [n for n in args.orig.split(",") if n]
    orig_globs = []
    if args.orig_from:
        for l in open(args.orig_from).read().split():
            (orig_globs if l.startswith("file:") else orig_names).append(l[5:] if l.startswith("file:") else l)
    # trek/ORIG_KEEP.txt: functions that must still come from the original image for the game to boot (found with
    # tools/src/dos_bisect.py); one trek/ function name or file:<glob> per line, `#` comments.  AFU_NO_KEEP=1 ignores it (bisecting).
    keep = R / "trek/ORIG_KEEP.txt"
    if keep.exists() and not os.environ.get("AFU_NO_KEEP"):
        for l in keep.read_text("utf-8").splitlines():
            l = l.split("#")[0].strip()
            if l:
                (orig_globs if l.startswith("file:") else orig_names).append(l[5:] if l.startswith("file:") else l)
    le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL"))
    code = le.objs[0]; data = le.objs[1]
    cbuf = code["buf"]; dbuf = data["buf"]
    rd = lambda a: struct.unpack_from("<I", cbuf if a < DATA_BASE else dbuf, a - (CODE_BASE if a < DATA_BASE else DATA_BASE))[0]

    # ---- trek/ symbols
    defs = collections.defaultdict(set); refs = collections.defaultdict(set)
    for o in OUT.glob("*.obj"):
        if o.name == "orig_image.obj":
            continue
        p, e = syms(o)
        for x in p: defs[x].add(o.stem)
        for x in e: refs[x].add(o.stem)
    bydef = collections.defaultdict(set)
    for x in defs: bydef[base(x)].add(x)
    und = [x for x in refs if x not in defs]
    # A DAT_/PTR_ name defined in trek/ is a second copy of an original variable: the original image's own code and tables (the INI
    # table at 0x102bfc, the runtime) keep writing the original one and trek/ never sees it.  shiploop.cpp's DAT_00102ac4 silenced the
    # movies and voices this way.
    shadow = sorted(x for x in defs if re.search(r"(?:^|\?)(?:DAT|PTR|PTR_DAT)_[0-9a-f]{8}(?:$|\$)", x))
    if shadow:
        sys.exit("trek/ defines its own copy of an original variable (declare it extern): " + ", ".join("%s in %s" % (x, "/".join(sorted(defs[x]))) for x in shadow))

    # ---- name -> VA
    va_of = {}
    def setname(n, v):
        va_of.setdefault(n, v)
    indexes = {}
    for f in ("trek/MERGED.tsv", "trek/EXACT.tsv", "trek/NEAR.tsv"):
        path = R / f
        if f != "trek/MERGED.tsv" and not path.exists():
            continue
        indexes[f] = [line.split("\t") for line in path.read_text("utf-8").splitlines()[1:] if line.strip()]
    for rows in indexes.values():
        for va, name, *_ in rows:
            setname(name, int(va, 16))
    for l in (R / "src/labels.tsv").read_text().splitlines()[1:]:          # names of the earlier src/ tree (dos_va, mac_va, name, file)
        p = l.split("\t")
        if len(p) > 2 and p[0]: setname(p[2], int(p[0], 16))
    # [asm] adminmnu_title (0x11e..): `new (file, line) T` calls 0x279a8 util_alloc_zeroed and delete calls 0x279d0 util_free, so
    # the original's global operator new(size_t, const char *, int) and operator delete are those two functions.
    setname("operator new", 0x279A8); setname("operator new[]", 0x279E0)
    for n in ("operator delete", "operator delete[]"): setname(n, 0x279D0)
    for l in (R / "tools/src/globals.txt").read_text().splitlines():
        if l.strip() and not l.startswith("#"):
            p = l.split(); setname(p[1], int(p[0], 16))
    for l in (R / "build/dos/globals_ghidra.tsv").read_text().splitlines():
        p = l.split("\t")
        try: setname(p[1], int(p[0], 16))
        except (IndexError, ValueError): pass
    for l in (R / "tools/re/labels.txt").read_text("utf-8", "replace").splitlines():
        m = re.match(r"([0-9a-fA-F]+)\s+(\S+)", l)
        if m: setname(m.group(2), int(m.group(1), 16))
    for l in (R / "build/dos/funcs.tsv").read_text().splitlines():
        p = l.split("\t"); setname(p[2], int(p[0], 16))
    # header comments: `extern T name; /**< [DOS ]0xADDR`
    for p in list((R / "trek").rglob("*.h")) + list((R / "trek").rglob("*.cpp")) + list((R / "trek").rglob("*.c")):
        for m in re.finditer(r"extern\s[^;\n]*?\b(\w+)\s*(?:\[[^\]\n]*\])*\s*;\s*/\*\*?<?\s*(?:DOS\s+)?0x([0-9a-fA-F]{5,6})\b",
                             p.read_text("utf-8", "replace")):
            setname(m.group(1), int(m.group(2), 16))
    # prototypes: `T name(args);  /**< [DOS ]0xADDR`
    for p in list((R / "trek").rglob("*.h")) + list((R / "trek").rglob("*.cpp")) + list((R / "trek").rglob("*.c")):
        t = p.read_text("utf-8", "replace")
        for m in re.finditer(r"(?<![\w~])(~?\w+)\s*\(([^;{}]*)\)\s*;[ \t]*/\*\*?<?\s*(?:DOS\s+)?0x([0-9a-fA-F]{5,6})\b", t):
            setname(m.group(1) + ("()" if not m.group(2).strip() or m.group(2).strip() == "void" else ""), int(m.group(3), 16))
        # `/** ... (DOS 0xADDR). */` just before an extern
        for m in re.finditer(r"/\*\*[^*]*?\bDOS 0x([0-9a-fA-F]{5,6})\b[^*]*\*/\s*extern[^;(]*?\b(\w+)\s*(?:\[[^\]\n]*\])*\s*;", t):
            setname(m.group(2), int(m.group(1), 16))
        # `/** DOS 0xADDR ... */` just before a declaration
        for m in re.finditer(r"/\*\*\s*DOS\s+0x([0-9a-fA-F]{5,6})\b[^*]*\*/\s*(~?\w+)\s*\(([^;{}]*)\)\s*;", t):
            setname(m.group(2) + ("()" if not m.group(3).strip() else ""), int(m.group(1), 16))
    # The Watcom runtime, identified by tools/src/libmatch.py. A verified C public
    # takes precedence over a decompiler label with the same name in game code.
    runtime_matches = collections.defaultdict(set)
    lm = [l.split("\t") for l in (R / "build/re/libmatch_all.tsv").read_text().splitlines()[1:]]
    for want in ("1", "0"):
        for va, size, lib, mod, seg, uniq, pubs in lm:
            if uniq == want and pubs and int(size) >= 8 and int(va, 16) >= LIB_LO:
                for pb in pubs.split():
                    n, _, off = pb.rpartition("@")
                    address = int(va, 16) + int(off, 16)
                    setname(n, address)
                    if uniq == "1":
                        runtime_matches[n].add(address)
    runtime_publics = {name: next(iter(addresses)) for name, addresses in runtime_matches.items()
                       if len(addresses) == 1}
    # the runtime's externals (data such as __iob, __8087): the address the original's fixup gives at a matched module's site
    best = {}
    for l in (R / "build/re/libmatch_all_externs.tsv").read_text().splitlines()[1:]:
        n, va, v = l.split("\t")
        if int(v) > best.get(n, (0, 0))[0]: best[n] = (int(v), int(va, 16))
    for n, (v, va) in best.items(): setname(n, va)

    def name_va(b, mangled=""):
        b0 = b.split("::")[-1]
        if mangled and args_empty(mangled) and b0 + "()" in va_of: return va_of[b0 + "()"]
        # an address suffix (runtime_b0b03, FUN_000b76c0, astro_4d80b) wins over any table: src/labels.tsv has 35 entries whose
        # suffix contradicts their address (e.g. `6e572 runtime_b0b03`), which sent every sprintf call into a damage routine.
        # g_ names are excluded: their numbers are not always addresses (g_168f0 is 0x1680f0).
        m = re.search(r"_([0-9a-fA-F]{5,8})$", b0)
        if m and not b0.startswith("g_") and CODE_BASE <= int(m.group(1), 16) < DATA_BASE + data["vsize"]:
            return int(m.group(1), 16)
        if b0 in va_of: return va_of[b0]
        if b0.lstrip("~") in PLACEHOLDER_CTORS: return PLACEHOLDER_CTORS[b0.lstrip("~")]
        m = re.match(r"~?NEW_\w+?_([0-9a-f]{5})_[0-9a-f]+$", b0)       # draft placeholder class: NEW_<module>_<ctor VA>_<size>
        if m: return int(m.group(1), 16)
        m = re.search(r"_([0-9a-fA-F]{5,8})$", b0)
        return int(m.group(1), 16) if m else None

    # ---- trek/ functions: VA -> symbol; exact ones (EXACT.tsv, lowlevel.asm) accept interior pointers (symbol + displacement)
    funcs = [(int(p[0], 16), int(p[1]), p[2]) for p in (l.split("\t") for l in (R / "build/dos/funcs.tsv").read_text().splitlines())]
    fsize = {va: n for va, n, nm in funcs}
    trek_at = {}; exact = set(); asm_starts = set()
    for f, rows in indexes.items():
        for address, n, source, *_ in rows:
            va = int(address, 16)
            if n in bydef and va not in trek_at:
                trek_at[va] = sorted(bydef[n])[0]
                if f.endswith("EXACT.tsv") or source.endswith(".asm"): exact.add(va)
                if source.endswith(".asm"): asm_starts.add(va)
    import fnmatch
    if orig_globs:
        for rows in indexes.values():
            for address, name, source, *_ in rows:
                va = int(address, 16)
                if any(fnmatch.fnmatch(source, g) for g in orig_globs) and name in bydef and va in trek_at \
                        and base(trek_at[va]) == name:
                    orig_names.append(name)
        orig_names = sorted(set(orig_names))
    forced = []                                   # (va, [mangled names]) taken from the original
    forced_ranges = list(FORCED_RANGES)
    for va in list(trek_at):
        if any(lo <= va < hi for lo, hi in FORCED_RANGES):
            forced.append((va, sorted(bydef[base(trek_at.pop(va))])))
            exact.discard(va)
    for n in orig_names:
        hit = [va for va, sym in trek_at.items() if base(sym) == n and va in fsize]
        if not hit: print("--orig: %s is not a trek/ function with a known size: skipped" % n); continue
        for va in hit:
            forced_ranges.append((va, va + fsize[va]))
            forced.append((va, sorted(bydef[n]))); del trek_at[va]; exact.discard(va)
    starts = sorted(trek_at)
    # a trek/ assembly module is the original's bytes end to end: the data runs between its functions (tables, code reached only
    # through a pointer) belong to the function before them
    asm_vas = sorted(va for va in trek_at if va in exact and va in fsize)
    for i, va in enumerate(asm_vas):
        nxt = asm_vas[i + 1] if i + 1 < len(asm_vas) else None
        if nxt is not None and va + fsize[va] < nxt and nxt - (va + fsize[va]) < 0x200 and va in asm_starts:
            fsize[va] = nxt - va

    # ---- ranges supplied from the original: the library region, the data object, and each stretch of game code that no trek/
    # function covers and that something refers to (a closure over the references)
    gaps = []; pos = CODE_BASE
    for lo, hi in sorted((va, va + fsize.get(va, 1)) for va in trek_at if va < LIB_LO):
        if lo > pos: gaps.append((pos, lo))
        pos = max(pos, hi)
    if pos < LIB_LO: gaps.append((pos, LIB_LO))
    # the library region, minus the library code trek/ now supplies (fvfcodec.asm, ...): every piece is always linked
    lib = []; pos = LIB_LO
    for lo, hi in sorted((va, va + fsize.get(va, 1)) for va in trek_at if LIB_LO <= va < LIB_HI):
        if lo > pos: lib.append((pos, lo))
        pos = max(pos, hi)
    if pos < LIB_HI: lib.append((pos, LIB_HI))
    CSTART = 0xB2554
    first = next((i for i, (lo, hi) in enumerate(lib) if lo <= CSTART < hi), None)
    assert first is not None, "the startup (cstart 0xb2554) must come from the original"
    lib.insert(0, lib.pop(first))               # segment 0 holds the startup: MODEND and _cstart_ point into it
    gap_lo = [g[0] for g in gaps]
    def gap_of(a):
        i = bisect.bisect_right(gap_lo, a) - 1
        return gaps[i] if i >= 0 and gaps[i][0] <= a < gaps[i][1] else None
    # the data object ends with the 64 KB stack (the LE header's ESP is 0x2721b0, its end; nothing refers above 0x2621ac):
    # a STACK-class segment, so the linker sets ESP at its end as the original's loader did
    STACK_LO = 0x2621B0
    ranges = [("ORIGLIB", lib[0][0], lib[0][1]), ("ORIGDATA", DATA_BASE, STACK_LO), ("STACK", STACK_LO, DATA_BASE + data["vsize"])]
    ranges += [("ORIGL%x" % lo, lo, hi) for lo, hi in lib[1:]]
    for lo, hi in forced_ranges:
        ranges.append(("ORIGF%x" % lo, lo, hi))
    def seg_of(a):
        for k, (s, lo, hi) in enumerate(ranges):
            if lo <= a < hi: return k
        return None
    def trek_containing(a):
        i = bisect.bisect_right(starts, a) - 1
        if i >= 0:
            va = starts[i]
            if a == va: return (trek_at[va], 0)
            if va in exact and a < va + fsize.get(va, 0): return (trek_at[va], a - va)
        return None
    def need(a):
        """make sure address a is supplied, by trek/ or by a range (adding the gap that holds it)"""
        if seg_of(a) is not None or trek_containing(a) is not None: return
        g = gap_of(a) if CODE_BASE <= a < LIB_LO else None
        if g:
            ranges.append(("ORIGC%x" % g[0], g[0], g[1])); return
        i = bisect.bisect_right(starts, a) - 1          # inside a trek/ function that is not byte-exact: supply the original's copy
        if i >= 0 and a < starts[i] + fsize.get(starts[i], 0):
            ranges.append(("ORIGI%x" % starts[i], starts[i], starts[i] + fsize[starts[i]]))

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    fix_by_src = sorted(le.fix.items()); fsrc = [x[0] for x in fix_by_src]
    fstarts = sorted(fsize)
    def outgoing(k):
        """(abs, rel) references of range k: its LE fixups, and the rel32 branches that leave it (disassembled function by function)"""
        nm, lo, hi = ranges[k]; ab = []; rl = []
        for src, tgt in fix_by_src[bisect.bisect_left(fsrc, lo): bisect.bisect_left(fsrc, hi)]:
            (ab if rd(src) == tgt else rl).append((src, tgt))
        if nm not in ("ORIGDATA", "STACK"):
            ent = sorted(set([lo] + fstarts[bisect.bisect_left(fstarts, lo): bisect.bisect_left(fstarts, hi)]))
            for i, va in enumerate(ent):
                end = ent[i + 1] if i + 1 < len(ent) else hi
                for ins in md.disasm(bytes(cbuf[va - CODE_BASE: end - CODE_BASE]), va):
                    if (ins.mnemonic in ("call", "jmp") or ins.mnemonic.startswith("j")) and ins.size >= 5 and ins.op_str.startswith("0x"):
                        t = int(ins.op_str, 16)
                        if not (lo <= t < hi) and CODE_BASE <= t < LIB_HI:
                            rl.append((ins.address + ins.size - 4, t))
        return ab, rl
    for x in und:
        if base(x) in bydef: continue
        v = name_va(x if not x.startswith("W?") else base(x), x)
        if v is not None: need(v)
    fix_abs = {}; fix_rel = {}; k = 0
    while k < len(ranges):
        fix_abs[k], fix_rel[k] = outgoing(k)
        for _, t in fix_abs[k] + fix_rel[k]: need(t)
        k += 1

    problems = collections.Counter(); prob_ex = collections.defaultdict(list)
    def resolve(tgt):
        """-> ('seg', k, offset) | ('ext', name, addend) | None"""
        k = seg_of(tgt)
        if k is not None: return ("seg", k, tgt - ranges[k][1])
        t = trek_containing(tgt)
        return ("ext", t[0], t[1]) if t else None

    # ---- publics: every undefined reference whose address lies in a range
    pubs = collections.defaultdict(list); unresolved = collections.Counter(); unres_ex = collections.defaultdict(list)
    aliases = []; absolute = []
    for x in und:
        b = base(x)
        if b.startswith("operator "):     # global new/delete: by address (the trek/ definitions are class-specific)
            b = b
        special = "::" in b and b.split("::")[-1].lstrip("~") == b.split("::")[0]     # a constructor/destructor: may be overloaded
        if x not in runtime_publics and b in bydef and not x.startswith("_") and (not special or "(e)" in x):
            aliases.append((x, sorted(bydef[b])[0])); continue
        b0 = x if not x.startswith("W?") else b
        v = runtime_publics[x] if x in runtime_publics else name_va(b0, x)
        if v is None and (b0 in ("_fltused_", "__init_387_emulator", "__8087_init", "g_x87_lost", "unique0x1000009c", "_g_mono_frame_grab_item")):
            continue
        if v is None:
            unresolved["no address"] += 1; unres_ex["no address"].append(b0); continue
        if v < CODE_BASE:                # BIOS data area etc.: DOS/4GW maps linear low memory 1:1
            absolute.append((x, v)); continue
        r = resolve(v)
        if r and r[0] == "seg":
            pubs[r[1]].append((x, r[2]))
        elif r and r[0] == "ext" and r[2] == 0:
            aliases.append((x, r[1]))
        else:
            # inside a trek/ function (a label) or a gap
            unresolved["in trek code"] += 1; unres_ex["in trek code"].append("%s@%x" % (b0, v))
    pubs[0].append(("_cstart_", CSTART - ranges[0][1]))
    for va, names in forced:
        k = seg_of(va)
        for x in names:
            pubs[k].append((x, va - ranges[k][1]))
    # markers the compiler references to pull the x87 emulator in (the original's own emulator is in ORIGLIB): absolute 0
    MARKERS = ("_fltused_", "__init_387_emulator", "__8087_init")
    # decompiler placeholders with no address in the original: zeroed storage in segment TREKSTUB
    STUBS = ("g_x87_lost", "unique0x1000009c", "_g_mono_frame_grab_item")
    stub_pubs = []
    for x in und:
        b = base(x) if x.startswith("W?") else x
        if b in MARKERS: absolute.append((x, 0))
        elif b in STUBS: stub_pubs.append((x, 8 * len(stub_pubs)))       # the original's startup: keeps clib3s(cstrt386) out of the link

    # ---- write the object
    o = Omf("orig_image")
    i_code, i_data, i_bss, i_flat, i_dgroup, i_stack = (o.lname(n) for n in ("CODE", "DATA", "BSS", "FLAT", "DGROUP", "STACK"))
    seg_idx = []
    for k, (nm, lo, hi) in enumerate(ranges):
        ln = o.lname(nm)
        # SEGDEF 0x99: A=5 (dword) / 1 byte for functions, C=2 public, P=1 use32
        acbp = 0xA9 if nm in ("ORIGLIB", "ORIGDATA") else 0x75 if nm == "STACK" else 0x29     # STACK: combine type 5 (stack), dword
        cls = i_data if nm == "ORIGDATA" else i_stack if nm == "STACK" else i_code
        o.rec(0x99, bytes([acbp]) + struct.pack("<I", hi - lo) + o.idx(ln) + o.idx(cls) + b"\x01")
        seg_idx.append(k + 1)
    ln = o.lname("TREKSTUB")
    o.rec(0x99, bytes([0x69]) + struct.pack("<I", max(8, 8 * len(stub_pubs))) + o.idx(ln) + o.idx(i_bss) + b"\x01")
    stub_seg = len(ranges) + 1
    o.rec(0x9A, o.idx(i_flat))         # GRPDEF FLAT (empty: the flat model's frame)
    flat_grp = 1
    exts_needed = set(n for k in range(len(ranges)) for n in ())
    # publics
    for k, lst in pubs.items():
        body = b""
        for n, off in lst:
            if len(body) > 900:
                o.rec(0x91, b"\x00" + o.idx(seg_idx[k]) + body); body = b""
            body += o.s(n) + struct.pack("<I", off) + b"\x00"
        if body: o.rec(0x91, b"\x00" + o.idx(seg_idx[k]) + body)

    if stub_pubs:
        o.rec(0x91, b"\x00" + o.idx(stub_seg) + b"".join(o.s(n) + struct.pack("<I", off) + b"\x00" for n, off in stub_pubs))
    if absolute:
        o.rec(0x91, b"\x00\x00\x00\x00" + b"".join(o.s(n) + struct.pack("<I", v) + b"\x00" for n, v in absolute))
    image = {k: bytearray(cbuf[lo - CODE_BASE: hi - CODE_BASE]) if lo < DATA_BASE else bytearray(dbuf[lo - DATA_BASE:hi - DATA_BASE])
             for k, (nm, lo, hi) in enumerate(ranges)}
    fixes = collections.defaultdict(dict)     # k -> {offset: (M, target)}
    for k in range(len(ranges)):
        lo = ranges[k][1]
        for src, tgt in fix_abs[k]:
            r = resolve(tgt)
            if r is None:
                problems["abs target"] += 1; prob_ex["abs target"].append("%x->%x" % (src, tgt)); continue
            struct.pack_into("<I", image[k], src - lo, r[2])
            fixes[k][src - lo] = (1, r)
        for src, tgt in fix_rel[k]:
            r = resolve(tgt)
            if r is None:
                problems["rel target"] += 1; prob_ex["rel target"].append("%x->%x" % (src, tgt)); continue
            struct.pack_into("<i", image[k], src - lo, r[2])
            fixes[k][src - lo] = (0, r)
    for k in fixes:
        for off, (M, r) in fixes[k].items():
            if r[0] == "ext": o.ext(r[1])

    init_len = {k: len(image[k]) for k in image}
    kd = 1
    last = max(i for i in range(len(image[kd])) if image[kd][i]) if any(image[kd]) else 0
    init_len[kd] = max(last + 1, max((off + 4 for off in fixes[kd]), default=0))
    init_len[2] = 0                     # STACK: uninitialised
    for k in range(len(ranges)):
        fx = sorted(fixes[k].items())
        pos = 0; fi = 0
        while pos < init_len[k]:
            end = min(pos + 1000, init_len[k])
            # never split a fixup field
            for off, _ in fx[fi:]:
                if off >= end: break
                if off + 4 > end: end = off; break
            chunk = bytes(image[k][pos:end])
            if any(chunk) or any(pos <= off < end for off, _ in fx[fi:fi + 1]):
                o.rec(0xA1, o.idx(seg_idx[k]) + struct.pack("<I", pos) + chunk)
                sub = b""
                while fi < len(fx) and fx[fi][0] < end:
                    off, (M, r) = fx[fi]; fi += 1
                    rel = off - pos
                    loc = 0x8000 | (M << 14) | (9 << 10) | rel
                    if r[0] == "seg":
                        fixdat = 0x14; tgt = o.idx(seg_idx[r[1]])
                    else:
                        fixdat = 0x16; tgt = o.idx(o.exts[r[1]])
                    sub += struct.pack(">H", loc) + bytes([fixdat]) + o.idx(flat_grp) + tgt
                    if len(sub) > 900:
                        o.rec(0x9D, sub); sub = b""
                if sub: o.rec(0x9D, sub)
            else:
                while fi < len(fx) and fx[fi][0] < end: fi += 1
            pos = end
    # MODEND with start address: the original's startup (cstart) at 0xb2554
    o.rec(0x8B, bytes([0xC1, 0x10]) + o.idx(flat_grp) + o.idx(seg_idx[0]) + struct.pack("<I", CSTART - ranges[0][1]))
    (OUT / "orig_image.obj").write_bytes(o.bytes())
    (OUT / "ranges.tsv").write_text("".join("%s\t%x\t%x\n" % r for r in ranges))     # segment name, original VA range (for checks)
    (OUT / "aliases.lnk").write_text("".join("alias '%s'='%s'\n" % a for a in aliases))
    print("ranges %d (%d game functions from the original), publics %d, externs %d, aliases %d"
          % (len(ranges), len(ranges) - 2, sum(len(v) for v in pubs.values()), len(o.ext_list), len(aliases)))
    for c, n in unresolved.items(): print("unresolved refs (%s): %d  e.g. %s" % (c, n, unres_ex[c][:12]))
    for c, n in problems.items(): print("fixup problems (%s): %d  e.g. %s" % (c, n, prob_ex[c][:12]))
    pickle.dump(dict(unres=dict(unres_ex), prob=dict(prob_ex)), open(OUT / "image_problems.pkl", "wb"))


if __name__ == "__main__":
    main()
