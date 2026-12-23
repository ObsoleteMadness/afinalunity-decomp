"""Does each trek/ function do what the original does, whatever the codegen?  A behaviour check that byte similarity cannot give.

For every indexed function (trek/MERGED.tsv, EXACT.tsv, NEAR.tsv) both sides are disassembled with capstone and reduced to
  * calls    - the ordered list of call targets (original: E8 targets and relocated `call [mem]` / pushed function addresses;
               trek: the OMF fixup symbol of each call, or the local function a direct E8 lands on)
  * globals  - the multiset of global variables referenced (original: LE fixup targets, rounded down to the enclosing global of
               build/dos/globals_ghidra.tsv; trek: the OMF fixup's external symbol)
Symbols are compared by address: a trek name resolves through src/labels.tsv, tools/re/labels.txt, the trek indexes, the globals table
and `FUN_/DAT_/<module>_<hex>` suffixes.  String literals and other anonymous data are only counted.

A function with the same calls and globals but low byte similarity is a codegen difference; one whose calls or globals differ is a
likely bug (wrong callee, missing call, wrong global), worth reading first.

  python tools/src/semantic_check.py [module ...] [--tsv build/w10/semantic.tsv] [--show NAME]      Evidence tag: [asm]."""
import argparse, bisect, collections, pathlib, re, struct, sys, tempfile
R = pathlib.Path(__file__).resolve().parents[2]
sys.path[:0] = [str(R / "tools"), str(R / "tools/re"), str(R / "tools/src")]
import capstone, le_loader, verify_trek as V

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); MD.detail = True; MD.skipdata = True
CODE_END = 0xf0000                                # flat.bin layout: code object below, data object from 0xf0000
RT_LO = 0xb0a00                                   # the Watcom runtime library: game code ends at 0xb09df, the first runtime function is 0xb0acc

def base_name(sym):
    """Watcom C++ mangled `W?name$n(...)` / `W?name$:Class$...` / C `name_` -> name (Class::name for methods)."""
    if sym == "W?$Wts0fn$ScreenPoint$$$nx[]uc":
        return "ScreenPoint_typesig"
    m = re.match(r"W\?([^$]+)\$:([^$]+)\$", sym)
    if m:
        return m.group(2) + "::" + m.group(1)
    m = re.match(r"W\?([^$]+)\$", sym)
    if m:
        return m.group(1)
    return sym.rstrip("_") if sym.endswith("_") and not sym.startswith("_") else sym

def image_publics():
    """{symbol: VA} of the PUBDEF records of build/dos_link/orig_image.obj."""
    p = R / "build/dos_link/orig_image.obj"; out = {}
    if not p.exists(): return out
    d = p.read_bytes(); i = 0; lnames = [""]; base = [None]
    def idx(b, j): return ((b[j] & 0x7f) << 8 | b[j + 1], j + 2) if b[j] & 0x80 else (b[j], j + 1)
    while i < len(d):
        t = d[i]; ln = struct.unpack("<H", d[i + 1:i + 3])[0]; b = d[i + 3:i + 2 + ln]; i += 3 + ln; j = 0
        if t == 0x96:
            while j < len(b): lnames.append(b[j + 1:j + 1 + b[j]].decode("latin1")); j += 1 + b[j]
        elif t in (0x98, 0x99):
            j = 5 if t == 0x99 else 3
            if (b[0] >> 5) == 0: j += 3
            n = lnames[idx(b, j)[0]]; m = re.match(r"ORIG[LF](?:N_?)?([0-9A-Fa-f]{5,8})$", n)
            base.append(CODE_END if n == "ORIGDATA" else 0xB0ACC if n == "ORIGLIB" else int(m[1], 16) if m else None)
        if t not in (0x90, 0x91): continue
        g, j = idx(b, j); sg, j = idx(b, j)
        if not sg: j += 2
        while j < len(b):
            n = b[j]; nm = b[j + 1:j + 1 + n].decode("latin1"); j += 1 + n
            o = struct.unpack("<I" if t == 0x91 else "<H", b[j:j + (4 if t == 0x91 else 2)])[0]; j += 4 if t == 0x91 else 2
            _, j = idx(b, j)
            if base[sg] is not None: out[nm] = base[sg] + o
    return out

