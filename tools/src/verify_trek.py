"""Compare every function of src/ (compiled with Watcom 10.0) against the original bytes in STTNG.OVL.

For each module listed in src/MERGED.tsv or src/EXACT.tsv:
  wpp386 -3s -od -d2 -s -> OMF object -> per-function bytes (offsets from wdisasm)
-> compare with the flat image at the function's DOS VA.   Both sides are normalised:
  * relocations: the 4 bytes of every OMF fixup (compiled side) and every LE fixup + every E8/E9 rel32 (original side) are masked;
  * epilogue: 10.0a ends frames with `leave` (c9); the original used `mov esp,ebp / pop ebp` (89 ec 5d), so c9 -> 89 ec 5d;
  * the __CHK stack probe never appears (flag -s).
Result per function: EXACT, or the number of differing bytes and the first difference.   python tools/src/verify_trek.py [module.cpp ...]
Evidence tag: [asm] (bytes compared)."""
import argparse
import os
import pathlib
import re
import struct
import subprocess
import sys
import tempfile
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
R = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(R / "tools")); sys.path.insert(0, str(R / "tools/re"))
import le_loader
T = R / os.environ.get("TREK_ROOT", "src")   # TREK_ROOT: score another source tree against the original
W = pathlib.Path(os.environ["TREK_WATCOM"]).resolve() if os.environ.get("TREK_WATCOM") else R / "vendor/WATCOM10"   # TREK_WATCOM: another compiler

# The game's own code was built `-3s -od -d2 -s`; some of its source files were optimised (no ebp frame: zlib's inflate/dounzip, sounds,
# cpputils, parts of sprite and awayteam).  Their functions live in `<module>_opt.cpp` and compile with OPT_FLAGS.
DEBUG_FLAGS = ["-5s", "-od", "-d2", "-s"]     # -4/-5: a byte local loads as `xor eax,eax; mov al,[ebp-x]` (93 times in the original, never movzx); -3 emits movzx
OPT_FLAGS = ["-5s", "-oneatx", "-s"]       # -5s: Pentium scheduling (flag sweep over 40 optimised functions: 0.41 vs 0.34 with -3s)

def flags_for(src):
    """Optimised (OPT_FLAGS) for drafts named *_opt.cpp and for hand-merged sources that say `@compile optimised` in their file comment
    (the original built that translation unit without -d2/-od, e.g. lib/inflate.cpp); DEBUG_FLAGS otherwise."""
    try:
        head = pathlib.Path(src).read_text("utf-8", "replace")[:4000]
    except OSError:
        head = ""
    m = re.search(r"@cflags\s+([^\n*]+)", head)      # `@cflags -5s -od -d1 -s`: that translation unit's own flags (e.g. the FVF library)
    if m:
        return m.group(1).split()
    return OPT_FLAGS if "@compile optimised" in head or str(src).endswith("_opt.cpp") else DEBUG_FLAGS

COMPILERS = {"watcom95": R / "vendor/WATCOM95/WATCOM"}   # `@compiler NAME` in a file comment: that translation unit was built with it

WDISASM = R / "vendor/WATCOM10/BINNT/wdisasm.exe"   # lists the functions of an object file, whichever compiler made it

def compiler_for(src):
    """The Watcom tree for src: W, unless its file comment names another with `@compiler <name>` (the FVF library, 0xb2e51-0xb4ce3,
    was built with Watcom C 9.5: see docs/engine/fvf-codec.md)."""
    try:
        head = pathlib.Path(src).read_text("utf-8", "replace")[:4000]
    except OSError:
        return W
    m = re.search(r"@compiler\s+(\w+)", head)
    return COMPILERS.get(m.group(1), W) if m else W

def short(p):
    """p relative to the repository.  Watcom's choice of registers can change with the length of the paths it is given (mono_debug_init in
    lib/win.cpp), so the compilers get none that depend on where the repository is."""
    try:
        return os.path.relpath(p, R)
    except ValueError:                             # on another drive
        return str(p)

