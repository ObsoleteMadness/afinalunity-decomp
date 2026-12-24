"""Compile every trek/ source for the MS-DOS target and link it with wlink (system dos4g, Watcom 10.0a clib3s/plib3s/math).

Everything in the executable comes from trek/ and Watcom's own libraries; no original executable is read.  trek/platform/dos/watcom.lnk
gives the runtime functions the names that the game calls them by.  Prints compile failures and unresolved externals.   python tools/src/link_trek.py [--jobs N]
--test SOURCES... builds a test program instead (its main takes the place of the game's) as build/tests/dos/trek.exe; tools/test_trek.py uses it."""
import argparse, concurrent.futures as cf, os, pathlib, re, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(R / "tools/src"))
import verify_trek as vt
OUT = R / "build/dos_link"

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--jobs", type=int, default=8); ap.add_argument("--extra", nargs="*", default=[])
    ap.add_argument("--no-compile", action="store_true", help="reuse the objects already in build/dos_link")
    ap.add_argument("--test", nargs="+", help="sources of a test program (trek/tests/dos_*.cpp) that takes the place of the game's main; made in build/tests/dos")
    a = ap.parse_args()
    global OUT
    if a.test: OUT = R / "build/tests/dos"
    OUT.mkdir(parents=True, exist_ok=True)
    srcs = sorted(p for p in (R / "trek").rglob("*") if p.suffix in (".cpp", ".c", ".asm") and p.parent.name not in ("sdl", "tests"))
    if a.no_compile:
        srcs = []
    srcs += [pathlib.Path(x).resolve() for x in a.extra]
    if a.test and not a.no_compile:
        srcs += [pathlib.Path(x).resolve() for x in a.test]
    def job(s):
        """compile one source -> (source, object, ok, log)"""
        obj = OUT / (s.relative_to(R).as_posix().replace("/", "_").rsplit(".", 1)[0] + ".obj")
        ok, log = vt.compile_obj(s, obj, ["main=game_main"] if a.test and s.name == "shiploop.cpp" else [])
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
        cmd = [sys.executable, __file__, "--no-compile"] + (["--test", *a.test] if a.test else [])
        sys.stdout.flush(); sys.exit(subprocess.run(cmd, stdin=subprocess.DEVNULL).returncode or bool(bad))
    lnk = OUT / "trek.lnk"
    W = vt.W
    lines = ["system dos4g", "option stub=%s" % (W / "binb/wstub.exe"), "option map=%s" % (OUT / "trek.map"), "option caseexact", "option quiet", "option nodefaultlibs", "option undefsok", "option stack=64k", "name %s" % (OUT / "trek.exe")]
    lines += ["file %s" % o for o in objs]
    lines += ["@%s" % (R / "trek/platform/dos/watcom.lnk")]
    lines += ["library clib3s", "library plib3s", "library math387s", "library emu387"]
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
    print("compiled: %d objects, link rc=%d, undefined symbols %d" % (len(objs), p.returncode, len(und)))
    with open(OUT / "undefined.tsv", "w") as f:
        for k in sorted(und): f.write("%s\t%s\n" % (k, ",".join(sorted(und[k]))))
    other = [l for l in log.splitlines() if "undefined symbol" not in l and l.strip()]
    print("\n".join(other[:40]))

if __name__ == "__main__":
    main()
