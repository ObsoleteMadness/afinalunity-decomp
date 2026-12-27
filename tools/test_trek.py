"""Test the readers and the saved games of src/ on every kind of computer.

    python tools/test_trek.py                          build and test everything that this computer can run
    python tools/test_trek.py --targets win64,s390x    only these
    python tools/test_trek.py --tests objects,save     only these tests (trek_tests without arguments lists them)
    python tools/test_trek.py --no-build               test the last build
    python tools/test_trek.py --update                 the results of the first target become src/tests/expected.txt

Targets: win64, win32 (MSYS2's compilers; the builds of build_trek_sdl.py) and, on Linux or in WSL, x86_64 (64 bits, little-endian),
i686 (32, little), powerpc (32, big), s390x (64, big); tools/setup_cross.sh fetches the compilers and emulators of the last three.
dos is the MS-DOS build (Watcom, in a DOSBox without a window).  It exchanges saved games with the others:
  - it makes the same changes to a new game and saves; every other target loads that, and must save what it saves from its own game;
  - it loads what the SDL version saved and saves it again; the SDL version must read that as if it had loaded and saved the game itself.
The files themselves differ, for DOS writes the addresses of its pointers and the SDL version only whether there is one.
original is the ORIGINAL program: a copy of STTNG.OVL that runs the same steps as the DOS test with its own functions (tools/src/original_test.py).
Beside what dos does it must write the same files as our DOS build, byte for byte but for addresses, and each loads the other's game.

Each test prints "NAME CHECKSUM" lines of what the game's loaders have in memory (src/tests/).  They must be those of expected.txt, and so
the same everywhere.  The files unpacked from sttng.zip are also compared with Python's zipfile.  The saved games of all targets must be
the same byte for byte, and each target loads and saves again what another one wrote.  Without the game's data only the test of the record
layouts runs.  A test's output stays in build/tests/<target>/<test>.txt."""
import argparse, concurrent.futures as cf, os, pathlib, re, shutil, struct, subprocess, sys, zipfile, zlib

R = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(R / "tools"))
import build_trek_dos as dos
import build_trek_sdl as sdl

OUT = R / "build/tests"
EXPECTED = R / "src/tests/expected.txt"
WINDOWS = {"win64": 64, "win32": 32}
LINUX = {"x86_64": "", "i686": "", "powerpc": "qemu-ppc-static", "s390x": "qemu-s390x-static"}
DOS_TEST = ["src/tests/dos_save_test.cpp", "src/tests/save_changes.cpp"]
DOS_SECONDS = 60
PROGRAMS = "dos", "original"                              # what runs in DOSBox
SECTION_OBJECTS = 6                                       # the section of a saved game with the crew
MARK_CREW, MARK_LISTS = b"\x02" * 4, b"\x20" * 4          # what stands before and behind the crew in it (include/object_codes.h)
LOWEST_ADDRESS = 0x10000
DOS_OPTIONS = """Audio=SB16
Port=0x220
IRQ=0x7
DMA=0x5
Video=HI16
Sound=OFF
Music=OFF
Voices=OFF
Movies=ON
Advice=0x0
VolMusic=0x7fff
VolSound=0x7fff
Dialogs=OFF
Scale=ON
DPixel=ON
Path=C:\\{directory}\\
CD=D:\\
UniVESA=OFF
"""
DOSBOX = """[sdl]
output=surface
[dosbox]
machine=svga_s3
memsize=32
[cpu]
core=auto
cycles=max
[mixer]
nosound=true
[autoexec]
mount c "{work}"
mount d "{game}" -t cdrom
set DOS4G=QUIET
set PATH=C:\\;Z:\\
c:
{commands}
exit
"""
TESTS = "archive objects conversations worlds triggers galaxy computer archives sprites animations models tactics sounds movies walk planets starmap systems flight battle maneuver captain fight text windows save".split()
ARCHIVE = (".bst", ".spr", ".img", ".scr", ".mac", ".rac", ".mtl", ".3dv", ".dat", ".db", ".fon", ".lbm", ".pal")
SECONDS = 240
LINE = re.compile(r"^([a-z0-9_.-]+) ([0-9a-f]{8})$")

