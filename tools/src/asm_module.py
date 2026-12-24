"""Rebuild a hand-written assembly module of STTNG.OVL as Watcom WASM source that assembles to the original bytes.

Some of the game's code never came from the C++ compiler: VESA bank switching, the mouse and keyboard handlers, palette writes, the DPMI
calls and the span blitters (0x329b0-0x36e53) use register arguments, `pushad`, segment registers, `int`, `loop` and carry-flag returns, and
their frames are set up `push ebp` first, which Watcom's C++ never does.  No C source compiles to them, so src/ keeps them as assembly for
the MS-DOS target (`#ifdef PLATFORM_DOS` territory: the SDL target implements the same entry points in the platform layer).

The generator disassembles the range (capstone), writes one MASM-syntax line per instruction with symbols for every relocated operand
(functions by their src/ names, data by tools/re/tables/globals_ghidra.tsv names, addresses inside the module as local labels), assembles it with
the vendored wasm.exe and compares every instruction with the original.  An instruction whose encoding the assembler chooses differently
(operand order of `xchg`, prefix order, short/near branch forms) is written as `db` bytes with the instruction kept as a comment, and the
loop repeats until the object matches byte for byte (relocations masked).

  python tools/src/asm_module.py [--start 329b0 --end 36e54] [--out src/lib/lowlevel.asm] [--index]
`--index` also lists the module's functions in src/MERGED.tsv (the drafter then skips them).   Evidence tag: [asm]."""
import argparse, os, pathlib, re, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[2]
sys.path[:0] = [str(R / "tools"), str(R / "tools/re"), str(R / "tools/src")]
import capstone, le_loader, verify_trek as V

W = R / "vendor/WATCOM10a"
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); MD.detail = True
STRING_OPS = re.compile(r"^(rep |repne |repe )?(lods|stos|movs|scas|cmps|ins|outs)[bwd]$")
BRANCH = re.compile(r"^(j\w+|loop\w*|jecxz|call)$")

def hexnum(v):
    """MASM hex literal."""
    if v < 0:
        return "-" + hexnum(-v)
    if v < 10:
        return str(v)
    s = "%xh" % v
    return "0" + s if s[0] in "abcdef" else s

def names():
    """VA -> name: tools/re/labels.txt, then tools/re/tables/labels.tsv (when it is a usable, unique name), then FUN_<va>."""
    out, seen = {}, {}
    for l in (R / "tools/re/tables/labels.tsv").read_text("utf-8").splitlines()[1:]:
        p = l.split("\t")
        if len(p) > 2 and re.fullmatch(r"[A-Za-z_]\w*", p[2]):
            seen.setdefault(p[2], []).append(int(p[0], 16))
    for nm, vas in seen.items():
        if len(vas) == 1 and not re.fullmatch(r"(CARRY|SCARRY|SBORROW|CONCAT|SUB|ZEXT|SEXT)\d*", nm):
            out[vas[0]] = nm
    for l in (R / "tools/re/labels.txt").read_text("utf-8").splitlines():
        m = re.match(r"^([0-9a-f]+)\s+(\w+)", l)
        if m:
            out[int(m.group(1), 16)] = m.group(2)
    return out

def notes():
    """VA -> description: the comment of the function's tools/re/labels.txt line (written above it in the module)."""
    out = {}
    for l in (R / "tools/re/labels.txt").read_text("utf-8").splitlines():
        m = re.match(r"^([0-9a-f]+)\s+\w+\s+#\s*(.+)$", l)
        if m:
            out[int(m.group(1), 16)] = m.group(2).strip()
    return out

def data_names():
    out = {}
    for l in (R / "tools/re/tables/globals_ghidra.tsv").read_text("utf-8").splitlines():
        p = l.split("\t")
        if len(p) > 1 and re.fullmatch(r"[A-Za-z_]\w*", p[1]):
            out[int(p[0], 16)] = p[1]
    for m in re.finditer(r"^([0-9a-fA-F]+)\s+([A-Za-z_]\w*)", (R / "tools/src/globals.txt").read_text("utf-8"), re.M):   # our names win
        out[int(m[1], 16)] = m[2]
    return out

# The original was assembled with MASM/TASM: a register-to-register ALU op uses the `op reg, r/m` opcode (8B /r for `mov ebp,esp`); WASM
# emits the `op r/m, reg` form (89 /r).  These macros write the original's form with readable operands: `mov_r ebp, esp`.
MASM_RR = {"mov": (0x8b, 0x8a), "add": (0x03, 0x02), "or": (0x0b, 0x0a), "adc": (0x13, 0x12), "sbb": (0x1b, 0x1a),
           "and": (0x23, 0x22), "sub": (0x2b, 0x2a), "xor": (0x33, 0x32), "cmp": (0x3b, 0x3a)}
