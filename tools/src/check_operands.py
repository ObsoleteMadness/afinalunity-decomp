"""Check that the exact functions of the linked DOS build refer to the same data and functions as the original.

  python tools/src/check_operands.py            (after tools/build_trek_dos.py and verify_trek.py --report build/w10/rows.tsv; exit code 1 when an operand differs)
verify_trek.py masks the relocated operands, so a global tied to a wrong address, or an index base that moved, still counts as "exact".
Here every fixup of build/dos_link/trek.exe inside an exact function is compared with the original's: data must be at the same address of
the original (by the name and address of the global, tools/src/globals.txt; string literals and constants: the same value), calls and code
pointers must reach the function of the same original address.  The initial value of every global is compared with the original's too."""
import bisect, collections, csv, pathlib, re, struct, sys
R = pathlib.Path(__file__).resolve().parents[2]; sys.path[:0] = [str(R / "tools/re")]
import capstone, le_loader

DATA = 0xF0000

class Image:
    def __init__(self, path):
        self.le = le_loader.LE(str(path)); self.fix = self.le.fix; self.sites = sorted(self.fix)
    def read(self, va, n):
        for o in self.le.objs:
            if o["base"] <= va < o["base"] + len(o["buf"]): return bytes(o["buf"][va - o["base"]:va - o["base"] + n])
        return b""
    def text(self, va): return self.read(va, 400).split(b"\0")[0]

def global_addresses():
    """{name: original address} of the globals: globals.txt, then the comments of the declarations."""
    va = {}
    for l in (R / "tools/src/globals.txt").read_text("utf-8").splitlines():
        if l.strip() and l[0] != "#": a = l.split(); va.setdefault(a[1], int(a[0], 16))
    for p in (R / "src").rglob("*"):
        if p.suffix in (".h", ".cpp", ".c") and p.parent.name not in ("sdl", "tests") and "scummvm" not in p.parts:
            for m in re.finditer(r"extern\s[^;\n(]*?\b(\w+)\s*(?:\[[^\]\n]*\])*\s*;\s*/\*\*?<?\s*(?:DOS\s+)?0x([0-9a-f]{5,6})\b", p.read_text("latin1")):
                va.setdefault(m[1], int(m[2], 16))
    return va

def data_symbols(base):
    """[(address, name)] of the data in the map of the build, in order."""
    out = {}
    for l in (R / "build/dos_link/trek.map").read_text("latin1").splitlines():
        m = re.match(r"^(000[2-9]):([0-9a-f]{8})[+*]?\s+(.+?)\s*$", l)
        if not m or int(m[1]) > len(base): continue
        t = m[3]; k = re.search(r"\(\s*near \*(?:const )?\s*near (\w+)", t) or re.search(r"(\w+)(?:\[[^\]]*\])*$", t)
        if k: out.setdefault(base[int(m[1]) - 1] + int(m[2], 16), k[1])
    return sorted(out.items())