# $1 target, $2 repository, $3 emulator, $4 what to do, then the arguments of trek_tests
SHELL = r"""
export LD_LIBRARY_PATH=~/trek_build/cross/usr/lib/x86_64-linux-gnu PATH=~/trek_build/cross/usr/bin:$PATH
T=$1 REPO=$2 EMULATOR=$3 DO=$4; shift 4
B=~/trek_build/decomp-$T
case $DO in
have) [ $T = x86_64 ] && which g++ cmake > /dev/null || which $T-linux-gnu-g++ cmake > /dev/null;;
build)
    CROSS=; [ $T = x86_64 ] || CROSS="-DTREK_TARGET=$T -DCMAKE_TOOLCHAIN_FILE=$REPO/src/tests/toolchain.cmake"
    grep -qs "HOME_DIRECTORY:INTERNAL=$REPO/src$" $B/CMakeCache.txt || rm -rf $B      # made from another copy of the repository
    SDL=; for d in ~/trek_build/*/_deps/sdl3-src; do [ -d $d ] && SDL=-DFETCHCONTENT_SOURCE_DIR_SDL3=$d; done
    grep -qs trek_tests $B/Makefile || cmake -S $REPO/src -B $B $CROSS $SDL -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS=-O1 -DCMAKE_CXX_FLAGS=-O1 \
        -DSDL_UNIX_CONSOLE_BUILD=ON -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DSDL_SHARED=OFF -DSDL_STATIC=ON || exit 1
    cmake --build $B -j$(( $(nproc) / 3 + 1 )) --target trek_tests;;
data) [ -f ~/trek_build/cd/STTNG.ZIP ] || [ -f ~/trek_build/cd/sttng.zip ] || { mkdir -p ~/trek_build/cd; cp -r "$1"/. ~/trek_build/cd; };;
run) W=~/trek_build/tests/decomp-$T/$1$(basename "$3"); rm -rf $W; mkdir -p $W; cd $W
    [ $1 = resave ] && cp "$2" savegame.2
    if [ $1 = layout ]; then $EMULATOR $B/trek_tests layout; else $EMULATOR $B/trek_tests ~/trek_build/cd $W $1; fi
    CODE=$?; [ $1 = save ] && cp savegame.* "$2"; [ $1 = resave ] && [ -n "$3" ] && mkdir -p "$3" && cp savegame.[345] "$3"; exit $CODE;;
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


def windows_run(target, test, game, other, out):
    work = OUT / target / f"{test}{out.name if out else ''}.work"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    if test == "resave": shutil.copy(other, work / "savegame.2")
    exe = sdl.OUT / f"windows{WINDOWS[target]}/trek_tests.exe"
    code, text = finish([str(exe), *(["layout"] if test == "layout" else [game, str(work), test])], SECONDS, cwd=work)
    if test == "save":
        for f in work.glob("savegame.*"): shutil.copy(f, other)
    if out:
        for f in work.glob("savegame.[345]"): shutil.copy(f, out)
    return code, text


def run(target, test, game, other=None, out=None):
    """other: for save the directory that gets the saved games, for resave the saved game to load; out: a directory for what resave saves."""
    (OUT / target).mkdir(parents=True, exist_ok=True)
    if out:
        shutil.rmtree(out, ignore_errors=True)
        out.mkdir(parents=True)
    if target in WINDOWS: code, text = windows_run(target, test, game, other, out)
    else: code, text = shell(target, "run", test, *(linux_path(p) for p in (other, out) if p))
    (OUT / target / f"{test}{out.name if out else ''}.txt").write_text(text, "utf-8", newline="\n")
    lines = dict(m.groups() for m in map(LINE.match, text.split("\n")) if m)
    return test, lines, failure(code, text)


def failure(code, text):
    ended = re.search(r"^checks (\d+) failures 0$", text, re.M)
    return [] if code == 0 and ended else [f"exit code {code}: " + " | ".join(text.strip().split("\n")[-3:])[:300]]


def dos_build():
    """links src/ with the test's main -> (0 when it worked, what the tools said)"""
    exe = OUT / "dos/trek.exe"
    exe.unlink(missing_ok=True)
    code, text = finish([sys.executable, str(R / "tools/src/link_trek.py"), "--test", *(str(R / f) for f in DOS_TEST)], 300)
    return int(not exe.is_file() or "COMPILE FAIL" in text or "undefined symbols 0" not in text), text.replace("COMPILE FAIL", "error")


def original_file(game): return pathlib.Path(game) / "STTNGINS/STTNG.OVL"


def original_build(game):
    exe = OUT / "original/SAVETEST.EXE"
    exe.unlink(missing_ok=True)
    code, text = finish([sys.executable, str(R / "tools/src/original_test.py"), str(original_file(game)), *(str(R / f) for f in DOS_TEST)], 120)
    return int(code != 0 or not exe.is_file()), text