class Names:
    """name -> VA for functions and globals."""
    def __init__(self):
        self.by_name = {}
        def add(n, va):
            self.by_name.setdefault(n, va)
        game0 = {int(l.split("\t")[0], 16) for l in (R / "build/dos/func_modules.tsv").read_text().splitlines() if l.strip()}
        for l in (R / "build/dos/funcs.tsv").read_text().splitlines():
            q = l.split("\t")
            if len(q) > 2 and int(q[0], 16) not in game0 and not q[2].startswith("FUN_"):
                add(q[2], int(q[0], 16))                 # strcpy, memcpy, ...: runtime names first (src/labels.tsv reuses some for game code)
        for l in (R / "tools/re/labels.txt").read_text("utf-8").splitlines():
            m = re.match(r"^([0-9a-f]+)\s+(\w+)", l)
            if m: add(m.group(2), int(m.group(1), 16))
        for idx in ("MERGED.tsv", "EXACT.tsv", "NEAR.tsv"):
            p = R / "trek" / idx
            if p.exists():
                for l in p.read_text("utf-8").splitlines()[1:]:
                    q = l.split("\t")
                    if len(q) > 1 and q[0]: add(q[1].split("::")[-1], int(q[0], 16)); add(q[1], int(q[0], 16))
        for l in (R / "src/labels.tsv").read_text("utf-8").splitlines()[1:]:
            q = l.split("\t")
            if len(q) > 2: add(q[2], int(q[0], 16))
        for l in (R / "tools/src/globals.txt").read_text("utf-8").splitlines():
            m = re.match(r"^([0-9a-f]+)\s+(\w+)", l)
            if m: add(m.group(2), int(m.group(1), 16))
        for f in list((R / "trek").rglob("*.cpp")) + list((R / "trek/include").glob("*.h")):
            for m in re.finditer(r"^(?:extern|static)?[^;\n(]*?\b(\w+)(?:\[[^\]]*\])?(?:\s*=[^;\n]*)?;\s*/\*\*?<?\s*DOS 0x([0-9a-f]+)", f.read_text("utf-8", "replace"), re.M):
                add(m.group(1), int(m.group(2), 16))
        game = {int(l.split("\t")[0], 16) for l in (R / "build/dos/func_modules.tsv").read_text().splitlines() if l.strip()}
        self.runtime = set()
        for l in (R / "build/dos/funcs.tsv").read_text().splitlines():
            q = l.split("\t")
            if int(q[0], 16) not in game:                # the Watcom runtime library: not in func_modules.tsv
                self.runtime.add(int(q[0], 16))
        self.helpers = set()                        # compiler helpers (__CHP float truncation, __U8D, ...): codegen, not behaviour
        for l in (R / "build/dos/funcs.tsv").read_text().splitlines():
            q = l.split("\t")
            if len(q) > 2 and q[2].startswith("__") and int(q[0], 16) >= RT_LO:
                self.helpers.add(int(q[0], 16))
        self.alias = {}                             # linker aliases (ctors, dtors, operators, renamed types): build/dos_link/aliases.lnk
        p = R / "build/dos_link/aliases.lnk"
        if p.exists():
            self.alias = dict(re.findall(r"^alias '(.+?)'='(.+?)'\s*$", p.read_text("latin1"), re.M))
        self.image = image_publics()                # symbols that the linker takes from the original image: exact addresses
        self.gstart = []
        for l in (R / "build/dos/globals_ghidra.tsv").read_text("utf-8").splitlines():
            q = l.split("\t")
            va = int(q[0], 16)
            add(q[1], va)
            if va >= CODE_END: self.gstart.append(va)
        self.gstart.sort()

    def va(self, sym):
        if sym in self.image: return self.image[sym]
        for _ in range(4):
            if sym not in self.alias: break
            sym = self.alias[sym]
            if sym in self.image: return self.image[sym]
        if re.match(r"W\?\$(?:nw|nwn)", sym): sym = "util_alloc_zeroed"
        n = base_name(sym)
        m = re.fullmatch(r"(?:runtime|FUN|DAT)_0*([0-9a-f]{5,8})", n)
        if m:                                      # the address is in the name (src/labels.tsv reuses some of these for other functions)
            return int(m.group(1), 16)
        if n in self.by_name:
            return self.by_name[n]
        short = n.split("::")[-1]
        if short in self.by_name:
            return self.by_name[short]
        m = re.search(r"(?:^|_)(?:0x)?([0-9a-f]{5,8})$", n)
        if m:
            return int(m.group(1), 16)
        return None

    def gbase(self, va):
        """The global a data address falls in (its start)."""
        k = bisect.bisect_right(self.gstart, va) - 1
        return self.gstart[k] if k >= 0 else va

