"""Build the source tree for this computer with SDL 3 (Windows with MSYS2's MinGW, Linux, macOS) and start it.

    python tools/build_trek_sdl.py                     build (build/sdl/<name>) and run
    python tools/build_trek_sdl.py --build-only
    python tools/build_trek_sdl.py --run-only          start the last build as it is
    python tools/build_trek_sdl.py --bits 32           Windows: the 32-bit compiler of MSYS2 (C:/msys64/mingw32)
    On Windows for ARM, 64 bits are ARM64, with MSYS2's Clang (clangarm64).
    python tools/build_trek_sdl.py --sanitize          AddressSanitizer (Linux and macOS)
    python tools/build_trek_sdl.py --release --static --test --build-only      what the releases do (tools/package.py)
    python tools/build_trek_sdl.py -- --script F.txt   options after -- go to the game (src/platform/sdl/main.cpp)

The game's files are read from $TREK_GAME, else original/stunity/cd; --game overrides both.  $MSYS2 is the directory of MSYS2 (C:/msys64).
Options and saved games go to build/sdl/save.  A copy of SDL 3 in build/sdl/deps/SDL3-<version> (its MinGW package) or an installed one is
used when there is one; otherwise CMake downloads SDL's source."""
import argparse, os, pathlib, platform, shutil, subprocess, sys
from version import version

R = pathlib.Path(__file__).resolve().parents[1]
OUT = R / "build/sdl"
MSYS = pathlib.Path(os.environ.get("MSYS2") or "C:/msys64")
MINGW = {32: (MSYS / "mingw32/bin", "i686-w64-mingw32"), 64: (MSYS / "ucrt64/bin", "x86_64-w64-mingw32")}
COMPILERS = ("gcc.exe", "g++.exe")
if os.name == "nt" and platform.machine() == "ARM64":
    MINGW[64], COMPILERS = (MSYS / "clangarm64/bin", "aarch64-w64-mingw32"), ("clang.exe", "clang++.exe")


def tool(name):
    """A build tool from this Python's environment (pip install cmake ninja), else from the path."""
    for d in (pathlib.Path(sys.executable).parent,):
        for n in (name, name + ".exe"):
            if (d / n).is_file(): return str(d / n)
    return shutil.which(name)


def run(exe, a, env):
    return subprocess.run([str(exe), a.game, "--save", str(OUT / "save"), *a.options], cwd=R, env=env).returncode


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--build-only", action="store_true")
    p.add_argument("--run-only", action="store_true")
    p.add_argument("--bits", type=int, choices=(32, 64), default=64)
    p.add_argument("--release", action="store_true")
    p.add_argument("--sanitize", action="store_true")
    p.add_argument("--static", action="store_true", help="SDL becomes part of the program")
    p.add_argument("--test", action="store_true", help="also build trek_tests and run the test that needs no game data")
    p.add_argument("--game", default=os.environ.get("TREK_GAME") or str(R / "original/stunity/cd"))
    p.add_argument("options", nargs="*")
    a = p.parse_args()
    windows = os.name == "nt"
    name = f"{platform.system().lower()}{a.bits}" + ("-release" if a.release else "") + ("-static" if a.static else "") + ("-sanitize" if a.sanitize else "")
    build = OUT / name
    exe = build / ("trek.exe" if windows else "trek")
    env = dict(os.environ)
    if windows: env["PATH"] = str(MINGW[a.bits][0]) + os.pathsep + env["PATH"]      # the compiler and its libraries
    if a.run_only:
        if not exe.is_file(): sys.exit(f"{exe.relative_to(R).as_posix()} is not built yet")
        return run(exe, a, env)
    cmake = tool("cmake") or sys.exit("CMake is missing: pip install cmake ninja")
    setup = [cmake, "-S", str(R / "src"), "-B", str(build), f"-DCMAKE_BUILD_TYPE={'RelWithDebInfo' if a.release else 'Debug'}",
             f"-DTREK_VERSION={version()}", f"-DTREK_SANITIZE={'ON' if a.sanitize else 'OFF'}", f"-DTREK_STATIC_SDL={'ON' if a.static else 'OFF'}"]
    if tool("ninja"): setup += ["-G", "Ninja", f"-DCMAKE_MAKE_PROGRAM={tool('ninja')}"]
    if windows:
        path, triple = MINGW[a.bits]
        c, cxx = [path / n for n in (COMPILERS if a.bits == 64 else ("gcc.exe", "g++.exe"))]
        if not cxx.is_file(): sys.exit(f"MSYS2's compiler is missing: {cxx}")
        setup += [f"-DCMAKE_C_COMPILER={c.as_posix()}", f"-DCMAKE_CXX_COMPILER={cxx.as_posix()}"]
        for d in sorted((OUT / "deps").glob("SDL3-*")):
            if (d / triple).is_dir(): setup += [f"-DCMAKE_PREFIX_PATH={(d / triple).as_posix()}"]
    elif a.bits == 32:
        setup += ["-DCMAKE_C_FLAGS=-m32", "-DCMAKE_CXX_FLAGS=-m32"]
    subprocess.run(setup, check=True, env=env, stdout=subprocess.DEVNULL)
    # leaves some of a desktop computer's processors free; CMAKE_BUILD_PARALLEL_LEVEL is CMake's own variable
    jobs = os.environ.get("CMAKE_BUILD_PARALLEL_LEVEL") or str(max(2, (os.cpu_count() or 4) - 4))
    subprocess.run([cmake, "--build", str(build), "--parallel", jobs], check=True, env=env)
    if a.test:
        subprocess.run([cmake, "--build", str(build), "--parallel", jobs, "--target", "trek_tests"], check=True, env=env)
        subprocess.run([str(build / exe.name.replace("trek", "trek_tests")), "layout"], check=True, env=env)
    print("built", exe.relative_to(R).as_posix())
    if a.build_only: return 0
    return run(exe, a, env)


if __name__ == "__main__":
    sys.exit(main())
