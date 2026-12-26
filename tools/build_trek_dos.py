"""Build the source tree with Watcom (10.0) into the two DOS programs and launch one under DOSBox.

  dos-original   build/dos_link/trek.exe     the program of 1995 again: its bytes where possible, its bugs, no version, no options
  dos-modern     build/dos_modern/trek.exe   the same source with TREK_MODERN: the bugs fixed (FIX_1995_BUGS), a version (tools/version.py) and
                                             TREK [--script FILE [--log FILE]] [--version] (docs/playthrough.md)

Pipeline (all steps reuse tools/src, so flags/compilers match verify_trek.py):
  1. tools/src/link_trek.py            compile every src/ source, link trek.exe with Watcom's libraries; --modern for dos-modern
  2. stage build/dos_run/              copy the original install (STTNGINS) + trek.exe + DOS/4GW
  3. launch DOSBox(-X)                 mount build/dos_run as C:, original/stunity/cd as D:, run TREK.EXE

Usage:
    python tools/build_trek_dos.py                # build both + run dos-modern
    python tools/build_trek_dos.py --original     # build dos-original + run it
    python tools/build_trek_dos.py --modern       # build dos-modern + run it
    python tools/build_trek_dos.py --build-only   # build + stage, no emulator
    python tools/build_trek_dos.py --run-only     # skip compile, stage + launch the last build
    python tools/build_trek_dos.py --dosbox C:/DOSBox-X/dosbox-x.exe --cycles max

DOSBox is located via --dosbox, $DOSBOX, PATH, then common install folders.
Watcom tools are run unsandboxed Windows binaries; nothing here touches original/ (it is only copied from).
"""
import argparse
import os
import pathlib
import re
import shutil
import subprocess
import sys

R = pathlib.Path(__file__).resolve().parents[1]
W = R / "vendor/WATCOM10"
OUT = {"original": R / "build/dos_link", "modern": R / "build/dos_modern"}
RUN = R / "build/dos_run"
ORIG_CD = pathlib.Path(os.environ.get("TREK_GAME") or R / "original/stunity/cd")    # TREK_GAME: the directory of the game's CD
ORIG_INSTALL = ORIG_CD / "STTNGINS"
PY = sys.executable
CD_DRIVE = "D"   # DOS drive letter the original CD-ROM image folder is mounted as
CD_LABEL = "STTNG"

DOSBOX_CANDIDATES = [
    "C:/DOSBox-X/dosbox-x.exe",
    "C:/DOSBox-Automation/app/dosbox-automation-0.85.1/dosbox.exe",
    "C:/Program Files/DOSBox-X/dosbox-x.exe",
    "C:/Program Files (x86)/DOSBox-0.74-3/DOSBox.exe",
    "C:/Program Files/DOSBox-Staging/dosbox.exe",
]


def run(cmd, **kw):
    print(">", " ".join(str(c) for c in cmd), flush=True)
    return subprocess.run([str(c) for c in cmd], cwd=R, **kw)


def build(kind):
    """Compile + link dos-original or dos-modern; returns True when its trek.exe exists afterwards."""
    out = OUT[kind]
    out.mkdir(parents=True, exist_ok=True)
    for stale in out.glob("src_*.obj"):      # objects of deleted sources (e.g. the old *_near/*_exact drafts) must not be linked
        stale.unlink()
    if run([PY, "tools/src/link_trek.py", *(["--modern"] if kind == "modern" else [])]).returncode:
        return False
    undefined = (out / "undefined.tsv").read_text()
    if undefined:
        print("undefined symbols:\n" + undefined, file=sys.stderr)
        return False
    exe = out / "trek.exe"
    if not exe.is_file():
        print(f"link produced no trek.exe: see link.log and undefined.tsv in {out.relative_to(R).as_posix()}", file=sys.stderr)
        return False
    print(f"built dos-{kind}: {exe} ({exe.stat().st_size} bytes)")
    return True


DEFAULT_INI = """; Star Trek: The Next Generation, IBM Version.
Audio=SB16
Port=0x220
IRQ=0x5
DMA=0x1
Video=HI16
Sound=OFF
Music=OFF
Voices=OFF
Movies=ON
Advice=0x0
VolMusic=0x7fff
VolSound=0x7fff
Dialogs=ON
Scale=ON
DPixel=OFF
Path=
CD=
UniVESA=ON  
"""


