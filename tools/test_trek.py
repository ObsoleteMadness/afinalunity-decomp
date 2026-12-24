"""Test the readers and the saved games of trek/ on every kind of computer.

    python tools/test_trek.py                          build and test everything that this computer can run
    python tools/test_trek.py --targets win64,s390x    only these
    python tools/test_trek.py --tests objects,save     only these tests (trek_tests without arguments lists them)
    python tools/test_trek.py --no-build               test the last build
    python tools/test_trek.py --update                 the results of the first target become trek/tests/expected.txt

Targets: win64, win32 (MSYS2's compilers; the builds of build_trek_sdl.py) and, on Linux or in WSL, x86_64 (64 bits, little-endian),
i686 (32, little), powerpc (32, big), s390x (64, big); tools/setup_cross.sh fetches the compilers and emulators of the last three.

Each test prints "NAME CHECKSUM" lines of what the game's loaders have in memory (trek/tests/).  They must be those of expected.txt, and so
the same everywhere.  The files unpacked from sttng.zip are also compared with Python's zipfile.  The saved games of all targets must be
the same byte for byte, and each target loads and saves again what another one wrote.  Without the game's data only the test of the record
layouts runs.  A test's output stays in build/tests/<target>/<test>.txt."""
import argparse, concurrent.futures as cf, os, pathlib, re, shutil, subprocess, sys, zipfile, zlib

R = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(R / "tools"))
import build_trek_sdl as sdl

OUT = R / "build/tests"
EXPECTED = R / "trek/tests/expected.txt"
WINDOWS = {"win64": 64, "win32": 32}
LINUX = {"x86_64": "", "i686": "", "powerpc": "qemu-ppc-static", "s390x": "qemu-s390x-static"}
TESTS = "archive objects conversations worlds triggers galaxy computer archives sprites animations models tactics sounds movies save".split()
ARCHIVE = (".bst", ".spr", ".img", ".scr", ".mac", ".rac", ".mtl", ".3dv", ".dat", ".db", ".fon", ".lbm", ".pal")
SECONDS = 240
LINE = re.compile(r"^([a-z0-9_.-]+) ([0-9a-f]{8})$")

# $1 target, $2 repository, $3 emulator, $4 what to do, then the arguments of trek_tests
SHELL = r"""
export LD_LIBRARY_PATH=~/trek_build/cross/usr/lib/x86_64-linux-gnu PATH=~/trek_build/cross/usr/bin:$PATH
T=$1 REPO=$2 EMULATOR=$3 DO=$4; shift 4
B=~/trek_build/$T
case $DO in
have) [ $T = x86_64 ] && which g++ cmake > /dev/null || which $T-linux-gnu-g++ cmake > /dev/null;;
build)
    CROSS=; [ $T = x86_64 ] || CROSS="-DTREK_TARGET=$T -DCMAKE_TOOLCHAIN_FILE=$REPO/trek/tests/toolchain.cmake"
    SDL=; for d in ~/trek_build/*/_deps/sdl3-src; do [ -d $d ] && SDL=-DFETCHCONTENT_SOURCE_DIR_SDL3=$d; done
    grep -qs trek_tests $B/Makefile || cmake -S $REPO/trek -B $B $CROSS $SDL -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS=-O1 -DCMAKE_CXX_FLAGS=-O1 \
        -DSDL_UNIX_CONSOLE_BUILD=ON -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DSDL_SHARED=OFF -DSDL_STATIC=ON || exit 1
    cmake --build $B -j$(( $(nproc) / 3 + 1 )) --target trek_tests;;
data) [ -f ~/trek_build/cd/STTNG.ZIP ] || [ -f ~/trek_build/cd/sttng.zip ] || { mkdir -p ~/trek_build/cd; cp -r "$1"/. ~/trek_build/cd; };;
run) W=~/trek_build/tests/$T/$1; rm -rf $W; mkdir -p $W; cd $W
    [ $1 = resave ] && cp "$2" savegame.2
    if [ $1 = layout ]; then $EMULATOR $B/trek_tests layout; else $EMULATOR $B/trek_tests ~/trek_build/cd $W $1; fi
    CODE=$?; [ $1 = save ] && cp savegame.* "$2"; exit $CODE;;
esac
"""


def linux_path(p):
    p = pathlib.Path(p).resolve()
    return f"/mnt/{p.drive[0].lower()}{p.as_posix()[2:]}" if os.name == "nt" else str(p)


def shell(target, *args, seconds=SECONDS):
    command = (["wsl", "-e"] if os.name == "nt" else []) + ["bash", "-s", target, linux_path(R), LINUX[target], *args]
    return finish(command, seconds, input=SHELL.replace("\r", "").encode())


def finish(command, seconds, **options):
    try:
        done = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=seconds, **options)
        return done.returncode, done.stdout.decode("latin1").replace("\r", "")
    except subprocess.TimeoutExpired as late:
        return -1, (late.stdout or b"").decode("latin1") + f"\nstopped after {seconds} seconds\n"


def windows_build(target):
    code, text = finish([sys.executable, str(R / "tools/build_trek_sdl.py"), "--build-only", "--bits", str(WINDOWS[target])], 900)
    if code: return code, text
    env = dict(os.environ, PATH=str(sdl.MINGW[WINDOWS[target]][0]) + os.pathsep + os.environ["PATH"])
    return finish([sdl.tool("cmake"), "--build", str(sdl.OUT / f"windows{WINDOWS[target]}"), "--target", "trek_tests", "--parallel", "6"], 900, env=env)