def compile_obj(src, obj, defines=(), includes=()):
    if str(src).endswith(".asm"):                  # hand-written assembly of the original (MS-DOS target only): Watcom's assembler
        env = dict(os.environ, WATCOM=short(W)); env["PATH"] = short(W / "binnt") + os.pathsep + env["PATH"]
        p = subprocess.run([str(W / "binnt/wasm.exe"), "-zq", "-5pr", "-fo=" + short(obj), short(src)], env=env, cwd=R, capture_output=True, text=True)
        return p.returncode == 0, p.stdout + p.stderr
    w = compiler_for(src)
    env = dict(os.environ, WATCOM=short(w), INCLUDE=";".join([short(w / "h"), short(T / "include"), short(R / "src/include"), *map(short, includes)]))
    env["PATH"] = short(w / "binnt") + os.pathsep + env["PATH"]
    cc = "wcc386.exe" if str(src).endswith(".c") else "wpp386.exe"     # .c: a C translation unit
    for _ in range(4):                             # on a busy computer Watcom sometimes ends with an access violation: the next try works
        try:
            p = subprocess.run([str(w / "binnt" / cc), *flags_for(src), "-bt=dos", "-zq", "-dPLATFORM_DOS", *["-d" + d for d in defines], "-fo=" + short(obj), short(src)],
                               env=env, cwd=R, capture_output=True, text=True, timeout=float(os.environ.get("TREK_CC_TIMEOUT", 120)))
        except subprocess.TimeoutExpired:          # the optimiser can loop for ever on some sources (tried variants, never src/ itself)
            return False, "Watcom did not finish"
        if "Access violation" not in p.stdout + p.stderr: break
    return p.returncode == 0, p.stdout + p.stderr

def omf_text(obj):
    """-> (text bytes, set of masked offsets) from LEDATA (0xA1) + FIXUPP (0x9D) records of segment _TEXT."""
    d = obj.read_bytes(); i = 0; text = bytearray(); mask = set(); segs = []; cur = None; lnames = []
    while i < len(d):
        t = d[i]; ln = struct.unpack("<H", d[i + 1:i + 3])[0]; b = d[i + 3:i + 2 + ln]
        if t == 0x96:
            j = 0
            while j < len(b):
                n = b[j]; lnames.append(b[j + 1:j + 1 + n].decode("latin1")); j += 1 + n
        elif t in (0x98, 0x99):
            segs.append(len(segs))
        elif t in (0xA0, 0xA1):
            seg = b[0]; off = struct.unpack("<I", b[1:5])[0] if t == 0xA1 else struct.unpack("<H", b[1:3])[0]
            data = b[5:] if t == 0xA1 else b[3:]
            cur = off
            if seg == 1:                               # the first SEGDEF of the object is _TEXT
                if len(text) < off + len(data): text.extend(b"\0" * (off + len(data) - len(text)))
                text[off:off + len(data)] = data
            else:
                cur = None
        elif t in (0xA2, 0xA3, 0xC2, 0xC3):            # LIDATA, COMDAT (inline functions): their FIXUPPs are not _TEXT's
            cur = None
        elif t in (0x9C, 0x9D) and cur is not None:
            j = 0
            while j < len(b):
                if b[j] & 0x80:                        # FIXUP subrecord
                    loc = (b[j] << 8) | b[j + 1]; typ = (loc >> 10) & 0xF; o = loc & 0x3FF
                    if typ in (9, 13, 11, 1, 5): mask.update(range(cur + o, cur + o + (6 if typ == 11 else 4 if typ in (9, 13) else 2)))
                    j += 2
                    fix = b[j]; j += 1
                    def _idx(j):                       # OMF index: one byte, or two when the high bit is set
                        return j + (2 if b[j] & 0x80 else 1)
                    if not (fix & 0x80) and ((fix >> 4) & 7) < 3: j = _idx(j)   # explicit frame datum (methods F0-F2)
                    if not (fix & 0x08): j = _idx(j)                            # explicit target datum
                    if not (fix & 0x04): j += 4 if t == 0x9D else 2             # displacement
                else:
                    j += 2                                # THREAD subrecord
        i += 3 + ln
    return bytes(text), mask

