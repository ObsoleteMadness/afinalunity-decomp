"""Builds ScummVM with the game as an engine: build/scummvm/out/scummvm(.exe).

    python tools/build_scummvm.py                        build
    python tools/build_scummvm.py --run                  and start the game's directory (--game or TREK_GAME)
    python tools/build_scummvm.py --run --game "A Final Unity.iso"
    python tools/build_scummvm.py --run --speed 100 --script tools/playthrough/story.txt

The engine is src/platform/scummvm; ScummVM itself is the submodule vendor/scummvm and stays as it is:  git submodule update --init vendor/scummvm
ScummVM only finds engines in its own directory engines/, so this script lays out a source tree of links in build/scummvm/source.
The game is compiled apart, with its own options, into a library whose names get a prefix, except for those of trek_game.h and host.h.

Needs GCC, make and a shell: on Windows MSYS2 (MSYS2_ROOT, default C:/msys64; packages make, mingw-w64-ucrt-x86_64-gcc), and SDL 2, which is
downloaded there.  Not for distribution, and not for ScummVM's own repository: see docs/scummvm.md."""
import argparse, hashlib, os, pathlib, shutil, subprocess, sys, tarfile, urllib.request
from version import version
R = pathlib.Path(__file__).resolve().parents[1]
SCUMMVM, ENGINE, OUT = R / "vendor/scummvm", R / "src/platform/scummvm/engine", R / "build/scummvm"
WINDOWS = os.name == "nt"
MSYS = pathlib.Path(os.environ.get("MSYS2_ROOT") or "C:/msys64")
SDL = "2.32.10"
SDL_SHA256 = "83a5d74012311edc3c0d40ea6faecbe57ad692aa033fa5dc273cc937e3938ff2"
OPTIONS = ["--disable-all-engines", "--enable-engine=trek", "--disable-detection-full", "--enable-release", "--disable-debug", "--disable-updates",
           "--disable-cloud", "--disable-libcurl", "--disable-sdlnet", "--disable-tts", "--disable-taskbar"]


def tool(name):
    """A program of the virtual environment (cmake, ninja) or of the PATH."""
    return shutil.which(name, path=str(pathlib.Path(sys.executable).parent)) or shutil.which(name) or sys.exit(f"{name} is missing: pip install cmake ninja")


def environment():
    env = dict(os.environ)
    if WINDOWS:
        if not (MSYS / "ucrt64/bin/g++.exe").is_file(): sys.exit(f"MSYS2 with GCC is missing: {MSYS} (MSYS2_ROOT)")
        env.update(MSYSTEM="UCRT64", CHERE_INVOKING="1", PATH=os.pathsep.join([str(MSYS / "ucrt64/bin"), str(MSYS / "usr/bin"), env["PATH"]]))
    return env


def shell(command, folder, env):
    program = str(MSYS / "usr/bin/bash.exe") if WINDOWS else "bash"
    subprocess.run([program, "-c", command], cwd=folder, env=env, check=True)


def shell_path(path):
    """C:/x as MSYS2's shell writes it: configure puts it into a list with colons."""
    return f"/{path.drive[0].lower()}{path.as_posix()[2:]}"


def sdl():
    """SDL 2 for MinGW, from its release."""
    folder, archive = OUT / f"SDL2-{SDL}", OUT / f"SDL2-devel-{SDL}-mingw.tar.gz"
    if not folder.is_dir():
        if not archive.is_file(): urllib.request.urlretrieve(f"https://github.com/libsdl-org/SDL/releases/download/release-{SDL}/{archive.name}", archive)
        if hashlib.sha256(archive.read_bytes()).hexdigest() != SDL_SHA256: sys.exit(f"{archive} is damaged: delete it and try again")
        with tarfile.open(archive) as tar: tar.extractall(OUT, filter="data")
    return folder / "x86_64-w64-mingw32"


def link(target, place):
    """A link to a directory (on Windows a junction, which needs no rights), or a copy of a file that has changed."""
    if target.is_file():
        if not place.is_file() or place.read_bytes() != target.read_bytes(): shutil.copy2(target, place)
    elif not place.exists():
        if WINDOWS:
            import _winapi
            _winapi.CreateJunction(str(target), str(place))
        else: place.symlink_to(target, target_is_directory=True)


def lay_out(source):
    """ScummVM's tree with one more engine."""
    if not (SCUMMVM / "configure").is_file(): sys.exit("ScummVM is missing: git submodule update --init vendor/scummvm")
    engines = source / "engines"
    engines.mkdir(parents=True, exist_ok=True)
    for path in SCUMMVM.iterdir():
        if path.name not in ("engines", ".git"): link(path, source / path.name)
    for path in (SCUMMVM / "engines").iterdir(): link(path, engines / path.name)
    link(ENGINE, engines / "trek")