REGS = {32: "eax ecx edx ebx esp ebp esi edi".split(), 16: "ax cx dx bx sp bp si di".split(), 8: "al cl dl bl ah ch dh bh".split()}

def macro_defs():
    out = [";; register numbers for the MASM-form macros"]
    for w, names in REGS.items():
        out += ["R_%-4s EQU %d" % (n, k) for k, n in enumerate(names)]
    out.append(";; `<op>_r dst, src`: `op dst, src` in the original assembler's encoding (op reg, r/m); 16 and 8 suffixes for the narrow forms")
    for mn, (o32, o8) in MASM_RR.items():
        out += ["%s_r MACRO d, s" % mn, "        db      %s, 0c0h + R_&d*8 + R_&s" % hexnum(o32), "ENDM",
                "%s_r16 MACRO d, s" % mn, "        db      66h, %s, 0c0h + R_&d*8 + R_&s" % hexnum(o32), "ENDM",
                "%s_r8 MACRO d, s" % mn, "        db      %s, 0c0h + R_&d*8 + R_&s" % hexnum(o8), "ENDM"]
    return out

def masm_form(i):
    """`mov_r ebp, esp` when i is a reg,reg ALU op encoded in the MASM direction, else None."""
    if i.mnemonic not in MASM_RR or len(i.operands) != 2 or any(o.type != capstone.x86.X86_OP_REG for o in i.operands):
        return None
    b = bytes(i.bytes); pre = b[:1] == b"\x66"; core = b[1:] if pre else b
    o32, o8 = MASM_RR[i.mnemonic]
    if len(core) != 2 or core[0] not in (o32, o8) or core[1] < 0xc0:
        return None
    d, s_ = i.reg_name(i.operands[0].reg), i.reg_name(i.operands[1].reg)
    suf = "8" if core[0] == o8 else ("16" if pre else "")
    if (core[1] >> 3) & 7 != REGS[int(suf or 32)].index(d) or core[1] & 7 != REGS[int(suf or 32)].index(s_):
        return None
    return "%-7s %s, %s" % (i.mnemonic + "_r" + suf, d, s_)