def omf_publics(obj):
    """[(offset, name)] of the PUBDEF records (0x90/0x91) in _TEXT: the function labels of an assembled module."""
    d = obj.read_bytes(); i = 0; out = []
    while i < len(d):
        t = d[i]; ln = struct.unpack("<H", d[i + 1:i + 3])[0]; b = d[i + 3:i + 2 + ln]
        if t in (0x90, 0x91):
            j = 0
            grp = b[j]; j += 1 if grp < 0x80 else 2
            seg = b[j]; j += 1 if seg < 0x80 else 2
            if seg == 0:
                j += 2
            while j < len(b):
                n = b[j]; nm = b[j + 1:j + 1 + n].decode("latin1"); j += 1 + n
                off = struct.unpack("<I", b[j:j + 4])[0] if t == 0x91 else struct.unpack("<H", b[j:j + 2])[0]
                j += 4 if t == 0x91 else 2
                j += 1 if b[j] < 0x80 else 2           # type index
                if seg == 1:
                    out.append((off, nm))
        i += 3 + ln
    return sorted(out)

def comdat_destructors(obj):
    """{Class::~Class: code} of the inline destructors the compiler emits as COMDAT records (0xC2/0xC3).  Only those without fixups."""
    d = obj.read_bytes(); i = 0; names = [b""]; out = {}; last = None
    while i < len(d):
        t = d[i]; ln = struct.unpack("<H", d[i + 1:i + 3])[0]; b = d[i + 3:i + 2 + ln]; i += 3 + ln
        if t in (0x96, 0xCA):
            j = 0
            while j < len(b): names.append(b[j + 1:j + 1 + b[j]]); j += 1 + b[j]
        elif t in (0x9C, 0x9D) and last: out.pop(last, None)
        last = None
        if t in (0xC2, 0xC3) and not b[1] & 0x0F:
            def index(j): return (b[j], j + 1) if b[j] < 0x80 else ((b[j] & 0x7F) << 8 | b[j + 1], j + 2)
            j = 7 if t == 0xC3 else 5                 # flags, attributes, alignment, offset
            _, j = index(j); g, j = index(j); s, j = index(j)
            if not g and not s: j += 2
            n, j = index(j)
            m = re.match(rb"W\?\$dt:(\w+)\$n\(\)_$", names[n]) if n < len(names) else None
            if m: last = f"{m[1].decode()}::~{m[1].decode()}"; out[last] = b[j:]
    return out

FN_INIT = "fn_init"      # constructs the global objects of a module before the program starts; MERGED.tsv calls it <module>_static_init

def disasm_funcs(obj):
    for _ in range(4):
        result = subprocess.run([str(WDISASM), str(obj)], capture_output=True, text=True)
        if "Access violation" not in result.stdout[-2000:] + result.stderr: break
    funcs = []; publics = {o for o, _ in omf_publics(obj)}
    for l in re.split(r"(?m)^Segment: CONST ", result.stdout)[0].splitlines():
        m = re.match(r"^ ([0-9a-f]{4})\s+(?:\S.*?)([\w:~]+(?:(?<=operator) ?[=+*/<>!-]+)?)\(.*\):\s*$", l)
        if m:
            nm = m.group(2).replace(" ", "")
            funcs.append((int(m.group(1), 16), nm))
            continue
        m = re.match(r"^ ([0-9a-f]{4})\s.*\bvoid near \.\w+\(\)\s+push\b", l)
        if m and int(m.group(1), 16) not in publics: funcs.append((int(m.group(1), 16), FN_INIT))      # 10.0a calls the initialiser .fn_init, 10.0 gives it a number and wdisasm no line of its own
        m = re.match(r"^ ([0-9a-f]{4})\s+.* near [\w.]+(?:\[\d*\])? LABEL BYTE$", l)
        if m and int(m.group(1), 16): funcs.append((int(m.group(1), 16), "(data)"))   # 10.0 puts constants and the table of destructors behind the code
    seen = {o for o, _ in funcs}
    for o, nm in omf_publics(obj):
        if o not in seen and not nm.startswith("W?"):
            funcs.append((o, nm))
    # empty functions that only bound a locked code range: the compiler folds them into a `ret` of the function before them
    funcs = [x for x in funcs if not re.search(r"_code_(start|end)$", x[1])]
    funcs.sort()
    # overloads: the second function of a name in a file is `name#2` in the index files, and so on
    n = {}
    for k, (o, nm) in enumerate(funcs):
        n[nm] = n.get(nm, 0) + 1
        if n[nm] > 1: funcs[k] = (o, f"{nm}#{n[nm]}")
    if result.returncode and not funcs:   # wdisasm can exit non-zero (e.g. on data it cannot decode) after printing the whole listing
        raise RuntimeError((result.stdout + result.stderr).strip()[:300] or f"wdisasm exited with {result.returncode}")
    return funcs