def windows_run(target, test, game, other):
    work = OUT / target / f"{test}.work"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    if test == "resave": shutil.copy(other, work / "savegame.2")
    exe = sdl.OUT / f"windows{WINDOWS[target]}/trek_tests.exe"
    code, text = finish([str(exe), *(["layout"] if test == "layout" else [game, str(work), test])], SECONDS, cwd=work)
    if test == "save":
        for f in work.glob("savegame.*"): shutil.copy(f, other)
    return code, text


def run(target, test, game, other=None):
    """other: for save the directory that gets the saved games, for resave the saved game to load."""
    if target in WINDOWS: code, text = windows_run(target, test, game, other)
    else: code, text = shell(target, "run", test, *([linux_path(other)] if other else []))
    (OUT / target).mkdir(parents=True, exist_ok=True)
    (OUT / target / f"{test}.txt").write_text(text, "utf-8", newline="\n")
    lines = dict(m.groups() for m in map(LINE.match, text.split("\n")) if m)
    ended = re.search(r"^checks (\d+) failures 0$", text, re.M)
    return test, lines, [] if code == 0 and ended else [f"exit code {code}: " + " | ".join(text.strip().split("\n")[-3:])[:300]]


def archive_checksums(game):
    """What the test `archive` prints, made with Python's zipfile."""
    path = next(p for p in pathlib.Path(game).iterdir() if p.name.lower() == "sttng.zip")
    with zipfile.ZipFile(path) as z:
        files = {i.filename.lower(): i for i in z.infolist()}
        return {"archive" + ending: "%08x" % zlib.crc32(b"".join(n.encode() + z.read(files[n]) for n in sorted(files) if n.endswith(ending)))
                for ending in ARCHIVE}


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--targets", default=",".join([*(WINDOWS if os.name == "nt" else ()), *LINUX]))
    p.add_argument("--tests", default=",".join(TESTS))
    p.add_argument("--game", default=str(R / "original/stunity/cd"))
    p.add_argument("--no-build", action="store_true")
    p.add_argument("--update", action="store_true")
    a = p.parse_args()
    targets, tests = [t for t in a.targets.split(",") if t], [t for t in a.tests.split(",") if t]
    for t in targets:
        if t not in LINUX and t not in WINDOWS: sys.exit(f"no target {t}")
    for t in [t for t in targets if t in LINUX]:
        if shell(t, "have")[0]:
            print(f"{t}: left out, no compiler (tools/setup_cross.sh)")
            targets.remove(t)
    if not targets: sys.exit("nothing to test")
    problems = 0
    if not a.no_build:
        with cf.ThreadPoolExecutor(3) as pool:
            for t, (code, text) in zip(targets, pool.map(lambda t: windows_build(t) if t in WINDOWS else shell(t, "build", seconds=1800), targets)):
                if code:
                    print(f"{t}: does not build\n" + "\n".join([l for l in text.split("\n") if "error" in l][:10] or text.split("\n")[-10:]))
                    problems += 1
        if problems: return 1
    data = pathlib.Path(a.game).is_dir() and any(f.name.lower() == "sttng.zip" for f in pathlib.Path(a.game).iterdir())
    if not data:
        print(f"no game data in {a.game}: only the record layouts are tested")
        tests = []
    elif any(t in LINUX for t in targets):
        shell(next(t for t in targets if t in LINUX), "data", linux_path(a.game), seconds=1800)
    saves = {t: OUT / t / "saves" for t in targets}
    for d in saves.values():
        shutil.rmtree(d, ignore_errors=True)
        d.mkdir(parents=True)
    results = {t: {} for t in targets}

    def collect(jobs):
        nonlocal problems
        with cf.ThreadPoolExecutor(max(2, (os.cpu_count() or 4) - 4)) as pool:
            running = {pool.submit(run, t, test, a.game, other): t for t, test, other in jobs}
            for job in cf.as_completed(running):
                test, lines, errors = job.result()
                results[running[job]].update(lines)
                for e in errors: print(f"{running[job]} {test}: {e}")
                problems += len(errors)

    collect([(t, test, saves[t] if test == "save" else None) for test in ["layout", *tests] for t in targets])
    if "save" in tests:
        # each computer loads what the next one wrote
        collect([(t, "resave", saves[targets[(i + 1) % len(targets)]] / "savegame.2") for i, t in enumerate(targets)])
        for f in sorted(saves[targets[0]].glob("savegame.*")):
            for t in targets[1:]:
                other = saves[t] / f.name
                if not other.is_file() or other.read_bytes() != f.read_bytes():
                    print(f"{f.name} of {t} is not that of {targets[0]}")
                    problems += 1
    wanted = dict(l.split() for l in EXPECTED.read_text("utf-8").split("\n") if l and l[0] != "#") if EXPECTED.is_file() else {}
    if "archive" in tests:
        for name, value in archive_checksums(a.game).items():
            for t in targets:
                if results[t].get(name) != value:
                    print(f"{t} {name}: {results[t].get(name)}, Python's zipfile has {value}")
                    problems += 1
    if a.update:
        wanted.update(results[targets[0]])
        EXPECTED.write_text("# Checksums of what the game's loaders make of the original data: tools/test_trek.py --update writes them.\n"
                            + "".join(f"{n} {v}\n" for n, v in sorted(wanted.items())), "utf-8", newline="\n")
    for t in targets:
        wrong = [n for n, v in results[t].items() if wanted.get(n) != v]
        for n in wrong: print(f"{t} {n}: {results[t][n]}, expected {wanted.get(n)}")
        problems += len(wrong)
        print(f"{t}: {len(results[t])} results, {len(results[t]) - len(wrong)} as expected")
    print("FAILED" if problems else "all passed")
    return problems != 0


if __name__ == "__main__":
    sys.exit(main())