class Module:
    def __init__(self, le, start, end):
        self.le, self.start, self.end = le, start, end
        self.code = le.read(start, end - start)
        self.fix = {a: t for a, t in le.fix.items() if start <= a < end}
        self.fnames, self.dnames, self.notes = names(), data_names(), notes()
        self.file, self.brief = "lowlevel.asm", "Hand-written assembly of STTNG.OVL"
        rows = [l.split("\t") for l in (R / "tools/re/tables/funcs.tsv").read_text().splitlines()]
        self.funcs = sorted((int(r[0], 16), int(r[1])) for r in rows if start <= int(r[0], 16) < end)
        self.ins = {}                                  # va -> capstone instruction (None: data byte run)
        self.order = []                                # [(va, size, kind)] kind: 'i' instruction, 'd' data
        covered = set()
        for va, sz in self.funcs:
            for i in MD.disasm(le.read(va, sz), va):
                if i.address + i.size > va + sz:
                    break
                self.ins[i.address] = i
                covered.update(range(i.address, i.address + i.size))
        a = start
        while a < end:
            if a in self.ins:
                self.order.append((a, self.ins[a].size, "i")); a += self.ins[a].size
            else:
                b = a
                while b < end and b not in self.ins:
                    b += 1
                self.order.append((a, b - a, "d")); a = b
        self.boundaries = {a for a, _, _ in self.order}
        self.labels, self.externs = {}, {}             # va -> local label;  name -> 'NEAR' / 'BYTE'
        for va, _ in self.funcs:
            self.labels[va] = self.fnames.get(va, "FUN_%08x" % va)

    # --- symbols -------------------------------------------------------------------------------------------------
    def sym(self, t, code_hint=False):
        """Symbolic expression for absolute address t."""
        if self.start <= t < self.end:
            if t in self.labels:
                return self.labels[t]
            if t in self.boundaries:
                self.labels[t] = "L%x" % t
                return self.labels[t]
            # inside an instruction or data run: split data runs at t, else address it from the instruction start
            for k, (a, n, kind) in enumerate(self.order):
                if a < t < a + n:
                    if kind == "d":
                        self.order[k:k + 1] = [(a, t - a, "d"), (t, a + n - t, "d")]
                        self.boundaries.add(t)
                        self.labels[t] = "L%x" % t
                        return self.labels[t]
                    return "%s+%d" % (self.sym(a), t - a)
        if t in self.fnames and t < 0xf0000:
            nm = self.fnames[t]; self.externs[nm] = "NEAR"; return nm
        if t in self.dnames:
            nm = self.dnames[t]; self.externs[nm] = "BYTE"; return nm
        nm = ("FUN_%08x" if (t < 0xf0000 and code_hint) else "DAT_%08x") % t
        self.externs[nm] = "NEAR" if nm.startswith("FUN") else "BYTE"
        return nm

    # --- one instruction -------------------------------------------------------------------------------------------
    def render(self, i):
        mn = i.mnemonic
        mn = {"pushal": "pushad", "popal": "popad", "pushfd": "pushfd", "iretd": "iretd"}.get(mn, mn)
        if STRING_OPS.match(mn):
            return mn
        fx = {a - i.address: t for a, t in self.fix.items() if i.address <= a < i.address + i.size}
        if BRANCH.match(mn) and i.operands and i.operands[0].type == capstone.x86.X86_OP_IMM:
            t = i.operands[0].imm
            s = self.sym(t, code_hint=True)
            if mn == "call":
                return "call    " + s
            if i.size == 2 and mn.startswith("j"):
                return "%-7s short %s" % (mn, s)
            return "%-7s %s" % (mn, s)
        ops = []
        for o in i.operands:
            if o.type == capstone.x86.X86_OP_REG:
                ops.append(i.reg_name(o.reg))
            elif o.type == capstone.x86.X86_OP_IMM:
                if i.imm_offset in fx:
                    ops.append("offset " + self.sym(fx[i.imm_offset]))
                else:
                    v = o.imm & ((1 << (8 * o.size)) - 1) if o.imm < 0 and mn not in ("push",) else o.imm
                    ops.append(hexnum(v))
            elif o.type == capstone.x86.X86_OP_MEM:
                m = o.mem
                parts = []
                if m.base:
                    parts.append(i.reg_name(m.base))
                if m.index:
                    parts.append("%s*%d" % (i.reg_name(m.index), m.scale) if m.scale > 1 else i.reg_name(m.index))
                disp = None
                if i.disp_offset in fx and i.disp_size == 4:
                    disp = self.sym(fx[i.disp_offset])
                    if fx[i.disp_offset] != (m.disp & 0xffffffff):        # the relocated displacement carries an addend
                        disp = "%s+%s" % (disp, hexnum(((m.disp & 0xffffffff) - fx[i.disp_offset]) & 0xffffffff))
                elif m.disp or not parts:
                    disp = hexnum(m.disp)
                seg = i.reg_name(m.segment) + ":" if m.segment else ""
                size = {1: "byte", 2: "word", 4: "dword", 6: "fword", 8: "qword", 10: "tbyte"}.get(o.size, "")
                if not parts and disp and not seg and not (i.disp_offset in fx):
                    seg = "ds:"                                         # MASM reads a bare [number] as an immediate
                inner = "+".join(parts + ([disp] if disp else []))
                inner = inner.replace("+-", "-")
                ops.append("%s%s[%s]" % ((size + " ptr ") if size and mn not in ("lea",) else "", seg, inner))
        if mn in ("jmp", "call") and i.operands and i.operands[0].type == capstone.x86.X86_OP_MEM and i.operands[0].size == 6:
            mn = mn                                                     # far indirect: `jmp fword ptr ...`
        return ("%-7s %s" % (mn, ", ".join(ops))).rstrip()

    def as_db(self, a, n):
        """Bytes a..a+n as db/dd, relocated dwords as `dd SYM`."""
        out, k, run = [], 0, []
        while k < n:
            if a + k in self.fix:
                if run: out.append("db      " + ",".join(hexnum(b) for b in run)); run = []
                out.append("dd      " + self.sym(self.fix[a + k])); k += 4
            else:
                run.append(self.code[a + k - self.start]); k += 1
                if len(run) == 16:
                    out.append("db      " + ",".join(hexnum(b) for b in run)); run = []
        if run:
            out.append("db      " + ",".join(hexnum(b) for b in run))
        return out

    def rel_db(self, i):
        """A branch whose encoding the assembler picks differently: opcode bytes, then the displacement as a label expression."""
        t = i.operands[0].imm
        dsz = 1 if i.size == 2 or i.mnemonic.startswith("loop") or i.mnemonic == "jecxz" else 4
        op = self.code[i.address - self.start: i.address + i.size - dsz - self.start]
        s = self.sym(t, code_hint=True)
        if not (self.start <= t < self.end):
            return None                                                  # external rel32: keep the mnemonic form
        return ["db      " + ",".join(hexnum(b) for b in op), ("db      " if dsz == 1 else "dd      ") + "%s-$-%d" % (s, dsz)]

    # --- the whole source -------------------------------------------------------------------------------------------
    def source(self, raw):
        self._body(raw)                                 # first pass: forward references create their labels
        return self._body(raw)

    def _body(self, raw):
        body = []
        for a, n, kind in self.order:
            if a in self.labels and not self.labels[a].startswith("L"):
                body.append("")
                body.append(";; %s  (DOS VA 0x%x, %d bytes)" % (self.labels[a], a, dict(self.funcs).get(a, 0)))
                if a in self.notes:
                    body.append(";; " + self.notes[a])
            lab = self.labels.get(a)
            if kind == "d":
                lines = self.as_db(a, n)
                cmt = ""
            elif a in raw:
                i = self.ins[a]
                mf = masm_form(i)
                lines = [mf] if mf else ((self.rel_db(i) if BRANCH.match(i.mnemonic) and i.operands and i.operands[0].type == capstone.x86.X86_OP_IMM else None)
                                         or self.as_db(a, n))
                cmt = "" if mf else "; %s %s" % (i.mnemonic, i.op_str)
            else:
                lines = [self.render(self.ins[a])]
                cmt = ""
            for k, l in enumerate(lines):
                pre = (lab + ":") if (k == 0 and lab) else ""
                body.append("%-15s %s%s" % (pre, l, ("   " + cmt) if (k == 0 and cmt) else ""))
        pubs = [self.labels[va] for va, _ in self.funcs]
        ext = ["                EXTRN   %s:%s" % (n, t) for n, t in sorted(self.externs.items()) if n not in pubs]
        head = [";; @file " + self.file,
                ";; %s, DOS VA 0x%x-0x%x (generated by tools/src/asm_module.py; names and notes from tools/re/labels.txt)." % (self.brief, self.start, self.end - 1),
                ";; MS-DOS target only: the SDL target implements these entry points in its platform layer.",
                ";; `<op>_r` macros: register-to-register ops in the original's MASM/TASM encoding. Lines written as db are other instructions WASM",
                ";; encodes differently (prefix order, operand order of xchg, branch forms); the instruction is in the comment.",
                ".586p", ""] + macro_defs() + [""] + ext + ["",
                "DGROUP          GROUP   _DATA",
                "_TEXT           SEGMENT DWORD PUBLIC USE32 'CODE'",
                "                ASSUME  CS:_TEXT, DS:DGROUP, SS:DGROUP"] + ["                PUBLIC  %s" % p for p in pubs]
        tail = ["_TEXT           ENDS", "_DATA           SEGMENT DWORD PUBLIC USE32 'DATA'", "_DATA           ENDS", "                END", ""]
        return "\n".join(head + body + tail)