def select_modules(parser, args):
    byfile = {}
    for index in ("MERGED.tsv", "EXACT.tsv", "NEAR.tsv"):
        path = T / index
        if index != "MERGED.tsv" and not path.exists():
            continue
        for row in path.read_text("utf-8").splitlines()[1:]:
            if not row.strip():
                continue
            va, name, filename = row.split("\t")[:3]
            names = byfile.setdefault(filename, {})
            if name in names:
                parser.error(f"duplicate index entry for {filename} {name}")
            names[name] = int(va, 16)

    selected = set()
    for module in args.modules:
        module = module.replace("\\", "/").removeprefix("src/")
        matches = {f for f in byfile if f == module or f.endswith("/" + module)}
        if not matches:
            parser.error(f"no indexed module matches {module!r}")
        selected.update(matches)
    modules = {f: byfile[f] for f in sorted(selected or byfile)}
    if args.show:
        modules = {f: names for f, names in modules.items() if args.show in names}
        if not modules:
            parser.error(f"no indexed function named {args.show!r} in the selected modules")
    if not modules:
        parser.error("no indexed modules")
    return modules


def verify_module(f, names, obj, le, fixes, sizes, args, compiled=None):
    counts = Counter()
    try:
        ok, log = compiled.result() if compiled else compile_obj(T / f, obj)
        if not ok or not obj.is_file():
            print(f"{f:28} COMPILE ERROR\n{log.rstrip() or 'Watcom did not produce an object file'}")
            counts["unchecked"] = len(names)
            return counts
        text, mask = omf_text(obj)
        plain = {n.strip("_"): n for n in names}      # C symbols carry an underscore after (stack call) or before (cdecl) the name
        fl = omf_publics(obj) if f.endswith(".asm") else [(o, plain.get(n.strip("_"), n.strip("_"))) for o, n in omf_publics(obj)] if f.endswith(".c") else disasm_funcs(obj)
        fl = [(o, next((n for n in names if n.endswith("_static_init")), n) if n == FN_INIT else n) for o, n in fl]
        for nm, code in (comdat_destructors(obj) if f.endswith(".cpp") else {}).items():
            if nm in names and nm not in {n for _, n in fl}: fl.append((len(text), nm)); text += code
    except (OSError, RuntimeError, struct.error, IndexError) as error:
        print(f"{f:28} OBJECT ERROR: {error}")
        counts["unchecked"] = len(names)
        return counts

    ranges = {}
    for k, (off, nm) in enumerate(fl):
        if nm in names:
            nxt = [o for o, _ in fl[k + 1:] if o > off]   # the optimiser can give two identical bodies one address (labels at the same offset)
            end = nxt[0] if nxt else len(text)
            # an empty function that the compiler folded into a `ret` in the middle of this one is no end of it, if the original has it there too
            while nxt and any(names.get(n) == names[nm] + o - off and names[nm] + o - off < names[nm] + sizes.get(names[nm], 0) for o, n in fl if o == nxt[0]):
                nxt = [o for o in nxt if o > nxt[0]]; end = nxt[0] if nxt else len(text)
            ranges.setdefault(nm, []).append((off, end))

    for nm, va in names.items():
        spans = ranges.get(nm, [])
        osz = sizes.get(va, 0)
        if not spans:
            problem = "symbol missing from disassembly"
        elif len(spans) > 1:
            problem = "multiple symbols with the same name"
        elif not 0 <= spans[0][0] < spans[0][1] <= len(text):
            problem = "invalid symbol range in object"
        elif osz <= 0:
            problem = f"missing original size at {va:x}"
        elif le.obj_of(va) is None:
            problem = f"original address {va:x} is outside the image"
        else:
            problem = None
        if problem:
            print(f"{f:28} {nm:26} UNCHECKED: {problem}")
            counts["unchecked"] += 1
            continue
        off, end = spans[0]
        if f.endswith(".asm"):
            end = min(end, off + osz)             # data the module keeps between two procedures (cs: variables, alignment) is not the function's
            osz = min(osz, end - off)             # funcs.tsv overlaps some assembly entry points (0x3327b runs into 0x332b2)
        orig = le.read(va, osz)
        if len(orig) != osz:
            print(f"{f:28} {nm:26} UNCHECKED: original bytes unavailable at {va:x}")
            counts["unchecked"] += 1
            continue
        mine = text[off:end]
        # alignment filler after the function (`lea eax,[eax]` up to the next dword): funcs.tsv sizes stop before it, the object's span
        # runs to the next symbol.  Drop it when the original has the same filler bytes after its end (optimised modules, lib/inflate.cpp)
        # Watcom 9.5 -ol aligns functions to 16 bytes (the FVF library, lib/fvf.c): up to 15 bytes of the same filler
        pad = len(mine) - osz
        if (0 < pad <= 3 and (off + len(mine)) % 4 == 0 or 0 < pad <= 15 and (off + len(mine)) % 16 == 0) \
                and bytes(mine[osz:]) == le.read(va + osz, pad):
            mine = mine[:osz]
        # data the compiler emits after the function and before the next symbol (a switch's jump table placed ahead of the next
        # function, 3d/math3d.c rotate_axis): drop it when it equals the original's bytes there, relocated positions aside
        if 0 < len(mine) - osz <= 256:
            extra = bytes(mine[osz:]); there = le.read(va + osz, len(extra))
            if len(there) == len(extra) and all(a == b or (off + osz + i) in mask for i, (a, b) in enumerate(zip(extra, there))):
                mine = mine[:osz]
        if args.show == nm:
            show_disassembly(va, orig, mine)
        orig, mine = normalize(va, orig, fixes, off, mine, mask, not f.endswith(".asm"))
        if mine == orig or (
            mine == orig + b"\x5b\xc3"
            and le.obj_of(va + osz) is le.obj_of(va)
            and le.read(va + osz, 2) == b"\x5b\xc3"
        ):
            counts["exact"] += 1
            if getattr(args, "report", None) is not None:
                args.report.append((f, nm, va, osz, 1.0, 1))
            if args.verbose or args.show == nm:
                print(f"{f:28} {nm:26} EXACT   {osz} bytes")
        else:
            counts["differs"] += 1
            if getattr(args, "report", None) is not None:
                args.report.append((f, nm, va, osz, similarity(orig, mine), 0))
            diff = next((i for i, (a, b) in enumerate(zip(mine, orig)) if a != b), "len")
            print(f"{f:28} {nm:26} differs: mine {len(mine)} bytes, orig {len(orig)} bytes, first diff at +{diff}")
    return counts