def main():
    old = Image(R / "original/stunity/cd/STTNGINS/STTNG.OVL"); new = Image(R / "build/dos_link/trek.exe")
    base = [o["base"] for o in new.le.objs]
    names = collections.defaultdict(list)
    for l in (R / "build/dos_link/trek.map").read_text("latin1").splitlines():
        m = re.match(r"^0001:([0-9a-f]{8})[+*]?\s+(.+)$", l)
        if not m: continue
        # every name before a "(": a function that returns a function's address has more than one; the bytes decide below
        for n in {x for x in re.findall(r"((?:\w+::)*(?:operator\s*[^\s\w(]+|operator\s*\(\)|~?\w+))\s*\(", m[2])} | {m[2].split()[-1]}:
            names[n.replace("operator ", "operator").strip("*&")].append(base[0] + int(m[1], 16))
    rows = [r for r in csv.DictReader(open(R / "build/w10/rows.tsv"), delimiter="\t") if r["va"] and r["exact"] == "1"]
    def sites(im, a, n): return [s for s in im.sites[bisect.bisect_left(im.sites, a):bisect.bisect_left(im.sites, a + n)]]
    at = {}; lost = []
    for r in rows:
        va = int(r["va"], 16); n = int(r["size"]); b = old.read(va, n); fs = [s - va for s in sites(old, va, n)]
        nm = re.sub(r"#\d+$", "", r["name"]); hit = None
        for c in names.get(nm, []) + names.get(nm.split("::")[-1], []) + names.get("_" + nm, []):
            gs = [s - c for s in sites(new, c, n + 3)][:len(fs)]
            if gs != fs and len(gs) == len(fs) and len(names.get(nm, [])) == 1 and max(abs(f - g) for f, g in zip(fs, gs)) <= 3: hit = c; break   # the padding of a jump table: verify_trek.py has compared the code
            if gs != fs: continue
            x = bytearray(b); y = bytearray(new.read(c, n))
            for f in fs: x[f:f + 4] = y[f:f + 4] = b"\0\0\0\0"
            k = [i for i in range(len(x)) if x[i] != y[i]]
            # what is left may only be the displacements of calls and jumps out of the function
            if len(k) <= 4 * sum(1 for i in x if i in (0xE8, 0xE9)) and all(any(x[j] in (0xE8, 0xE9) or x[j] == 0x0F for j in range(max(0, i - 5), i)) for i in k): hit = c; break
        if hit is None: lost.append(nm)
        else: at[va] = (hit, n, r, list(zip(fs, gs)))
    va_of = global_addresses(); syms = data_symbols(base); starts = [x for x, _ in syms]
    def owner(b):
        """(original address of the global that holds b plus the offset, offset), or None"""
        i = bisect.bisect_right(starts, b) - 1
        return (va_of[syms[i][1]] + b - starts[i], b - starts[i]) if i >= 0 and syms[i][1] in va_of else None
    def same_value(a, b, n):
        if a in old.fix and b in new.fix: return old.text(old.fix[a]) == new.text(new.fix[b]) or (owner(new.fix[b]) or [0])[0] == old.fix[a]
        return old.read(a, n) == new.read(b, n)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True
    def width(va, f):
        """bytes the instruction with the operand at va + f reads there (1 for an address that is only taken)"""
        for k in range(1, 8):
            for x in md.disasm(old.read(va + f - k, 16), 0, 1):
                if x.size >= k + 4 and any(o.type == capstone.x86.X86_OP_MEM for o in x.operands): return next(o.size for o in x.operands if o.type == capstone.x86.X86_OP_MEM)
        return 1
    where = {c: va for va, (c, *_) in at.items()}; named = set(va_of.values()); bad = 0; done = 0; loose = collections.defaultdict(list)
    for va, (c, n, r, fs) in sorted(at.items()):
        for f, e in fs:
            a, b = old.fix[va + f], new.fix[c + e]; done += 1
            if a < DATA:                                             # code: only when both ends are known functions
                ok = b not in where or where[b] == a or a not in at or va <= a < va + n
                if va <= a < va + n: ok = abs(b - c - a + va) <= 3 * (f != e or a - va > f)
                what = "code"
            else:
                ok = b - base[1] == a - DATA or (len(base) > 2 and b >= base[2] and old.text(a) == new.text(b)); what = "data"
                g = owner(b)
                if g and g[0] == a: ok = True
                elif any(old.read(a + 4, 64)) and old.read(a + 4, 64) == new.read(b + 4, 64): ok = True    # an index just before a table of the runtime (isalpha)
                elif g and g[1] == 0 and a in named: ok = False         # both are globals of ours, but not the same one
                elif any(b - a == x - va_of[n] and abs(x - b) < 0x10000 for x, n in syms if n in va_of): ok = True; loose[r["name"]].append(f"+{f:#x} {a:x}/{va_of[syms[bisect.bisect_right(starts, b) - 1][1]]:x}" if g else f"+{f:#x}")    # an index with a constant part
                elif g and g[1] == 0: ok = False                        # another global than the original's
                elif not ok: ok = same_value(a, b, 4) or same_value(a, b, width(va, f))      # a constant of the module
                if not ok and a in old.fix and b in new.fix:                # a table of function pointers of the module
                    k = 0; ok = True
                    while a + k in old.fix and b + k in new.fix:
                        x, y = old.fix[a + k], new.fix[b + k]; ok = ok and (y not in where or where[y] == x); k += 4
            if not ok:
                bad += 1
                seg = max(i for i, x in enumerate(base) if x <= b)
                print(f"{r['file']} {r['name']}+{f:#x}: {what} {a:x} in the original, {(DATA + b - base[1]) if seg == 1 else b:x} here" + (f" {old.text(a)[:30]!r} / {new.text(b)[:30]!r}" if seg == 2 else ""))
    known = sorted(set(va_of.values())); wrong = total = 0
    byte_arrays = {m[1]: int(m[2]) for m in re.finditer(r"(?m)^[0-9a-f]+ (\w+)\s+char\[(\d+)\]", (R / "tools/src/globals.txt").read_text("utf-8"))}    # unnamed constants may follow these
    for i, (b, n) in enumerate(syms):                                       # the initial values
        if n not in va_of or i + 1 == len(syms): continue
        a = va_of[n]; k = bisect.bisect_right(known, a); size = min(syms[i + 1][0] - b, (known[k] if k < len(known) else a + 4) - a, byte_arrays.get(n, 1 << 30)); j = 0; total += 1
        while j < size:
            step = 4 if a + j in old.fix or b + j in new.fix else 1
            if not (a + j in old.fix) == (b + j in new.fix) and size - j >= 4 or not (step == 4 and old.fix.get(a + j, 0) < DATA and a + j in old.fix) and not same_value(a + j, b + j, step):
                wrong += 1; print(f"value of {n}+{j:#x} (DOS {a:x}): {old.read(a + j, 8).hex()} in the original, {new.read(b + j, 8).hex()} here"); break
            j += step
    print(f"{total} globals compared, {wrong} with another initial value"); bad += wrong
    if "--loose" in sys.argv:
        for k, v in loose.items(): print("taken for an index with a constant part:", k, *v)
    print(f"{done} operands of {len(at)} exact functions compared, {bad} differ; {len(lost)} functions not found in the link: {lost}")
    return bad != 0

if __name__ == "__main__": sys.exit(main())