def omf(obj):
    """-> (text, {text offset: (kind, symbol or None, segment name)}) from LNAMES/SEGDEF/EXTDEF/LEDATA/FIXUPP; kind: 'ext' or 'seg'."""
    d = obj.read_bytes(); i = 0; text = bytearray(); lnames = [None]; segs = [None]; exts = [None]; fixups = {}; cur = None; curseg = None
    while i < len(d):
        t = d[i]; ln = struct.unpack("<H", d[i + 1:i + 3])[0]; b = d[i + 3:i + 2 + ln]
        def idx(j):
            return ((b[j] & 0x7f) << 8 | b[j + 1], j + 2) if b[j] & 0x80 else (b[j], j + 1)
        if t == 0x96:
            j = 0
            while j < len(b):
                n = b[j]; lnames.append(b[j + 1:j + 1 + n].decode("latin1")); j += 1 + n
        elif t in (0x98, 0x99):
            j = 1 + (4 if t == 0x99 else 2)
            if (b[0] >> 5) == 0: j += 3
            nm, j = idx(j)
            segs.append(lnames[nm] if nm < len(lnames) else "?")
        elif t in (0x8C, 0xB4):                      # EXTDEF / LEXTDEF
            j = 0
            while j < len(b):
                n = b[j]; exts.append(b[j + 1:j + 1 + n].decode("latin1")); j += 1 + n
                _, j = idx(j)
        elif t in (0xA0, 0xA1):
            seg = b[0]; off = struct.unpack("<I", b[1:5])[0] if t == 0xA1 else struct.unpack("<H", b[1:3])[0]
            data = b[5:] if t == 0xA1 else b[3:]
            cur, curseg = off, seg
            if seg == 1:
                if len(text) < off + len(data): text.extend(b"\0" * (off + len(data) - len(text)))
                text[off:off + len(data)] = data
        elif t in (0x9C, 0x9D) and cur is not None:
            j = 0
            while j < len(b):
                if b[j] & 0x80:
                    loc = (b[j] << 8) | b[j + 1]; o = loc & 0x3FF; j += 2
                    fix = b[j]; j += 1
                    if not (fix & 0x80) and ((fix >> 4) & 7) < 3:
                        _, j = idx(j)
                    tgt = None; meth = fix & 3
                    if not (fix & 0x08):
                        tgt, j = idx(j)
                    disp = 0
                    if not (fix & 0x04):
                        disp = struct.unpack("<I", b[j:j + 4])[0] if t == 0x9D else struct.unpack("<H", b[j:j + 2])[0]
                        j += 4 if t == 0x9D else 2
                    if curseg == 1 and tgt is not None:
                        if meth == 2:
                            fixups[cur + o] = ("ext", exts[tgt] if tgt < len(exts) else None, None, disp)
                        elif meth == 0:
                            fixups[cur + o] = ("seg", None, segs[tgt] if tgt < len(segs) else None, disp)
                else:
                    j += 2 if not (b[j] & 0x40) else 3
        i += 3 + ln
    return bytes(text), fixups

def fingerprint_orig(le, names, va, size):
    calls, globs, anon = [], collections.Counter(), 0
    for ins in MD.disasm(le.read(va, size), va):
        if ins.mnemonic == ".byte":
            continue
        fx = [p for p in range(ins.address, ins.address + ins.size) if p in le.fix]
        if ins.mnemonic == "call" and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            t = ins.operands[0].imm
            if t in names.helpers:
                continue
            calls.append("crt" if t >= RT_LO else t)
            continue
        for p in fx:
            tgt = le.fix[p]
            if ins.mnemonic == "call":
                calls.append(("ind", names.gbase(tgt) if tgt >= CODE_END else tgt))
            elif tgt < CODE_END:
                if ins.mnemonic in ("push", "mov") and not (va <= tgt < va + size):    # own jump tables / labels are codegen
                    calls.append(("addr", tgt))
            elif is_literal(le, tgt):
                anon += 1                                # a string literal: an anonymous constant in the recompiled object
            else:
                if names.gbase(tgt) in names_globals_exact(names):
                    globs[tgt] += 1                      # the exact address (global + field offset)
                else:
                    anon += 1
    return calls, globs, anon

def is_literal(le, t):
    """t starts a NUL-terminated printable string of 2+ characters (and the byte before it ends another string or is 0)."""
    st = le.cstr(t, 400)
    if not st or len(st) < 2 or not all(32 <= ord(c) < 127 or c in "\n\r\t" for c in st):
        return False
    prev = le.read(t - 1, 1)
    return prev in (b"\0", b"")