def mask_code(code, expand_leave=False):
    """Instruction by instruction: zero the rel32 of `call`/`jmp` (targets move when sizes differ) and, for 10.0a's output, write `leave` as
    the original's `mov esp,ebp; pop ebp`.  (A byte scan for E8/E9/C9 also hit operand bytes such as `[ebp-0x18]` = `45 e8` and wiped the
    next instruction.)"""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.skipdata = True
    out = bytearray(); end = 0
    for x in md.disasm(bytes(code), 0):
        b = bytearray(x.bytes)
        if len(b) == 5 and b[0] in (0xE8, 0xE9):
            b[1:] = bytes(4)
        elif expand_leave and x.mnemonic == "leave":
            b = bytearray(b"\x89\xec\x5d")
        out += b; end = x.address + x.size
    out += bytes(code[end:])
    return out


FILLER = (b"\x8d\x40\x00", b"\x8b\xc0", b"\x90")      # lea eax,[eax+0] / mov eax,eax / nop

def table_filler(code, base, fixups):
    """Offsets of the 1-3 filler bytes Watcom puts before a jump table to align it on 4 bytes. How many there are depends only on where the
    function lands in its object, never on its source (76 of the original's 77 debug-code tables are 4-aligned).
    A table is a run of two or more consecutive relocated dwords, 4-aligned, right after `jmp`/`ret` + filler."""
    drop = set()
    for i in range(4, len(code) - 7):
        if (base + i) % 4 or base + i not in fixups or base + i + 4 not in fixups or base + i - 4 in fixups:
            continue
        for f in FILLER:
            j = i - len(f)
            if bytes(code[j:i]) == f and (j >= 5 and code[j - 5] == 0xE9 or j >= 2 and code[j - 2] == 0xEB or j >= 1 and code[j - 1] == 0xC3):
                drop.update(range(j, i))
                break
    return drop


