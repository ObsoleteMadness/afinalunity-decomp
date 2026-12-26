"""Builds the game for Windows with GDI, with the compiler of 1994 (Watcom 10.0) and the sources of the MS-DOS version.

    python tools/build_trek_win.py                 both programs: build/win/trekwin.exe (Win32) and build/win/trek16.exe (Windows 3.1)
    python tools/build_trek_win.py win32           only one of them (win32 or win16)
    python tools/build_trek_win.py win32 --run     and start it with the game's directory (--game or TREK_GAME)

win32 is for Windows NT 3.1 (not tried there), Windows 95 and later.  win16 is a Windows 3.1 program with Watcom's 32-bit extender (Win386): the game's code needs 32 bits,
and Windows runs it in enhanced mode.  Both are src/ with platform/win and platform/shared; platform/win/host.cpp is the only file that knows Windows.
They need more of Watcom than the MS-DOS build: H/NT and LIB386/NT, or H/WIN, LIB386/WIN and BINW/win386.ext (vendor/README.md)."""
import argparse, concurrent.futures as cf, os, pathlib, re, struct, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[1]
sys.path[:0] = [str(R / "tools/src"), str(R / "tools")]
import verify_trek as vt
import version
W, OUT = vt.W, R / "build/win"
DOS_FILES = {"fvfaudio.cpp", "fvfaudio_opt.cpp", "screenio.cpp", "util.cpp"}        # the game's own code among platform/dos
PLATFORM = ("win", "shared", "shared/one_thread", "shared/script")                                    # directories of src/platform; shared/modern is for other compilers
LEFT_OUT = {"fvf.c", "fvfframe.c"}                                                  # the MS-DOS movie library; platform/shared/movie.cpp
TARGETS = {
    "win32": dict(program="trekwin.exe", flags=["-bt=nt"], headers="h/nt", libraries="lib386/nt", needs=["h/nt/windows.h", "lib386/nt/nt.lib"],
                  link=["system nt_win", "option stack=256k", "library nt"]),
    "win16": dict(program="trek16.exe", flags=["-bt=windows", "-zw"], headers="h/win", libraries="lib386/win",
                  needs=["h/win/_win386.h", "lib386/win/win386.lib", "binw/win386.ext"],
                  link=["system win386", "option stack=128k", "option mindata=6m", "option maxdata=16m", "library win386"]),
}
STUB_SIZE_AT = 0x38                 # where win386.ext looks for the place of the 32-bit program behind it, as wbind writes it


def sources():
    for path in sorted((R / "src").rglob("*")):
        if path.suffix not in (".c", ".cpp") or path.name in LEFT_OUT or "tests" in path.parts: continue
        folder = path.parent.relative_to(R / "src").as_posix()
        if folder.startswith("platform/") and folder[len("platform/"):] not in PLATFORM and not (folder == "platform/dos" and path.name in DOS_FILES): continue
        yield path


def compile_source(target, source, folder):
    short, own = vt.short, source.parent.relative_to(R / "src/platform").as_posix() in PLATFORM if source.is_relative_to(R / "src/platform") else False
    obj = folder / (re.sub(r"\W", "_", source.relative_to(R / "src").as_posix().rsplit(".", 1)[0]) + ".obj")
    flags = ["-5s", "-ot", "-s"] if own else [f for f in vt.flags_for(source) if not f.startswith("-d")]
    environment = dict(os.environ, WATCOM=short(W), INCLUDE=";".join(short(p) for p in (W / "h", W / target["headers"], R / "src", R / "src/include", OUT)))
    command = [str(W / "binnt" / ("wcc386.exe" if source.suffix == ".c" else "wpp386.exe")), *flags, *target["flags"], "-zq", "-dPLATFORM_WIN", "-dTREK_VERSION_FILE",
               "-fi=" + short(R / "src/platform/win/compat.h"), "-fo=" + short(obj), short(source)]
    for _ in range(4):                      # on a busy computer Watcom sometimes ends with an access violation: the next try works
        try: done = subprocess.run(command, env=environment, cwd=R, capture_output=True, text=True, timeout=120)
        except subprocess.TimeoutExpired: continue
        if "Access violation" not in done.stdout + done.stderr: return obj, done.returncode == 0, done.stdout + done.stderr
    return obj, False, "Watcom did not finish"


