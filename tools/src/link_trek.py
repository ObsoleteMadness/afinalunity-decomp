"""Compile every trek/ source for the MS-DOS target and link it with wlink (system dos4g, Watcom 10.0a clib3s/plib3s/math).

Prints compile failures and the list of unresolved externals (grouped by referencing object), so the remaining
work to get a DOS executable is visible.   python tools/src/link_trek.py [--jobs N]"""
import argparse, concurrent.futures as cf, os, pathlib, re, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(R / "tools/src"))
import verify_trek as vt
OUT = R / "build/dos_link"

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--jobs", type=int, default=8); ap.add_argument("--extra", nargs="*", default=[])
    ap.add_argument("--no-image", action="store_true", help="link without build/dos_link/orig_image.obj (tools/src/image_obj.py)")
    ap.add_argument("--no-compile", action="store_true", help="reuse the objects already in build/dos_link")
    a = ap.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    srcs = sorted(p for p in (R / "trek").rglob("*") if p.suffix in (".cpp", ".c", ".asm") and p.parent.name != "sdl")
    if a.no_compile:
        srcs = []
    srcs += [pathlib.Path(x).resolve() for x in a.extra]
    def job(s):
        """compile one source -> (source, object, ok, log)"""
        obj = OUT / (s.relative_to(R).as_posix().replace("/", "_").rsplit(".", 1)[0] + ".obj")
        ok, log = vt.compile_obj(s, obj)
        return s, obj, ok, log
    objs = [] if not a.no_compile else sorted(o for o in OUT.glob("trek_*.obj"))
    bad = []
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        for s, obj, ok, log in ex.map(job, srcs):
            if ok: objs.append(obj)
            else: bad.append((s, log))
    for s, log in bad:
        errs = [l for l in log.splitlines() if "Error" in l]
        print("COMPILE FAIL %s (%d errors) %s" % (s.relative_to(R), len(errs), errs[:2]))
    if srcs and not a.extra:         # wlink hangs (no CPU, no output) in the process that ran the compilers, so link from a new one
        cmd = [sys.executable, __file__, "--no-compile"] + (["--no-image"] if a.no_image else [])
        sys.stdout.flush(); sys.exit(subprocess.run(cmd, stdin=subprocess.DEVNULL).returncode or bool(bad))
    lnk = OUT / "trek.lnk"
    W = vt.W
    lines = ["system dos4g", "option stub=%s" % (W / "binb/wstub.exe"), "option map=%s" % (OUT / "trek.map"), "option caseexact", "option quiet", "option nodefaultlibs", "option undefsok", "name %s" % (OUT / "trek.exe")]
    if not a.no_image and (OUT / "orig_image.obj").exists():      # first: its definitions win (image_obj.py --orig)
        lines += ["file %s" % (OUT / "orig_image.obj"), "@%s" % (OUT / "aliases.lnk")]
    lines += ["file %s" % o for o in objs]
    if not a.no_image: lines += ["alias '___wcpp_2_data_module_dtor_ref_'='__wcpp_2_mod_register_'"]     # only forces a module of plib3s in
    if a.no_image: lines += ["library clib3s", "library plib3s", "library math387s", "library emu387"]
    lines += ["libpath %s" % (W / "lib386/dos"), "libpath %s" % (W / "lib386")]
    lnk.write_text("\n".join(lines) + "\n")
    env = dict(os.environ, WATCOM=str(W)); env["PATH"] = str(W / "binnt") + os.pathsep + env["PATH"]
    for attempt in range(3):          # a link takes about a second; wlink very occasionally hangs without using any CPU
        try:
            p = subprocess.run([str(W / "binnt/wlink.exe"), "@" + str(lnk)], env=env, capture_output=True, text=True, timeout=60)
            break
        except subprocess.TimeoutExpired:
            print("wlink hung, retrying (%d)" % (attempt + 1), file=sys.stderr)
    else:
        sys.exit("wlink hung three times")
    log = p.stdout + p.stderr
    (OUT / "link.log").write_text(log)
    und = {}
    for m in re.finditer(r"^file (.+?): undefined symbol (.+)$", log, re.MULTILINE):
        module, symbol = m.groups()
        # Watcom can append a source filename to the object path.
        obj = re.sub(r"(\.obj|\.lib)\(.*\)$", r"\1", module, flags=re.IGNORECASE)
        und.setdefault(symbol.rstrip(), set()).add(pathlib.Path(obj).stem)
    print("compiled %d/%d, link rc=%d, undefined symbols %d" % (len(objs), len(srcs), p.returncode, len(und)))
    with open(OUT / "undefined.tsv", "w") as f:
        for k in sorted(und): f.write("%s\t%s\n" % (k, ",".join(sorted(und[k]))))
    other = [l for l in log.splitlines() if "undefined symbol" not in l and l.strip()]
    print("\n".join(other[:40]))

if __name__ == "__main__":
    main()