_THUNK = {}
def unthunk(le, t):
    """A target that is only `jmp f` (a thunk such as thunk_FUN_00033e06) stands for f."""
    if not isinstance(t, int) or not (0x10000 <= t < CODE_END):
        return t
    if t not in _THUNK:
        i = next(MD.disasm(le.read(t, 8), t, 1), None)
        _THUNK[t] = i.operands[0].imm if (i is not None and i.mnemonic == "jmp" and i.operands and i.operands[0].type == capstone.x86.X86_OP_IMM) else t
    return _THUNK[t]

_GEX = {}
def names_globals_exact(names):
    if not _GEX:
        _GEX["s"] = set(names.gstart)
    return _GEX["s"]

def fingerprint_mine(text, fixups, funcs, off, end, names, fva):
    """fva: the module's function names -> original VA (its index rows)."""
    calls, globs, anon, unresolved = [], collections.Counter(), 0, []
    starts = [o for o, _ in funcs]
    def off_va(t):
        k = bisect.bisect_right(starts, t) - 1
        fv = fva.get(funcs[k][1]) if k >= 0 else None
        return fv + (t - funcs[k][0]) if fv is not None else None
    def seg_code(p, fxe):
        """A fixup relative to this object's own _TEXT: the target offset is in the location bytes (+ displacement) -> VA."""
        if fxe[0] == "seg" and fxe[2] == "_TEXT":
            return off_va(int.from_bytes(text[p:p + 4], "little") + fxe[3])
        return None
    for ins in MD.disasm(text[off:end], off):
        if ins.mnemonic == ".byte":
            continue
        fx = [(p, fixups[p]) for p in range(ins.address, ins.address + ins.size) if p in fixups]
        if ins.mnemonic == "call" and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            if fx and fx[0][1][0] == "seg":
                v = seg_code(fx[0][0], fx[0][1])
                calls.append(v if v is not None else "?")
                continue
            if fx and fx[0][1][0] == "ext":
                symbol = fx[0][1][1]
                v = names.va(symbol)
                if v in names.helpers or (v is None and base_name(symbol).startswith("__")):
                    continue
                calls.append("crt" if v is not None and v >= RT_LO else (v if v is not None else symbol))
                if v is None: unresolved.append(symbol)
            else:
                t = ins.operands[0].imm
                k = bisect.bisect_right(starts, t) - 1          # a call into this object: the function containing the target, plus the offset
                v = None
                if k >= 0:
                    fv = fva.get(funcs[k][1])
                    v = fv + (t - funcs[k][0]) if fv is not None else None
                calls.append(v if v is not None else "?")
            continue
        for p, fxe in fx:
            kind, sym = fxe[0], fxe[1]
            v = seg_code(p, fxe)
            if kind != "ext" and v is None:
                anon += 1
                continue
            if v is None:
                v = names.va(sym)
            if v is None:
                unresolved.append(sym); continue
            if ins.mnemonic == "call":
                calls.append(("ind", v))
            elif v < CODE_END:
                own = fva.get(next((n for o, n in funcs if o == off), None))
                if ins.mnemonic in ("push", "mov") and not (own is not None and own <= v < own + (end - off)):
                    calls.append(("addr", v))
            else:
                addend = int.from_bytes(text[p:p + 4], "little") + fxe[3] if kind == "ext" else 0
                globs[(v + addend) & 0xffffffff] += 1     # Watcom keeps a field offset in the location bytes
    return calls, globs, anon, unresolved

