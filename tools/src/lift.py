"""Lift one original STTNG.OVL function to compact pseudo-C that keeps the source shape of Watcom -od code.

  python tools/src/lift.py VA|NAME [VA|NAME ...] [--file trek-file] [--regs]
Every store, call and branch of the original is one line; expressions are folded through the registers. Notation:
  aN argument N (word slots from 1), vXX local at [ebp-XX], (s8)/(s16) movsx, (u8)/(u16) zero-extended byte/word loads,
  .b/.w after an lvalue: byte/word access, `x++` old value loaded first, `++x` bare inc, `<u` unsigned comparison.
  `if (c) ... else L` prints the condition that falls through; the jump goes to L.  `sar x 16` of a dword at p+n is a short at p+n+2.   [asm]"""
import argparse, pathlib, re, struct, sys
R = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(R / "tools/re")); sys.path.insert(0, str(R / "tools/src"))
import le_loader, capstone
from capstone import x86 as X

FULL = {}
for a, b in (("eax", "ax al ah"), ("ebx", "bx bl bh"), ("ecx", "cx cl ch"), ("edx", "dx dl dh"), ("esi", "si"), ("edi", "di"), ("ebp", "bp"), ("esp", "sp")):
    FULL[a] = a
    for s in b.split(): FULL[s] = a
JF = {"je": ("!=", ""), "jne": ("==", ""), "jl": (">=", ""), "jge": ("<", ""), "jle": (">", ""), "jg": ("<=", ""),
      "jb": (">=", "u"), "jae": ("<", "u"), "jbe": (">", "u"), "ja": ("<=", "u"), "js": (">=0", ""), "jns": ("<0", "")}
JT = {"je": ("==", ""), "jne": ("!=", ""), "jl": ("<", ""), "jge": (">=", ""), "jle": ("<=", ""), "jg": (">", ""),
      "jb": ("<", "u"), "jae": (">=", "u"), "jbe": ("<=", "u"), "ja": (">", "u")}

class Ctx:
    def __init__(s):
        s.le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL")); s.fix = set(s.le.fix)
        s.nm = {}; s.size = {}; s.src = {}
        for f in ("tools/re/tables/funcs.tsv", "tools/src/extra_funcs.tsv"):
            for l in (R / f).read_text().splitlines():
                if l.strip() and not l.startswith("#"):
                    p = l.split("\t")
                    if int(p[1]): s.size[int(p[0], 16)] = int(p[1])
                    if f.startswith("build"): s.nm[int(p[0], 16)] = p[2]
        for l in (R / "src/MERGED.tsv").read_text("utf-8").splitlines()[1:]:
            if l.strip():
                p = l.split("\t"); s.nm[int(p[0], 16)] = p[1]; s.src[int(p[0], 16)] = p[2]
        s.gl = {}
        for l in (R / "tools/re/tables/globals_ghidra.tsv").read_text("utf-8", "replace").splitlines():
            p = l.split("\t"); s.gl[int(p[0], 16)] = p[1]
        s.byname = {v: k for k, v in s.nm.items()}
    def sym(s, v):
        if v in s.nm: return s.nm[v]
        d = s.le.read(v, 200).split(b"\0")[0] if s.le.obj_of(v) is not None else b""
        if len(d) > 2 and all(32 <= c < 127 or c in (10, 13, 9) for c in d): return '"' + d.decode("latin1").replace("\n", "\\n").replace("\r", "\\r") + '"'
        return s.gl.get(v, f"DAT_{v:08x}") if not s.gl.get(v, "").startswith(("s_", "switchdata")) else f"DAT_{v:08x}"

def num(v):
    v &= 0xffffffff
    if v >= 0xffff0000: v -= 1 << 32
    return str(v) if -10 < v < 10 else hex(v)

