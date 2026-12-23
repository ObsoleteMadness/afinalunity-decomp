"""Check that the exact functions of the linked DOS build refer to the same data and functions as the original.

  python tools/src/check_operands.py            (after tools/build_trek_dos.py; exit code 1 when an operand differs)
verify_trek.py masks the relocated operands, so a global tied to a wrong address, or an index base that moved, still counts as "exact".
Here every fixup of build/dos_link/trek.exe inside an exact function is compared with the original's: data must be at the same address of
the original image (string literals: the same text), calls and code pointers must reach the function of the same original address."""
import collections, csv, pathlib, re, struct, sys
R = pathlib.Path(__file__).resolve().parents[2]; sys.path[:0] = [str(R / "tools/re")]
import le_loader

DATA = 0xF0000

class Image:
    def __init__(self, path):
        self.le = le_loader.LE(str(path)); self.fix = self.le.fix; self.sites = sorted(self.fix)
    def read(self, va, n):
        for o in self.le.objs:
            if o["base"] <= va < o["base"] + len(o["buf"]): return bytes(o["buf"][va - o["base"]:va - o["base"] + n])
        return b""
    def text(self, va): return self.read(va, 400).split(b"\0")[0]

def main():
    import bisect
    old = Image(R / "original/stunity/cd/STTNGINS/STTNG.OVL"); new = Image(R / "build/dos_link/trek.exe")
    base = [o["base"] for o in new.le.objs]
    names = collections.defaultdict(list)
    for l in (R / "build/dos_link/trek.map").read_text("latin1").splitlines():
        m = re.match(r"^0001:([0-9a-f]{8})[+*]?\s+(.+)$", l)
        if not m: continue
        d = m[2].split("(")[0].strip()
        if d.endswith("operator"): d += "("
        n = d.split()[-1] if d else ""
        names[n.strip("*&")].append(base[0] + int(m[1], 16))
    rows = [r for r in csv.DictReader(open(R / "build/w10/rows_stock.tsv"), delimiter="\t") if r["va"] and r["exact"] == "1"]
    def sites(im, a, n): return [s for s in im.sites[bisect.bisect_left(im.sites, a):bisect.bisect_left(im.sites, a + n)]]
    at = {}; lost = []
    for r in rows:
        va = int(r["va"], 16); n = int(r["size"]); b = old.read(va, n); fs = [s - va for s in sites(old, va, n)]
        nm = re.sub(r"#\d+$", "", r["name"]); hit = None
        for c in names.get(nm, []) + names.get(nm.split("::")[-1], []) + names.get("_" + nm, []):
            if [s - c for s in sites(new, c, n)] != fs: continue
            x = bytearray(b); y = bytearray(new.read(c, n))
            for f in fs: x[f:f + 4] = y[f:f + 4] = b"\0\0\0\0"
            k = [i for i in range(len(x)) if x[i] != y[i]]
            # what is left may only be the displacements of calls and jumps out of the function
            if len(k) <= 4 * sum(1 for i in x if i in (0xE8, 0xE9)) and all(any(x[j] in (0xE8, 0xE9) or x[j] == 0x0F for j in range(max(0, i - 5), i)) for i in k): hit = c; break
        if hit is None: lost.append(nm)
        else: at[va] = (hit, n, r, fs)
    where = {c: va for va, (c, *_) in at.items()}; bad = 0; done = 0
    for va, (c, n, r, fs) in sorted(at.items()):
        for f in fs:
            a, b = old.fix[va + f], new.fix[c + f]; done += 1
            if a < DATA:                                             # code: only when both ends are known functions
                ok = b not in where or where[b] == a or a not in at or va <= a < va + n
                if va <= a < va + n: ok = b - c == a - va
                what = "code"
            else:
                ok = b - base[1] == a - DATA or (len(base) > 2 and b >= base[2] and old.text(a) == new.text(b)); what = "data"
                if not ok and len(base) > 2 and b >= base[2]: ok = old.read(a, 4) == new.read(b, 4)   # a constant of the module: at least a float
                if not ok and a in old.fix and b in new.fix:                # a table of function pointers of the module
                    k = 0; ok = True
                    while a + k in old.fix and b + k in new.fix:
                        x, y = old.fix[a + k], new.fix[b + k]; ok = ok and (y not in where or where[y] == x); k += 4
            if not ok:
                bad += 1
                seg = max(i for i, x in enumerate(base) if x <= b)
                print(f"{r['file']} {r['name']}+{f:#x}: {what} {a:x} in the original, {(DATA + b - base[1]) if seg == 1 else b:x} here" + (f" {old.text(a)[:30]!r} / {new.text(b)[:30]!r}" if seg == 2 else ""))
    print(f"{done} operands of {len(at)} exact functions compared, {bad} differ; {len(lost)} functions not found in the link: {lost[:12]}")
    return bad != 0

if __name__ == "__main__": sys.exit(main())