def assemble(src, obj):
    env = dict(os.environ, WATCOM=str(W)); env["PATH"] = str(W / "binnt") + os.pathsep + env["PATH"]
    p = subprocess.run([str(W / "binnt/wasm.exe"), "-zq", "-5pr", "-fo=" + str(obj), str(src)], env=env, capture_output=True, text=True)
    return p.returncode == 0 and obj.exists(), p.stdout + p.stderr

def build(le, start, end, out, max_rounds=400, brief=None):
    mod = Module(le, start, end)
    raw = set()
    mod.file = out.name
    # a relocated memory operand under a cs: override: WASM takes the fixup frame from ASSUME CS:_TEXT, so the linker resolves the
    # address relative to the code object (0x10000 off in the flat model) although the bytes compare equal.  Write those as bytes
    # with a `dd symbol`, whose fixup uses the FLAT frame.
    for a, n, kind in mod.order:
        if kind == "i" and "cs:" in mod.ins[a].op_str and any(a <= f < a + n for f in mod.fix):
            raw.add(a)
    if brief:
        mod.brief = brief
    obj = R / "build/w10/asm" / (out.stem + ".obj"); obj.parent.mkdir(parents=True, exist_ok=True)
    for rnd in range(max_rounds):
        text = mod.source(raw)
        out.write_text(text, "utf-8", newline="\n")
        obj.unlink(missing_ok=True)
        ok, log = assemble(out, obj)
        if not ok:
            # assembler errors: the line numbers name instructions to write as bytes
            lines = text.split("\n")
            bad = set()
            for m in re.finditer(r"\((\d+)\):\s*Error", log):
                ln = int(m.group(1)) - 1
                mm = re.match(r"^(\S*)\s", lines[ln]) if ln < len(lines) else None
                bad.add(ln)
            hit = False
            for ln in bad:                                  # map a source line back to its instruction by rendering order
                va = line_va(mod, raw, ln)
                if va is not None and va not in raw:
                    raw.add(va); hit = True
            if not hit:
                sys.exit("wasm failed:\n" + log[:2000])
            continue
        mine, mask = V.omf_text(obj)
        orig = mod.code
        ofix = {p for f in mod.fix for p in range(f - start, f - start + 4)}
        newraw, oo = set(), 0          # walk both streams in step: the object's own instruction lengths keep them aligned after a difference
        for a, n, kind in mod.order:
            if kind != "i" or a in raw:
                oo += n
                continue
            d = next(MD.disasm(bytes(mine[oo:oo + 16]), 0), None)
            ln = d.size if d else 1
            o = a - start
            i = mod.ins[a]
            rel = set()
            if BRANCH.match(i.mnemonic) and i.operands and i.operands[0].type == capstone.x86.X86_OP_IMM:
                dsz = 1 if (n == 2 or i.mnemonic.startswith("loop") or i.mnemonic == "jecxz") else 4
                rel = set(range(n - dsz, n))          # the displacement follows from the layout; only the opcode and length are the encoding
            if ln != n or any(k not in rel and mine[oo + k] != orig[o + k] and (oo + k) not in mask and (o + k) not in ofix for k in range(n)):
                newraw.add(a)
            oo += ln
        if not newraw:
            print("%s: %d instructions, %d written as bytes, %d rounds -> %s" % (out.name, sum(1 for x in mod.order if x[2] == "i"), len(raw), rnd + 1, out))
            return mod, raw
        raw |= newraw
    sys.exit("did not converge")