def patch_ini(path_value, cd_value):
    """Point STTNG.INI at the mounted CD-ROM (Path= resource archive/install dir, CD= movie/data drive), keeping other keys."""
    ini = RUN / "STTNG.INI"
    if ini.is_file():
        raw = ini.read_bytes()
        # Previous Windows builds doubled CRs and introduced more blank lines on each staging pass.
        if b"\r\r\n" in raw:
            source_lines = [line.decode("latin-1") for line in re.findall(rb"[^\r\n]+", raw)]
        else:
            source_lines = raw.decode("latin-1").splitlines()
    else:
        source_lines = DEFAULT_INI.splitlines()
    lines, seen = [], set()
    for ln in source_lines:
        key = ln.split("=", 1)[0].strip().lower() if "=" in ln else ""
        if key == "path":
            ln = f"Path={path_value}"; seen.add("path")
        elif key == "cd":
            ln = f"CD={cd_value}"; seen.add("cd")
        lines.append(ln)
    if "path" not in seen:
        lines.append(f"Path={path_value}")
    if "cd" not in seen:
        lines.append(f"CD={cd_value}")
    ini.write_bytes(("\r\n".join(lines) + "\r\n").encode("latin-1"))


def stage(kind):
    """Copy the original install (CONFIG, OVL, drivers, ...) plus the freshly linked TREK.EXE and DOS/4GW into build/dos_run."""
    if not ORIG_INSTALL.is_dir():
        sys.exit(f"missing {ORIG_INSTALL}")
    if not (ORIG_CD / "STTNG.ZIP").is_file():
        sys.exit(f"missing {ORIG_CD / 'STTNG.ZIP'}: the CD image folder must contain the game's resource archive")
    RUN.mkdir(parents=True, exist_ok=True)
    for f in ORIG_INSTALL.iterdir():
        if f.is_file():
            shutil.copy2(f, RUN / f.name)
    shutil.copy2(OUT[kind] / "trek.exe", RUN / "TREK.EXE")
    for cand in (W / "bin/dos4gw.exe", W / "binw/dos4gw.exe"):
        if cand.is_file():
            shutil.copy2(cand, RUN / "DOS4GW.EXE")
            break
    patch_ini(f"{CD_DRIVE}:\\", f"{CD_DRIVE}:\\")
    print(f"staged {RUN}")


def find_dosbox(explicit):
    cands = [explicit, os.environ.get("DOSBOX")]
    for c in cands:
        if c and (pathlib.Path(c).is_file() or shutil.which(c)):
            return c
    for name in ("dosbox-x", "dosbox-staging", "dosbox"):
        if shutil.which(name):
            return shutil.which(name)
    for c in DOSBOX_CANDIDATES:
        if pathlib.Path(c).is_file():
            return c
    sys.exit("DOSBox not found: pass --dosbox or set $DOSBOX")


def launch(dosbox, cycles, exe_name, extra):
    conf = RUN / "dosbox_trek.conf"
    conf.write_text("\n".join([
        "[sdl]", "fullscreen=false",
        "[cpu]", "core=auto", f"cycles={cycles}",
        "[dosbox]", "memsize=32",
        "[autoexec]",
        "@echo off",
        f"mount c \"{RUN}\"",
        f"mount {CD_DRIVE.lower()} \"{ORIG_CD}\" -t cdrom -label {CD_LABEL}",   # real CD-ROM drive: MSCDEX answers the game's CD checks
        f"{CD_DRIVE.lower()}:",
        #"dir /w > nul",
        "c:",
        "set DOS4G=QUIET",
        f"{exe_name} {extra}".strip(),
        "pause",
        #"exit",
    ]) + "\n", "utf-8")
    print(f"launching {dosbox} with {conf}")
    subprocess.Popen([str(dosbox), "-conf", str(conf)], cwd=RUN)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--build-only", action="store_true", help="build and stage, do not launch DOSBox")
    which = ap.add_mutually_exclusive_group()
    which.add_argument("--original", action="store_const", dest="kind", const="original", help="only dos-original")
    which.add_argument("--modern", action="store_const", dest="kind", const="modern", help="only dos-modern")
    ap.add_argument("--run-only", action="store_true", help="skip the build; stage and launch the last build")
    ap.add_argument("--dosbox", help="path to dosbox / dosbox-x")
    ap.add_argument("--cycles", default="max", help="DOSBox cycles setting (default: max)")
    ap.add_argument("--exe", default="TREK.EXE", help="executable to run in the staged dir (e.g. STTNG.EXE for the original)")
    ap.add_argument("args", nargs="*", help="arguments passed to the game")
    a = ap.parse_args()

    if not a.run_only:
        sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent / "src"))
        import check_globals
        if check_globals.main():
            sys.exit("two original variables share a name (above): they would share storage, rename one")
        if not all([build(kind) for kind in ([a.kind] if a.kind else OUT)]):
            return 1
    kind = a.kind or "modern"
    if not (OUT[kind] / "trek.exe").is_file() and a.exe.upper() == "TREK.EXE":
        sys.exit(f"dos-{kind} is not built: run without --run-only first")
    if a.build_only and not ORIG_INSTALL.is_dir():
        print(f"not staged: no game in {ORIG_CD}")
        return 0
    stage(kind)
    if a.build_only:
        return 0
    launch(find_dosbox(a.dosbox), a.cycles, a.exe, " ".join(a.args))
    return 0


if __name__ == "__main__":
    sys.exit(main())