def link(target, folder, objects):
    """wlink of 1994 gets only short paths, and a second try when it hangs."""
    def rel(path): return os.path.relpath(path, folder)
    lines = [*target["link"], "option map=trek.map", "option caseexact", "option quiet", "name trek.out"]
    lines += [f"file {o.name}" for o in objects] + [f"@{rel(R / 'src/platform/dos/watcom.lnk')}"]
    lines += [f"library {name}" for name in ("clib3s", "plib3s", "math387s", "emu387")]
    lines += [f"libpath {rel(W / target['libraries'])}", f"libpath {rel(W / 'lib386')}"]
    (folder / "trek.lnk").write_text("\n".join(lines) + "\n")
    out = folder / "trek.out"
    for old in folder.glob("trek.out*"): old.unlink()
    environment = dict(os.environ, WATCOM=rel(W), PATH=rel(W / "binnt") + os.pathsep + os.environ["PATH"])
    for _ in range(3):
        try: done = subprocess.run([str(W / "binnt/wlink.exe"), "@trek.lnk"], env=environment, cwd=folder, capture_output=True, text=True, timeout=60, stdin=subprocess.DEVNULL)
        except subprocess.TimeoutExpired: continue
        (folder / "link.log").write_text(done.stdout + done.stderr)
        return out if out.exists() and not done.returncode else None
    return None


def bind(program, out):
    """What wbind does: the extender in front, and in its header where the 32-bit program begins."""
    stub = bytearray((W / "binw/win386.ext").read_bytes())
    struct.pack_into("<I", stub, STUB_SIZE_AT, len(stub))
    out.write_bytes(bytes(stub) + program.read_bytes())


def build(name, jobs):
    target, folder = TARGETS[name], OUT / name
    missing = [n for n in target["needs"] if not (W / n).exists()]
    if missing: sys.exit(f"{name}: missing in {W}: {', '.join(missing)} (vendor/README.md)")
    folder.mkdir(parents=True, exist_ok=True)
    version.write_header(OUT)
    objects, failed = [], 0
    with cf.ThreadPoolExecutor(jobs) as pool:
        for source, (obj, fine, log) in zip(sources(), pool.map(lambda s: compile_source(target, s, folder), sources())):
            objects.append(obj)
            if fine: continue
            failed += 1
            errors = [line for line in log.splitlines() if "Error" in line] or [log.strip()]
            print(f"{name}: {source.relative_to(R).as_posix()} was not compiled ({len(errors)} errors)", *errors[:4], sep="\n    ")
    if failed: return None
    program, out = link(target, folder, objects), OUT / target["program"]
    log = (folder / "link.log").read_text()
    if not program or "undefined symbol" in log:
        print(f"{name}: not linked, see {folder / 'link.log'}", *sorted({l.split('undefined symbol')[-1] for l in log.splitlines() if 'undefined symbol' in l})[:80], sep="\n    ")
        return None
    if name == "win16": bind(program, out)
    else: out.write_bytes(program.read_bytes())
    print(f"built {out.relative_to(R).as_posix()} ({out.stat().st_size} bytes)")
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("targets", nargs="*", metavar="win32|win16")
    p.add_argument("--run", action="store_true")
    p.add_argument("--jobs", type=int, default=max(2, (os.cpu_count() or 4) // 2))
    p.add_argument("--game", default=os.environ.get("TREK_GAME") or str(R / "original/stunity/cd"))
    a = p.parse_args()
    unknown = [t for t in a.targets if t not in TARGETS]
    if unknown: p.error(f"unknown target {unknown[0]}")
    built = [build(name, a.jobs) for name in a.targets or TARGETS]
    if not all(built): return 1
    if a.run:
        save = OUT / "save"
        save.mkdir(exist_ok=True)
        subprocess.Popen([str(built[0]), os.path.relpath(a.game, save)], cwd=save)
    return 0


if __name__ == "__main__": sys.exit(main())