def dos_run(program, dosbox, game, parts):
    """Runs the DOS test in one DOSBox for each part (directory, test, the saved game to load or None) -> what went wrong."""
    work = OUT / program / f"run_{parts[0][0].lower()}"
    shutil.rmtree(work, ignore_errors=True)
    commands = []
    for directory, test, saved in parts:
        (work / directory / "SAVEGAME").mkdir(parents=True)
        (work / directory / "STTNG.INI").write_bytes(DOS_OPTIONS.format(directory=directory).replace("\n", "\r\n").encode())
        for driver in ("HMIDRV.386", "HMIDET.DRV"): shutil.copy(pathlib.Path(game) / "STTNGINS" / driver, work / directory)
        if program == "original": shutil.copy(OUT / "original/SAVETEST.BIN", work / directory)
        if saved: shutil.copy(saved, work / directory / "SAVEGAME/SAVEGAME.2")
        commands += [f"cd \\{directory}", f"..\\SAVETEST {test}"]
    shutil.copy(OUT / "original/SAVETEST.EXE" if program == "original" else OUT / "dos/trek.exe", work / "SAVETEST.EXE")
    shutil.copy(next(p for p in (dos.W / "binw/dos4gw.exe", dos.W / "bin/dos4gw.exe") if p.is_file()), work / "DOS4GW.EXE")
    conf = work / "dosbox.conf"
    conf.write_text(DOSBOX.format(work=work, game=pathlib.Path(game).resolve(), commands="\n".join(commands)), "utf-8")
    options = ["-conf", str(conf), "-fastlaunch", "-nogui", "-nomenu", "-exit"] if "dosbox-x" in pathlib.Path(dosbox).name.lower() else \
              ["--noprimaryconf", "--nolocalconf", "-conf", str(conf), "--exit"]
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", LOCALAPPDATA=str(work))
    code, text = finish([str(dosbox), *options], DOS_SECONDS, cwd=work, env=env)
    (work / "dosbox.log").write_text(text, "utf-8")
    errors = []
    for directory, _, _ in parts:
        log = work / directory / "LOG.TXT"
        errors += [f"{program}: {directory}/LOG.TXT: {e}" for e in failure(code, log.read_text("latin1") if log.is_file() else "it did not start")]
    return errors


def dos_save(program, directory, number):
    """The saved game that a part of dos_run left."""
    return OUT / program / ("run_other" if directory == "OTHER" else "run_own") / directory / f"SAVEGAME/SAVEGAME.{number}"


def sections(saved):
    """-> [(offset, data)] of a saved game: after its header come nine times a tag, a size (with itself) and that many bytes"""
    at, out = len(b"STTNG_GAME\0"), []
    while at < len(saved):
        size = struct.unpack_from("<I", saved, at + 4)[0]
        out.append((at + 8, saved[at + 8:at + 4 + size]))
        at += 4 + size
    return out


def real_differences(original, ours, sdl_version):
    """The places where two DOS programs saved something different.  Not counted: an address (the SDL version writes 1 for one), and in the
    crew's records what neither program set, which is what was in memory (the end marks but for their id, and what follows a text's end; the
    SDL version has 0 there)."""
    if not len(original) == len(ours) == len(sdl_version): return [min(len(original), len(ours), len(sdl_version))]
    at, objects = sections(sdl_version)[SECTION_OBJECTS]
    crew = at + objects.index(MARK_CREW, objects.index(b"\x10" * 4)) + len(MARK_CREW)
    crew_end = at + objects.index(MARK_LISTS, crew - at)
    word = lambda data, i: struct.unpack_from("<I", data, i)[0]
    def is_address(i):
        return any(word(sdl_version, k) == 1 and word(original, k) >= LOWEST_ADDRESS and word(ours, k) >= LOWEST_ADDRESS
                   for k in range(max(i - 3, 0), min(i + 1, len(ours) - 3)))
    return [i for i in range(len(ours)) if original[i] != ours[i] and not is_address(i) and not (crew <= i < crew_end and sdl_version[i] == 0)]


