"""Compile every src/ source for the MS-DOS target and link it with wlink (system dos4g, Watcom 10.0 clib3s/plib3s/math).

Everything in the executable comes from src/ and Watcom's own libraries; no original executable is read.  src/platform/dos/watcom.lnk
gives the runtime functions the names that the game calls them by.  Prints compile failures and unresolved externals.   python tools/src/link_trek.py [--jobs N]
--modern builds dos-modern (build/dos_modern/trek.exe): the same sources with TREK_MODERN defined, which fixes the bugs of 1995, and with
platform/dos/modern, the player of scripts and the version.  Without it the result is dos-original.
--test SOURCES... builds a test program instead (its main takes the place of the game's) as build/tests/dos/trek.exe; tools/test_trek.py uses it."""
import argparse, concurrent.futures as cf, os, pathlib, re, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[2]
sys.path[:0] = [str(R / "tools/src"), str(R / "tools")]
import verify_trek as vt
OUT = R / "build/dos_link"
MODERN = R / "build/dos_modern"
MODERN_FILES = ("platform/dos/modern/*.cpp", "platform/shared/script/*.cpp", "platform/shared/version.cpp")
# the game's main and its questions about the mouse and the keyboard go to platform/dos/modern/host.cpp
MODERN_DEFINES = ["TREK_MODERN", "TREK_VERSION_FILE", "main=game_main", "mouse_press_info=script_mouse_presses", "mouse_release_info=script_mouse_releases",
                  "bios_kbd_access=script_kbd_access"]

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--jobs", type=int, default=8); ap.add_argument("--extra", nargs="*", default=[])
    ap.add_argument("--no-compile", action="store_true", help="reuse the objects already in build/dos_link")
    ap.add_argument("--test", nargs="+", help="sources of a test program (src/tests/dos_*.cpp) that takes the place of the game's main; made in build/tests/dos")
    ap.add_argument("--modern", action="store_true", help="dos-modern in place of dos-original")
    a = ap.parse_args()
    global OUT
    if a.modern: OUT = MODERN
    if a.test: OUT = R / "build/tests/dos"
    OUT.mkdir(parents=True, exist_ok=True)
    srcs = sorted(p for p in (R / "src").rglob("*") if p.suffix in (".cpp", ".c", ".asm") and p.parent.name != "tests" and ("platform" not in p.parts or p.parent.name == "dos"))
    if a.modern:
        for pattern in MODERN_FILES: srcs += sorted((R / "src").glob(pattern))
        import version
        version.write_header(OUT)
    if a.no_compile:
        srcs = []
    srcs += [pathlib.Path(x).resolve() for x in a.extra]
    if a.test and not a.no_compile:
        srcs += [pathlib.Path(x).resolve() for x in a.test]
    def job(s):
        """compile one source -> (source, object, ok, log)"""
        obj = OUT / (s.relative_to(R).as_posix().replace("/", "_").rsplit(".", 1)[0] + ".obj")
        ok, log = vt.compile_obj(s, obj, MODERN_DEFINES if a.modern else ["main=game_main"] if a.test and s.name == "shiploop.cpp" else [],
                                 [R / "src", OUT] if a.modern else [])
        return s, obj, ok, log
    objs = [] if not a.no_compile else sorted(o for o in OUT.glob("src_*.obj"))
    bad = []
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        for s, obj, ok, log in ex.map(job, srcs):
            if ok: objs.append(obj)
            else: bad.append((s, log))
    for s, log in bad:
        errs = [l for l in log.splitlines() if "Error" in l]
        print("COMPILE FAIL %s (%d errors) %s" % (s.relative_to(R), len(errs), errs[:2]))
    if srcs and not a.extra:         # wlink hangs (no CPU, no output) in the process that ran the compilers, so link from a new one
        cmd = [sys.executable, __file__, "--no-compile"] + (["--test", *a.test] if a.test else []) + (["--modern"] if a.modern else [])
        sys.stdout.flush(); sys.exit(subprocess.run(cmd, stdin=subprocess.DEVNULL).returncode or bool(bad))
    lnk = OUT / "trek.lnk"
    W = vt.W
    # wlink of 1994 crashes when %WATCOM% is long (a buffer for @%watcom%\\binb\\wlsystem.lnk): give it only paths relative to OUT, so that the
    # repository may be in any directory
    def rel(p):
        try: return os.path.relpath(p, OUT)
        except ValueError: return str(p)          # on another drive
    lines = ["system dos4g", "option stub=%s" % rel(W / "binb/wstub.exe"), "option map=trek.map", "option caseexact", "option quiet", "option nodefaultlibs", "option undefsok", "option stack=64k", "name trek.exe"]
    lines += ["file %s" % rel(o) for o in objs]
    lines += ["@%s" % rel(R / "src/platform/dos/watcom.lnk")]
    lines += ["library clib3s", "library plib3s", "library math387s", "library emu387"]
    lines += ["libpath %s" % rel(W / "lib386/dos"), "libpath %s" % rel(W / "lib386")]
    lnk.write_text("\n".join(lines) + "\n")
    env = dict(os.environ, WATCOM=rel(W)); env["PATH"] = rel(W / "binnt") + os.pathsep + env["PATH"]
    (OUT / "trek.exe").unlink(missing_ok=True)      # a failed link must not leave the last program behind
    for attempt in range(3):          # a link takes about a second; wlink very occasionally hangs without using any CPU
        try:
            p = subprocess.run([str(W / "binnt/wlink.exe"), "@" + lnk.name], env=env, cwd=OUT, capture_output=True, text=True, timeout=60)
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
    if p.returncode or not (OUT / "trek.exe").is_file(): print("wlink failed (0x%x): see %s" % (p.returncode & 0xffffffff, OUT / "link.log"))
    other = [l for l in log.splitlines() if "undefined symbol" not in l and l.strip()]
    print("\n".join(other[:40]))
    return 0 if (OUT / "trek.exe").is_file() else 2

if __name__ == "__main__":
    sys.exit(main())