def lift(c, va, regs=False):
    size = c.size[va]; raw = c.le.read(va, size)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True; md.skipdata = True
    ins = []; tables = {}; lim = va + size; a = va
    I = list(md.disasm(raw, va))
    # jump tables: `jmp cs:[reg*4+T]`
    for x in I:
        if x.id and x.mnemonic == "jmp" and x.operands[0].type == X.X86_OP_MEM and x.operands[0].mem.disp:
            t = x.operands[0].mem.disp & 0xffffffff; n = 0; L = []
            while True:
                v = struct.unpack("<I", c.le.read(t + 4 * n, 4))[0]
                if not (va <= v < va + size) or (t + 4 * n) not in c.fix: break
                L.append(v); n += 1
            tables[t] = L
    # re-disassemble around tables that lie inside the function
    code = []; a = va; ts = sorted(t for t in tables if va <= t < lim)
    while a < lim:
        nt = next((t for t in ts if t >= a), None)
        if nt == a: a += 4 * len(tables[nt]); ts.remove(nt); continue
        end = nt if nt else lim
        for x in md.disasm(c.le.read(a, end - a), a): code.append(x)
        a = end
    ebpframe = any(x.id and x.mnemonic == "mov" and x.op_str == "ebp, esp" for x in code[:8])
    npush = 0
    for x in code[:8]:
        if x.id and x.mnemonic == "push" and x.op_str in ("ebx", "esi", "edi", "ebp", "ecx", "edx"): npush += 1
        else: break
    base = 4 * npush + 4 if ebpframe else 0x14
    labels = set()
    for x in code:
        if x.id and x.mnemonic[0] == "j" and x.operands and x.operands[0].type == X.X86_OP_IMM: labels.add(x.operands[0].imm & 0xffffffff)
    for L in tables.values(): labels.update(L)
    r = {k: k for k in ("eax", "ebx", "ecx", "edx", "esi", "edi")}; r.update(ebp="ebp", esp="esp")
    out = []; stack = []; fp = []; cmpv = None; pend = [None]; frame = [0]; tmpn = [0]; nsave = [0]
    P = lambda e: e if re.fullmatch(r"[\w.\"\\:]+|\w+\(.*\)|\*?\(.*\)", e) and e.count("(") <= 1 else f"({e})"
    def flush():
        if pend[0]: out.append("  " + pend[0] + ";"); pend[0] = None
    def use(e):
        if pend[0] and pend[0] in e: pend[0] = None
        return e
    def wsuf(sz): return {1: ".b", 2: ".w", 4: "", 8: ".d", 10: ".t"}.get(sz, "")
    def addr(x, m):
        d = m.disp & 0xffffffff
        parts = []
        if m.base and x.reg_name(m.base) == "esp" and not ebpframe and not m.index:
            o = d - 4 * len(stack) - frame[0] - 4 * npush - 4
            if o >= 0: return f"a{o // 4 + 1}" + (f"+{o % 4}" if o % 4 else ""), True
            return f"s{d - 4 * len(stack):x}", True
        if m.base:
            b = x.reg_name(m.base)
            if b == "ebp" and ebpframe and not m.index:
                sd = d if d < 0x80000000 else d - (1 << 32)
                if sd < 0: return "v%x" % -sd, True
                o = sd - base
                if o >= 0: return f"a{o // 4 + 1}" + (f"+{o % 4}" if o % 4 else ""), True
            if b == "ebp" and ebpframe:
                sd = d if d < 0x80000000 else d - (1 << 32)
                parts.append("&v%x" % -sd if sd < 0 else "&a%d" % ((sd - base) // 4 + 1)); d = 0
            else: parts.append(use(P(r[b])))
        if m.index and x.reg_name(m.index) == "ebp" and ebpframe:
            sd = d if d < 0x80000000 else d - (1 << 32)
            parts.append("&v%x" % -sd if sd < 0 else "&a%d" % ((sd - base) // 4 + 1)); d = 0
        elif m.index:
            i = use(P(r[x.reg_name(m.index)])); parts.append(f"{i}*{m.scale}" if m.scale > 1 else i)
        glob = x.disp_offset and (x.address + x.disp_offset) in c.fix
        if glob and d:
            g = c.sym(d)
            if g[0] == '"': g = c.gl.get(d, f"DAT_{d:08x}"); g = f"DAT_{d:08x}" if g.startswith("s_") else g
            if not parts: return g, True
            parts.insert(0, "&" + g)
        elif d or not parts: 
            parts.append(num(d))
        return "+".join(parts).replace("+-", "-"), False
    def mem(x, o, val=True):
        s, direct = addr(x, o.mem); w = wsuf(o.size)
        return s + w if direct else f"[{s}]{w}"
    def reg(n):
        f = FULL[n]; e = r[f]
        if n == f: return use(e)
        if n[-1] == "h": return use(f"hi8({e})")
        m = re.fullmatch(r"\(u8\)(.+)|\(u16\)(.+)", e)
        if m and ((n[-1] == "l") == bool(m.group(1))): return use(m.group(1) or m.group(2))
        return use(e if e.endswith(wsuf(1 if n[-1] == "l" else 2)) else f"lo{8 if n[-1] == 'l' else 16}({e})")
    def val(x, o):
        if o.type == X.X86_OP_REG:
            return reg(x.reg_name(o.reg))
        if o.type == X.X86_OP_IMM:
            v = o.imm & 0xffffffff
            if x.imm_offset and (x.address + x.imm_offset) in c.fix:
                s = c.sym(v); return s if s[0] == '"' or v in c.nm else "&" + s
            return num(o.imm) if o.size == 4 else hex(v & (0xff if o.size == 1 else 0xffff))
        return mem(x, o)
    def setr(n, e):
        f = FULL[n]
        if pend[0] and f == "eax" and pend[0] not in e: flush()
        if n == f: r[f] = e
        elif n[-1] == "l" and r[f] == "0": r[f] = "(u8)" + e
        elif n[-1] == "h": r[f] = f"{{ah={e}}}"
        elif n[-1] == "l": r[f] = e
        else: r[f] = e
    BIN = {"add": "+", "sub": "-", "and": "&", "or": "|", "xor": "^", "shl": "<<", "sar": ">>", "shr": ">>u", "imul": "*"}
    prev = None; lastw = None
    body = [x for x in code]
    k = 0
    while k < len(body):
        x = body[k]; k += 1
        if x.address in labels:
            flush(); out.append(f"L{x.address & 0xffff:x}:")
        if not x.id: out.append(f"  ?? {x.mnemonic} {x.op_str}"); continue
        m = x.mnemonic; ops = x.operands
        try:
            if m == "push":
                if x.address < va + 6 and ops[0].type == X.X86_OP_REG and (ebpframe or x in code[:npush]): continue
                stack.append(val(x, ops[0]))
            elif m == "pop":
                rn = x.reg_name(ops[0].reg)
                if stack and ebpframe: r[rn] = stack.pop()
            elif m in ("ret", "leave", "nop", "cld", "wait", "fwait") : 
                if m == "ret" and not ebpframe: stack.clear()
                if m == "ret": flush(); out.append(f"  ret  /* eax={r['eax'][:70]} */")
            elif m == "mov" and x.op_str in ("ebp, esp", "esp, ebp"): pass
            elif m in ("mov", "movzx", "movsx"):
                s = val(x, ops[1])
                if m == "movsx": s = f"(s{ops[1].size * 8})" + P(re.sub(r"\.[bw]$", "", s) if ops[1].type == X.X86_OP_MEM else s)
                if m == "movzx": s = f"(u{ops[1].size * 8})" + P(re.sub(r"\.[bw]$", "", s) if ops[1].type == X.X86_OP_MEM else s)
                if ops[0].type == X.X86_OP_REG: setr(x.reg_name(ops[0].reg), s)
                else:
                    d = mem(x, ops[0]); u = f"  {d} = {s};"
                    if pend[0]: flush()
                    out.append(u)
                    for q, e in list(r.items()):          # registers still holding the overwritten memory's old value
                        if e == s and ops[1].type == X.X86_OP_REG and len(e) > 14: r[q] = d
                        elif re.search(r"(?<!\w)" + re.escape(d) + r"(?!\w)", e) and q not in ("ebp", "esp"): r[q] = f"old<{e}>"
            elif m == "lea":
                e, d = addr(x, ops[1].mem); setr(x.reg_name(ops[0].reg), "&" + e if d else e)
            elif m in ("inc", "dec"):
                o = "++" if m == "inc" else "--"
                if ops[0].type == X.X86_OP_REG: n = x.reg_name(ops[0].reg); r[FULL[n]] = f"{reg(n)}{'+' if m == 'inc' else '-'}1"
                else:
                    d = mem(x, ops[0]); q = [n for n, e in r.items() if e == d]
                    if q and prev is not None and prev.mnemonic == "mov": 
                        out.append(f"  {d}{o};")
                        for n in q: r[n] = f"{d}{o}"
                    else: out.append(f"  {o}{d};")
            elif m == "neg" or m == "not":
                o = "-" if m == "neg" else "~"
                if ops[0].type == X.X86_OP_REG: n = x.reg_name(ops[0].reg); setr(n, o + P(reg(n)))
                else: d = mem(x, ops[0]); out.append(f"  {d} = {o}{d};  /* in memory */")
            elif m == "xor" and x.op_str in ("eax, eax", "ebx, ebx", "ecx, ecx", "edx, edx", "esi, esi", "edi, edi"):
                setr(x.reg_name(ops[0].reg), "0")
            elif m == "cwde": setr("eax", f"(s16)" + P(r["eax"]))
            elif m == "cbw": setr("eax", f"(s8)" + P(r["eax"]))
            elif m == "cdq": r["edx"] = "sign"
            elif m == "add" and x.op_str.startswith("esp,"):
                n = ops[1].imm // 4
                for _ in range(min(n, len(stack))): stack.pop()
            elif m == "sub" and x.op_str.startswith("esp,"):
                v = ops[1].imm
                if not frame[0]: frame[0] = v; out.append(f"  frame {v:#x}")
                else: stack += ["?"] * (v // 4)
            elif m in BIN and len(ops) >= 2:
                if m == "imul" and len(ops) == 3: setr(x.reg_name(ops[0].reg), f"{P(val(x, ops[1]))}*{num(ops[2].imm)}")
                elif ops[0].type == X.X86_OP_REG:
                    n = x.reg_name(ops[0].reg); l = reg(n); s = val(x, ops[1])
                    if m == "sar" and s in ("0x1f",) : setr(n, "sign"); cmpv = None; prev = x; continue
                    if m == "and" and s == "0xff": e = f"(u8){P(l)}" if not l.startswith("(u8)") else l
                    elif m == "and" and s == "0xffff": e = f"(u16){P(l)}" if not l.startswith("(u16)") else l
                    else:
                        op = BIN[m]
                        e = f"{l}{op}{s}" if op in "+-" and re.fullmatch(r"[\w\[\]+*.()&]+", s) and "-" not in s else f"{P(l)} {op} {P(s)}"
                        e = e.replace("+-", "-")
                    setr(n, e); cmpv = (e, "0")
                else:
                    d = mem(x, ops[0]); s = val(x, ops[1]); flush() if pend[0] and pend[0] not in s else None
                    out.append(f"  {d} {BIN[m]}= {s};"); cmpv = (d, "0")
            elif m in ("idiv", "div"):
                d = val(x, ops[0]); e = P(r["eax"]); u = "" if m == "idiv" else "u"
                r["eax"], r["edx"] = f"{e} /{u} {P(d)}", f"{e} %{u} {P(d)}"
            elif m in ("cmp", "test"):
                l, s = val(x, ops[0]), val(x, ops[1])
                cmpv = (l, "0") if m == "test" and l == s else (f"{l} & {s}", "0") if m == "test" else (l, s)
            elif m == "sahf": pass
            elif m == "call":
                t = ops[0]; f = c.nm.get(t.imm & 0xffffffff, hex(t.imm)) if t.type == X.X86_OP_IMM else f"(*{val(x, t)})"
                n = 0; j = k
                while j < len(body) and j < k + 3 and n == 0:
                    y = body[j]
                    if y.id and y.mnemonic == "add" and y.op_str.startswith("esp,"): n = y.operands[1].imm // 4
                    elif not y.id or y.mnemonic in ("call", "push") : break
                    j += 1
                args = [use(q) for q in reversed(stack[len(stack) - n:])] if n else []
                if pend[0]: flush()
                e = f"{f}({', '.join(args)})"
                if ebpframe: r["eax"] = e; pend[0] = e
                else: tmpn[0] += 1; r["eax"] = f"t{tmpn[0]}"; out.append(f"  t{tmpn[0]} = {e};")   # optimised code keeps results in registers
                r["edx"] = "edx?"; r["ecx"] = "ecx?"
            elif m[0] == "j":
                t = ops[0]
                if m == "jmp":
                    flush()
                    if t.type == X.X86_OP_IMM:
                        y = t.imm & 0xffffffff
                        out.append(f"  goto L{y & 0xffff:x};" if y != body[min(k, len(body) - 1)].address else "  goto next;")
                    else:
                        tb = tables.get(t.mem.disp & 0xffffffff) if t.type == X.X86_OP_MEM else None
                        ix = r.get(x.reg_name(t.mem.index), "?") if tb is not None else val(x, t)
                        out.append(f"  switch ({ix}) " + (" ".join(f"{i}:L{v & 0xffff:x}" for i, v in enumerate(tb)) if tb else ""))
                else:
                    l, s = cmpv or ("flags", "?"); op, u = JF.get(m, (m, ""))
                    if pend[0] and (pend[0] in l or pend[0] in s): pend[0] = None
                    if pend[0]: flush()
                    y = t.imm & 0xffffffff
                    out.append(f"  if ({l} {op}{u} {s}) else L{y & 0xffff:x};")
            elif m.startswith("set"):
                l, s = cmpv or ("flags", "?"); q = JT.get("j" + m[3:], (m, ""))
                setr(x.reg_name(ops[0].reg), f"({l} {q[0]}{q[1]} {s})") if ops[0].type == X.X86_OP_REG else out.append(f"  {mem(x, ops[0])} = {l} {q[0]} {s};")
            elif m in ("fld", "fild"):
                fp.append(("(float)" if m == "fild" else "") + ((mem(x, ops[0]) + (".f" if ops[0].size == 4 and m == "fld" else "")) if ops[0].type == X.X86_OP_MEM else fp[-1 - int(re.search(r"\d", x.op_str).group())]))
                if ops[0].type == X.X86_OP_MEM and any((x.address + q) in c.fix for q in range(x.size)) and not ops[0].mem.base and not ops[0].mem.index and m == "fld":
                    b = c.le.read(ops[0].mem.disp & 0xffffffff, 8)
                    fp[-1] += "{%g}" % (struct.unpack("<f", b[:4])[0] if ops[0].size == 4 else struct.unpack("<d", b)[0])
            elif m in ("fld1", "fldz"): fp.append("1.0" if m == "fld1" else "0.0")
            elif m in ("fst", "fstp", "fistp", "fist"):
                e = fp[-1] if fp else "st0"
                if ops[0].type == X.X86_OP_MEM: out.append(f"  {mem(x, ops[0])}{'.i' if m[1] == 'i' else '.f' if ops[0].size == 4 else ''} = {use(e)};")
                if m.endswith("p") and fp: fp.pop()
            elif m in ("fabs", "fchs", "fsqrt", "fsin", "fcos", "frndint", "fptan", "fpatan"):
                if fp: fp[-1] = f"{m[1:]}({fp[-1]})" if m != "fchs" else f"-({fp[-1]})"
                else: out.append("  " + m)
            elif m == "fxch":
                i = int((re.findall(r"\d", x.op_str) or ["1"])[-1]); fp[-1], fp[-1 - i] = fp[-1 - i], fp[-1]
            elif re.fullmatch(r"fi?(add|sub|mul|div|subr|divr|com|comp|compp|ucom|ucomp|ucompp)p?", m):
                b = re.fullmatch(r"fi?(add|subr|sub|mul|divr|div|u?compp|u?comp|u?com)p?", m).group(1)
                if ops and ops[0].type == X.X86_OP_MEM:
                    s = ("(float)" if m[1] == "i" else "") + mem(x, ops[0]) + (".f" if ops[0].size == 4 and m[1] != "i" else "")
                    if any((x.address + q) in c.fix for q in range(x.size)) and not ops[0].mem.base and not ops[0].mem.index and m[1] != "i":
                        bb = c.le.read(ops[0].mem.disp & 0xffffffff, 8); s += "{%g}" % (struct.unpack("<f", bb[:4])[0] if ops[0].size == 4 else struct.unpack("<d", bb)[0])
                    l = fp[-1]; dst = -1; popit = False
                else:
                    i = int((re.findall(r"\d", x.op_str) or ["1"])[0]); popit = m.endswith("p") and "com" not in m
                    if popit or x.op_str.startswith("st(") and "," in x.op_str and not x.op_str.startswith("st(0)"): l, s, dst = fp[-1 - i], fp[-1], -1 - i
                    else: l, s, dst = fp[-1], fp[-1 - i], -1
                if "com" in b:
                    cmpv = (l, s); 
                    for _ in range(2 if b.endswith("pp") else 1 if b.endswith("p") else 0): fp.pop()
                else:
                    op = {"add": "+", "sub": "-", "mul": "*", "div": "/"}[b[:3]]
                    fp[dst] = f"({s} {op} {l})" if b.endswith("r") else f"({l} {op} {s})"
                    if popit: fp.pop()
            elif m in ("fnstsw", "fstsw"): pass
            elif m.startswith("rep") or m in ("movsd", "movsb", "movsw", "stosd", "stosb", "stosw", "scasb"):
                flush(); out.append(f"  {m} {x.op_str.split(',')[0].split(' ')[0]} edi={r['edi']} esi={r['esi']} ecx={r['ecx']}" + (f" eax={r['eax']}" if "sto" in m or "sca" in m else "") + ";")
            else: flush(); out.append(f"  asm {m} {x.op_str};")
        except (IndexError, KeyError, ValueError) as e:
            out.append(f"  asm {m} {x.op_str};  /* {type(e).__name__} */")
        prev = x
        if regs: out.append(f"      # {x.address:x} {m} {x.op_str} | eax={r['eax']} edx={r['edx']}")
    return out

def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0]); ap.add_argument("funcs", nargs="+"); ap.add_argument("--regs", action="store_true")
    a = ap.parse_args(); c = Ctx()
    for f in a.funcs:
        va = c.byname[f] if f in c.byname else int(f, 16)
        print(f"== {c.nm.get(va)} {va:x} size {c.size[va]} [{c.src.get(va)}]")
        o = lift(c, va, a.regs); j = 0; line = ""
        for l in o:                                            # labels share the line of their first statement
            if l.endswith(":") and l[0] == "L":
                if line: print(line)
                line = l
            elif line: print(line + l[1:]); line = ""
            else: print(l)
        if line: print(line)

if __name__ == "__main__":
    main()