def game_library(env):
    """The game as a library whose names cannot meet ScummVM's: all but the interface and the C++ library's get a prefix."""
    folder = OUT / "game"
    subprocess.run([tool("cmake"), "-S", str(R / "src"), "-B", str(folder), "-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={tool('ninja')}", "-DTREK_SCUMMVM=ON", f"-DTREK_VERSION={version()}",
                    "-DCMAKE_BUILD_TYPE=Release", f"-DCMAKE_C_COMPILER={shutil.which('gcc', path=env['PATH'])}", f"-DCMAKE_CXX_COMPILER={shutil.which('g++', path=env['PATH'])}"], check=True, env=env, stdout=subprocess.DEVNULL)
    subprocess.run([tool("cmake"), "--build", str(folder), "--target", "trek_scummvm"], check=True, env=env)
    archive, renamed, names = folder / "libtrek_scummvm.a", folder / "libtrek_renamed.a", folder / "names.txt"
    if renamed.is_file() and renamed.stat().st_mtime > archive.stat().st_mtime: return renamed
    def defined(*options):
        lines = subprocess.run([shutil.which("nm", path=env["PATH"]), "--defined-only", "-g", *options, str(archive)], check=True, env=env, capture_output=True, text=True).stdout
        return [line.split(None, 2)[2] for line in lines.splitlines() if len(line.split(None, 2)) == 3]
    found, new_names = set(), {}
    for name, plain in zip(defined(), defined("-C")):
        short = plain.split("(")[0]
        if short in INTERFACE: found.add(short)
        elif "std::" not in plain and "__gnu_cxx::" not in plain: new_names[name] = PREFIX + name
    if found != set(INTERFACE): sys.exit(f"The game's interface is not complete: {set(INTERFACE) - found}")
    names.write_text("".join(f"{old} {new}\n" for old, new in sorted(new_names.items())))
    subprocess.run([shutil.which("objcopy", path=env["PATH"]), f"--redefine-syms={names}", str(archive), str(renamed)], check=True, env=env)
    return renamed


PREFIX = "trekgame_"
INTERFACE = ["trek_run", "trek_quit", "trek_error", "input_key", "input_shift", "input_forget_keys", "input_mouse_move", "input_mouse_button",
             "video_repaint"]


def build(jobs):
    env, source, out = environment(), OUT / "source", OUT / "out"
    out.mkdir(parents=True, exist_ok=True)
    options = list(OPTIONS)
    if WINDOWS: options.append(f"--with-sdl-prefix={shell_path(sdl())}")
    lay_out(source)
    game = game_library(env)
    if not (out / "config.mk").is_file(): shell("../source/configure " + " ".join(options), out, env)
    program = out / ("scummvm.exe" if WINDOWS else "scummvm")
    if program.is_file() and program.stat().st_mtime < game.stat().st_mtime: program.unlink()
    shell(f"make -j{jobs} TREK_GAME_LIBRARY='{game.as_posix()}' TREK_SOURCE='{(R / 'src').as_posix()}'", out, env)
    if WINDOWS:
        shutil.copy2(sdl() / "bin/SDL2.dll", out)
        for name in ("libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll", "zlib1.dll"):
            if (MSYS / "ucrt64/bin" / name).is_file(): shutil.copy2(MSYS / "ucrt64/bin" / name, out)
    print("built", program.relative_to(R).as_posix())
    return program


def command(program, game, saves, speed, script, record=None):
    """The command that starts the game with settings of its own: the player's scummvm.ini is not touched."""
    game = pathlib.Path(game).resolve()
    if game.is_file(): game = game.parent                # ScummVM is given a directory, and the engine finds the CD image in it
    saves.mkdir(parents=True, exist_ok=True)
    settings = saves / "scummvm.ini"
    lines = ["[scummvm]", f"savepath={saves}", "gui_return_to_launcher_at_exit=false", "", "[finalunity]", "engineid=trek", "gameid=finalunity",
             f"path={game}", f"trek_speed={speed}"]
    if script: lines.append(f"trek_script={pathlib.Path(script).resolve()}")
    if record: lines.append(f"trek_record={pathlib.Path(record).resolve()}")
    settings.write_text("\n".join(lines) + "\n", encoding="utf8")
    return [str(program), f"--config={settings}", "finalunity"]


def run(program, game, saves, speed, script, record=None):
    return subprocess.run(command(program, game, saves, speed, script, record), cwd=saves).returncode


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--run", action="store_true")
    p.add_argument("--no-build", action="store_true")
    p.add_argument("--jobs", type=int, default=max(2, (os.cpu_count() or 4) - 4))
    p.add_argument("--game", default=os.environ.get("TREK_GAME") or str(R / "original/stunity/cd"), help="a copy of the CD, or its image (.iso)")
    p.add_argument("--saves", type=pathlib.Path, default=OUT / "saves", help="the directory for scummvm.ini and the saved games")
    p.add_argument("--speed", type=int, default=1)
    p.add_argument("--script")
    p.add_argument("--record", help="writes what is played to this file, as a script")
    a = p.parse_args()
    program = OUT / "out" / ("scummvm.exe" if WINDOWS else "scummvm") if a.no_build else build(a.jobs)
    return run(program, a.game, a.saves.resolve(), a.speed, a.script, a.record) if a.run else 0


if __name__ == "__main__": sys.exit(main())