def exchange(programs, targets, saves, game, dosbox):
    """The saved games between the programs in DOSBox and the others -> what went wrong."""
    first, errors = targets[0], []
    def together(calls):
        with cf.ThreadPoolExecutor(max(2, (os.cpu_count() or 4) - 4)) as pool:
            return [f.result() for f in [pool.submit(*c) for c in calls]]
    def in_dosbox(parts):
        for e in together([(dos_run, p, dosbox, game, parts(p)) for p in programs]): errors.extend(e)

    in_dosbox(lambda p: [("OWN", "save", None), ("SDL", "resave", saves[first] / "savegame.2")])
    if errors: return errors
    if len(programs) == 2: in_dosbox(lambda p: [("OTHER", "resave", dos_save(programs[1 - programs.index(p)], "OWN", 2))])
    if errors: return errors

    jobs = {(first, f"own{slot}"): saves[first] / f"savegame.{slot}" for slot in (1, 2)}
    for p in programs:
        for t in targets: jobs.update({(t, f"{p}{slot}"): dos_save(p, "OWN", slot) for slot in (1, 2)})
        jobs[first, f"{p}_back"] = dos_save(p, "SDL", 3)
    place = lambda t, name: OUT / t / name
    for (t, name), (_, _, failed) in zip(jobs, together([(run, t, "resave", game, saved, place(t, name)) for (t, name), saved in jobs.items()])):
        errors += [f"{t} resave of {name}: {e}" for e in failed]
    if errors: return errors

    def compare(what, t, name, number, own_name, own_number):
        got, wanted = (place(t, name) / f"savegame.{number}").read_bytes(), (place(first, own_name) / f"savegame.{own_number}").read_bytes()
        if got != wanted:
            at = next((i for i, (x, y) in enumerate(zip(got, wanted)) if x != y), min(len(got), len(wanted)))
            errors.append(f"{t}: {what} is not the same ({len(got)} and {len(wanted)} bytes, first difference at {at:#x})")

    for p in programs:
        for slot, game_name in ((1, "new game"), (2, "changed game")):
            for t in targets: compare(f"the {game_name} of `{p}`", t, f"{p}{slot}", 3, f"own{slot}", 3)
        # loaded and saved by DOS, then by the SDL version: as if the SDL version had done both
        compare(f"the game that `{p}` loaded and saved again", first, f"{p}_back", 3, "own2", 4)
    if len(programs) == 2:
        for directory, numbers in (("OWN", range(1, 6)), ("SDL", range(3, 6)), ("OTHER", range(3, 6))):
            for n in numbers:
                original, ours = (dos_save(p, directory, n).read_bytes() for p in ("original", "dos"))
                places = real_differences(original, ours, (saves[first] / f"savegame.{n}").read_bytes())
                if places: errors.append(f"dos: {directory}/SAVEGAME.{n} is not what the original saves: {len(places)} bytes, the first at "
                                         f"{places[0]:#x} ({len(original)} and {len(ours)} bytes)")
    return errors


def archive_checksums(game):
    """What the test `archive` prints, made with Python's zipfile."""
    path = next(p for p in pathlib.Path(game).iterdir() if p.name.lower() == "sttng.zip")
    with zipfile.ZipFile(path) as z:
        files = {i.filename.lower(): i for i in z.infolist()}
        return {"archive" + ending: "%08x" % zlib.crc32(b"".join(n.encode() + z.read(files[n]) for n in sorted(files) if n.endswith(ending)))
                for ending in ARCHIVE}


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--targets", default=",".join([*(WINDOWS if os.name == "nt" else ()), *LINUX, *PROGRAMS]))
    p.add_argument("--tests", default=",".join(TESTS))
    p.add_argument("--game", default=os.environ.get("TREK_GAME") or str(R / "original/stunity/cd"))
    p.add_argument("--no-build", action="store_true")
    p.add_argument("--update", action="store_true")
    p.add_argument("--dosbox")
    a = p.parse_args()
    targets, tests = [t for t in a.targets.split(",") if t], [t for t in a.tests.split(",") if t]
    programs = [p for p in PROGRAMS if p in targets]
    targets = [t for t in targets if t not in PROGRAMS]
    dosbox = None
    if programs and not dos.W.is_dir():
        print(f"{', '.join(programs)}: left out, no Watcom compiler (vendor/WATCOM10)")
        programs = []
    if programs:
        try: dosbox = dos.find_dosbox(a.dosbox)
        except SystemExit as e:
            print(f"{', '.join(programs)}: left out, {e}")
            programs = []
    if "original" in programs:
        for needed in (original_file(a.game), R / "tools/re/tables/funcs.tsv", R / "tools/re/tables/func_modules.tsv", R / "tools/re/tables/globals_ghidra.tsv"):
            if not needed.is_file():
                print(f"original: left out, no {needed}")
                programs.remove("original")
                break
    for t in targets:
        if t not in LINUX and t not in WINDOWS: sys.exit(f"no target {t}")
    for t in [t for t in targets if t in LINUX]:
        if shell(t, "have")[0]:
            print(f"{t}: left out, no compiler (tools/setup_cross.sh)")
            targets.remove(t)
    if not targets: sys.exit("nothing to test (dos and original need another target beside them)")
    problems = 0
    if not a.no_build:
        build = lambda t: dos_build() if t == "dos" else original_build(a.game) if t == "original" else windows_build(t) if t in WINDOWS else shell(t, "build", seconds=1800)
        all_targets = targets + programs
        with cf.ThreadPoolExecutor(3) as pool:
            for t, (code, text) in zip(all_targets, pool.map(build, all_targets)):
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
        if programs and not all((d / "savegame.5").is_file() for d in saves.values()):
            print(f"{', '.join(programs)}: saved games not exchanged, a target has not saved its own")
            problems += 1
        elif programs:
            errors = exchange(programs, targets, saves, a.game, dosbox)
            for e in errors: print(e)
            problems += len(errors)
            print(f"{' and '.join(programs)}: saved games " + ("not exchanged" if errors else f"exchanged with {', '.join(targets)}"))
            if len(programs) == 2 and not errors: print("dos: saves the same games as the original")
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