def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("modules", nargs="*")
    ap.add_argument("--tsv", default=str(R / "build/w10/semantic.tsv"))
    ap.add_argument("--show")
    ap.add_argument("--diffs", action="store_true", help="print the calls and globals that differ, by name")
    args = ap.parse_args()
    args.report = None
    modules = V.select_modules(ap, argparse.Namespace(modules=args.modules, show=None))
    le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL"))
    sizes = {int(l.split("\t")[0], 16): int(l.split("\t")[1]) for l in (R / "build/dos/funcs.tsv").read_text().splitlines()}
    sims = {}
    mr = R / "build/w10/match_rows.tsv"
    if mr.exists():
        for l in mr.read_text("utf-8").splitlines()[1:]:
            q = l.split("\t"); sims[int(q[2], 16)] = float(q[4])
    names = Names()
    rows = []; stat = collections.Counter()
    with tempfile.TemporaryDirectory(prefix="sem_", dir=R / "build/w10") as tmp:
        obj = pathlib.Path(tmp) / "m.obj"
        for f, fnames in modules.items():
            obj.unlink(missing_ok=True)
            ok, _ = V.compile_obj(R / "trek" / f, obj)
            if not ok or not obj.exists():
                stat["compile-error"] += len(fnames); continue
            text, fixups = omf(obj)
            fl = V.omf_publics(obj) if f.endswith(".asm") else V.disasm_funcs(obj)
            for k, (off, nm) in enumerate(fl):
                if nm not in fnames:
                    continue
                va = fnames[nm]
                nxt = [o for o, _ in fl[k + 1:] if o > off]
                end = nxt[0] if nxt else len(text)
                if f.endswith(".asm"):
                    end = min(end, off + sizes.get(va, 0))      # data and unlisted code between two procedures
                oc, og, oa = fingerprint_orig(le, names, va, sizes.get(va, 0))
                mc, mg, ma, unres = fingerprint_mine(text, fixups, fl, off, end, names, fnames)
                oc = [unthunk(le, c) for c in oc]; mc = [unthunk(le, c) for c in mc]
                calls_ok = oc == mc
                extra_m = mg - og; extra_o = og - mg
                globs_ok = not extra_m and sum(extra_o.values()) <= ma   # a global the module defines itself is an anonymous segment fixup here
                if not globs_ok and set(og) | set() >= set(mg) and set(mg) >= set(og) - set():
                    gkind = "counts" if set(og) == set(mg) else "globals"
                else:
                    gkind = "globals"
                if not calls_ok and sorted(map(str, oc)) == sorted(map(str, mc)):
                    ckind = "order"
                else:
                    ckind = "calls"
                verdict = "same" if calls_ok and globs_ok else (ckind if globs_ok else (gkind if calls_ok else ckind + "+" + gkind))
                if unres and verdict != "same":
                    verdict += "?"                  # a trek symbol did not resolve to an address: may be a naming gap, not a bug
                stat[verdict] += 1
                sim = sims.get(va, -1)
                rows.append((f, nm, va, sizes.get(va, 0), sim, verdict, len(oc), len(mc), sum(og.values()), sum(mg.values()), oa, ma, " ".join(unres[:4])))
                if args.diffs and verdict != "same":
                    def nam(c):
                        k = c if isinstance(c, int) else c[1] if isinstance(c, tuple) else None
                        n = next((x for x, a in names.by_name.items() if a == k), "")
                        return ("%x %s" % (k, n)).strip() if k is not None else str(c)
                    import difflib
                    a = [nam(c) for c in oc]; b2 = [nam(c) for c in mc]; print("%s %s %x %.4f %s" % (f, nm, va, sim, verdict))
                    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b2, autojunk=False).get_opcodes():
                        if op != "equal": print("     calls original %s | trek %s" % (a[i1:i2], b2[j1:j2]))
                    if extra_m or extra_o: print("     globals original", [nam(k) for k in extra_o][:6], "| trek", [nam(k) for k in extra_m][:6], "| anonymous", oa, ma)
                if args.show == nm:
                    fmt = lambda c: [("%x" % x) if isinstance(x, int) else (x if isinstance(x, str) else "%s:%x" % x) for x in c]
                    print("orig calls", fmt(oc)); print("mine calls", fmt(mc))
                    print("orig globals", {("%x" % k): v for k, v in og.items()}); print("mine globals", {("%x" % k): v for k, v in mg.items()})
                    print("anon", oa, ma, "unresolved", unres)
    pathlib.Path(args.tsv).write_text("file\tname\tva\tsize\tsimilarity\tverdict\tcalls_orig\tcalls_mine\tglobals_orig\tglobals_mine\tanon_orig\tanon_mine\tunresolved\n"
                                      + "".join("%s\t%s\t%x\t%d\t%.4f\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n" % r for r in rows), "utf-8")
    by = collections.defaultdict(lambda: collections.Counter())
    for r in rows:
        band = "exact" if r[4] >= 0.9999 else ("close" if r[4] >= 0.9 else "differs")
        by[band][r[5]] += 1; by[band]["bytes_" + r[5]] += r[3]
    for band in ("exact", "close", "differs"):
        c = by[band]
        print("%-8s " % band + "  ".join("%s %d (%d B)" % (k, c[k], c["bytes_" + k]) for k in sorted({r[5] for r in rows}, key=lambda v: (v != "same", "?" in v, v)) if c[k]))
    print("wrote", args.tsv)

if __name__ == "__main__":
    main()