def drop_filler(code, drop):
    """code without the bytes at `drop`; relative jumps across them are re-based, so they still reach the same instruction."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.skipdata = True
    code = bytearray(code); order = sorted(drop)
    gone = lambda a: sum(d < a for d in order)
    for x in md.disasm(bytes(code), 0):
        if x.id and x.mnemonic[0] == "j" and x.op_str.startswith("0x"):
            n = 1 if x.size == 2 else 4 if x.size in (5, 6) else 0; at = x.address + x.size - n; end = x.address + x.size
            disp = int.from_bytes(code[at:at + n], "little", signed=True); target = end + disp
            disp += (gone(end) - gone(target))
            if n: code[at:at + n] = disp.to_bytes(n, "little", signed=True)
    return bytearray(b for i, b in enumerate(code) if i not in drop)


def normalize(va, orig, fixes, off, mine, mask, expand_leave=True):
    """expand_leave: Watcom 10.0a's `leave` stands for the original compiler's `mov esp,ebp; pop ebp` (C++ modules; not assembly).
    Relocated fields are zeroed and jump-table alignment filler (table_filler) is dropped, on both sides."""
    dropo, dropm = (table_filler(orig, va, fixes), table_filler(mine, off, mask)) if expand_leave else (set(), set())
    orig = bytearray(orig)
    mine = bytearray(mine)
    # a conditional jump into another function (lib/unpack.c): its displacement is a fixup of ours, like that of call and jmp (mask_code)
    for i in range(2, min(len(orig), len(mine)) - 3):
        if off + i in mask and off + i - 1 not in mask and mine[i - 2] == orig[i - 2] == 0x0F and mine[i - 1] == orig[i - 1] and orig[i - 1] >> 4 == 8:
            to = i + 4 + int.from_bytes(orig[i:i + 4], "little", signed=True)
            if not 0 <= to < len(orig): orig[i:i + 4] = bytes(4)
    for i in range(len(mine)):
        if off + i in mask:
            mine[i] = 0
    for i in range(len(orig)):
        if va + i in fixes:
            end = min(i + 4, len(orig))
            orig[i:end] = bytes(end - i)
    if expand_leave and len(orig) == len(mine):          # inline assembly has the original's own `leave`
        same = mask_code(orig), mask_code(mine)
        if same[0] == same[1]: return same
    plain = mask_code(orig), mask_code(mine, expand_leave)
    if plain[0] == plain[1] or not (dropo or dropm):
        return plain
    orig, mine = drop_filler(orig, dropo), drop_filler(mine, dropm)
    return mask_code(orig), mask_code(mine, expand_leave)


def _tokens(code):
    """Instruction tokens of normalized code: mnemonic + operands, with branch and call targets masked (they move when sizes differ)."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.skipdata = True        # Watcom puts switch jump tables inside the code: keep decoding past them
    out = []
    for x in md.disasm(bytes(code), 0):
        out.append(x.mnemonic if x.mnemonic[0] in "jc" and x.mnemonic != "cmp" and x.mnemonic[:3] != "cmp" and x.mnemonic[:3] != "cwd" and x.mnemonic[:3] != "cdq" else f"{x.mnemonic} {x.op_str}")
    return out


