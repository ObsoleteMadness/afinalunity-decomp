"""Score every function of a trek/ file under many Watcom flag sets, in parallel: flagsweep.py FILE [--c95] [--funcs a,b] [--extra "-oa;-zp4"]
Prints the best flag sets overall and, per function, its best similarity and the sets that reach it.   [asm]"""
import argparse, itertools, os, pathlib, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
R = pathlib.Path(__file__).resolve().parents[2]; sys.path.insert(0, str(R / "tools/src")); sys.path.insert(0, str(R / "tools/re"))
import subprocess, le_loader, verify_trek as V
ap = argparse.ArgumentParser(); ap.add_argument("file"); ap.add_argument("--c95", action="store_true"); ap.add_argument("--funcs"); ap.add_argument("--extra", default="")
a = ap.parse_args(); W = V.COMPILERS["watcom95"] if a.c95 else V.W
le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL")); fixes = set(le.fix); size = {}
for t in ("build/dos/funcs.tsv", "tools/src/extra_funcs.tsv"):
    for l in (R / t).read_text().splitlines():
        if l.strip() and l[0] != "#" and int(l.split("\t")[1]): size[int(l.split("\t")[0], 16)] = int(l.split("\t")[1])
names = {p[1]: int(p[0], 16) for p in (l.split("\t") for l in (V.T / "MERGED.tsv").read_text("utf-8").splitlines()[1:]) if len(p) > 2 and p[2] == a.file}
if a.funcs: names = {k: v for k, v in names.items() if k in a.funcs.split(",")}
OPT = ["-od", "-od -d2", "-ox", "-oneatx", "-otx", "-osx", "-ot", "-os", "-ol", "-oil", "-oailt", "-oneatl", "-oaxt", "-oeatx", "-onatx", "-onextl+", "-oneat", "-otlr", "-oxr", "-oneatxr", "-otr", "-oilt", "-ors", "-olit", "-omlt", "-oni", ""]
sets = [f"{c} {o} {e}".split() for c in ("-3s", "-4s", "-5s") for o in OPT for e in ["-s"] + [f"-s {x}" for x in a.extra.split(";") if x]]
src = V.T / a.file; cc = "wcc386.exe" if a.file.endswith(".c") else "wpp386.exe"
env = dict(os.environ, WATCOM=str(W), INCLUDE=";".join([str(W / "h"), str(V.T / "include"), str(R / "src/include")])); env["PATH"] = str(W / "binnt") + os.pathsep + env["PATH"]
with tempfile.TemporaryDirectory(prefix="sweep_", dir=R / "build/w10", ignore_cleanup_errors=True) as tmp:
    def job(k):
        o = pathlib.Path(tmp) / f"{k}.obj"
        subprocess.run([str(W / "binnt" / cc), *sets[k], "-zq", "-dPLATFORM_DOS", f"-fo={o}", str(src)], env=env, capture_output=True, cwd=tmp)
        if not o.is_file(): return {}
        t, m = V.omf_text(o); fl = [(x, n.strip("_")) for x, n in V.omf_publics(o)] if a.file.endswith(".c") else V.disasm_funcs(o); r = {}
        for i, (x, n) in enumerate(fl):
            if n in names and names[n] in size:
                sz = size[names[n]]; e = next((q for q, _ in fl[i + 1:] if q > x), len(t)); c = t[x:e]; c = c[:sz] if 0 < len(c) - sz <= 3 else c
                p, q = V.normalize(names[n], le.read(names[n], sz), fixes, x, c, m); r[n] = 1.0 if p == q else min(.9999, V.similarity(p, q))
        return r
    with ThreadPoolExecutor(max(1, min(8, (os.cpu_count() or 2) // 2))) as ex: res = list(ex.map(job, range(len(sets))))
tot = sum(size[v] for v in names.values()); sc = sorted(((sum(r.get(n, 0) * size[v] for n, v in names.items()) / tot, k) for k, r in enumerate(res)), reverse=True)
for s, k in sc[:8]: print(f"{s:.4f} {sum(x == 1 for x in res[k].values()):3} exact  {' '.join(sets[k])}")
for n, v in sorted(names.items(), key=lambda x: x[1]):
    b = max(r.get(n, 0) for r in res); w = [" ".join(sets[k][:2]) for k, r in enumerate(res) if r.get(n, 0) >= b - 1e-6]
    print(f"{v:x} {n[:32]:32} {b:.4f} {len(w)}: {', '.join(w[:5])}")