def line_va(mod, raw, ln):
    """The instruction VA of source line ln (by regenerating with markers)."""
    text = mod.source(raw).split("\n")
    # find the nearest function or label header above, then count instructions
    lab_re = re.compile(r"^(\w+):")
    target = None
    for k in range(ln, -1, -1):
        m = lab_re.match(text[k])
        if m:
            target = m.group(1); start_line = k; break
    if target is None:
        return None
    va = next((a for a, n in mod.labels.items() if n == target), None)
    if va is None:
        return None
    # walk mod.order from va, counting emitted lines
    idx = [a for a, _, _ in mod.order].index(va)
    k = start_line
    while idx < len(mod.order):
        a, n, kind = mod.order[idx]
        nl = len(mod.as_db(a, n)) if (kind == "d" or a in raw) else 1
        if a in raw and kind == "i":
            i = mod.ins[a]
            r = mod.rel_db(i) if BRANCH.match(i.mnemonic) and i.operands and i.operands[0].type == capstone.x86.X86_OP_IMM else None
            nl = len(r) if r else nl
        # skip comment/blank header lines of a function
        while text[k].startswith(";;") or not text[k].strip():
            k += 1
        if k <= ln < k + nl:
            return a if kind == "i" else None
        k += nl
        idx += 1
    return None

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--start", default="329b0"); ap.add_argument("--end", default="36e54")
    ap.add_argument("--out", default="src/lib/lowlevel.asm")
    ap.add_argument("--index", action="store_true")
    ap.add_argument("--brief", help="one line for the file header (default: Hand-written assembly of STTNG.OVL)")
    a = ap.parse_args()
    le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL"))
    out = R / a.out
    mod, raw = build(le, int(a.start, 16), int(a.end, 16), out, brief=a.brief)
    if a.index:
        p = R / "src/MERGED.tsv"
        rows = p.read_text("utf-8").splitlines()
        rel = out.relative_to(R / "src").as_posix()
        have = {r.split("\t")[0] for r in rows[1:]}
        for va, _ in mod.funcs:
            if "%x" % va not in have:
                rows.append("%x\t%s\t%s\t" % (va, mod.labels[va], rel))
        p.write_text("\n".join(rows) + "\n", "utf-8", newline="\n")

if __name__ == "__main__":
    main()