def similarity(orig, mine):
    """0..1: how much of the original instruction stream the compiled one reproduces (difflib ratio over normalized instructions)."""
    from difflib import SequenceMatcher
    a, b = _tokens(orig), _tokens(mine)
    if not a and not b:
        return 1.0
    return SequenceMatcher(None, a, b, autojunk=False).ratio()


def show_disassembly(va, orig, mine):
    from itertools import zip_longest

    import capstone

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    print(f"--- original ({va:x})            --- compiled")
    a, b = (
        (f"{x.address:<6x} {x.mnemonic} {x.op_str}" for x in md.disasm(code, 0))
        for code in (orig, mine)
    )
    for left, right in zip_longest(a, b, fillvalue=""):
        print(f"{left:42} {right}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("modules", nargs="*", help="indexed filename or path relative to src/")
    parser.add_argument("--show", metavar="NAME", help="show disassembly and verify the modules containing NAME")
    parser.add_argument("--verbose", action="store_true", help="print exact matches too")
    parser.add_argument("--summary", action="store_true", help="print counts for each module")
    parser.add_argument("--report", metavar="FILE", help="write module, name, va, size, similarity and byte-match verdict as TSV")
    parser.add_argument("--strict", action="store_true", help="fail the run on any byte difference")
    args = parser.parse_args()
    report_path = args.report
    args.report = [] if report_path else None
    modules = select_modules(parser, args)
    if args.show:
        try:
            import capstone
        except ImportError:
            parser.error("--show requires the capstone Python package")
    args.verbose = args.verbose or sum(map(len, modules.values())) < 40
    le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL"))
    fixes = set(le.fix)
    sizes = {}
    for line in (R / "tools/re/tables/funcs.tsv").read_text().splitlines():
        va, size, *_ = line.split("\t")
        sizes[int(va, 16)] = int(size)
    for line in (R / "tools/src/extra_funcs.tsv").read_text().splitlines():   # functions Ghidra missed or mis-sized
        if line.strip() and not line.startswith("#"):
            va, size, *_ = line.split("\t")
            if int(size):
                sizes[int(va, 16)] = int(size)
    total = Counter()
    build = R / "build" / "w10"
    build.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="verify_", dir=build) as tmp:
        # compile in parallel (at most half the cores, 8 at a time); the comparison below stays serial and in module order
        objs = {f: pathlib.Path(tmp) / f"module{i:03}.obj" for i, f in enumerate(modules)}   # one length: the length of the path can change Watcom's registers
        with ThreadPoolExecutor(max_workers=max(1, min(8, (os.cpu_count() or 2) // 2))) as pool:
            jobs = {f: pool.submit(compile_obj, T / f, objs[f]) for f in modules}
        for f, names in modules.items():
            counts = verify_module(f, names, objs[f], le, fixes, sizes, args, jobs[f])
            if args.summary:
                print(f"{f:28} {counts['exact']} exact, {counts['differs']} differ, {counts['unchecked']} unchecked")
            total.update(counts)
            objs[f].unlink(missing_ok=True)
    if report_path:
        pathlib.Path(report_path).write_text("file\tname\tva\tsize\tsimilarity\texact\n" + "".join(
            f"{f}\t{nm}\t{va:x}\t{osz}\t{sim:.4f}\t{exact}\n"
            for f, nm, va, osz, sim, exact in args.report), "utf-8")
    compared = total["exact"] + total["differs"]
    print(f"{total['exact']} of {compared} functions byte-identical after normalization"
          f" ({total['differs']} differ, {total['unchecked']} unchecked)")
    return int(bool(total["unchecked"] or (args.strict and total["differs"])))

if __name__ == "__main__":
    sys.exit(main())
