"""Put a build into the archive that a release offers: build/release/trek-VERSION-PLATFORM.zip (.tar.gz for Linux and macOS).

    python tools/package.py PLATFORM [--version v1.0]
PLATFORM is one of the names in PACKAGES.  Build first: dos-original and dos-modern with tools/build_trek_dos.py --build-only,
windows-win16-watcom and windows-win32-watcom with tools/build_trek_win.py, the others with
tools/build_trek_sdl.py --release --static --build-only (and --bits 32).  .github/workflows/build.yml does all of it.
An archive holds the program and a README.txt, and nothing of the game."""
import argparse, io, os, pathlib, plistlib, re, shutil, subprocess, sys, tarfile, time, zipfile
import version as versions

R = pathlib.Path(__file__).resolve().parents[1]
OUT = R / "build/release"

ABOUT = """Star Trek: The Next Generation - A Final Unity
A rebuild of the 1995 game's program from decompiled source. Version {version}

The game itself is not included: you need your own CD of the MS-DOS version, or a copy of all of its files.

"""
DOS = """MS-DOS version: {kind}

{about}
1. Install the game from its CD, if it is not installed yet.
2. Copy TREK.EXE and DOS4GW.EXE into the directory of the installed game (the one with STTNG.INI).
3. Leave the CD in its drive and start TREK.
"""
ORIGINAL = """This is the program of 1995 again, with its bugs, for those who want the game exactly as it was. The other MS-DOS archive, dos-modern, has them fixed.
"""
MODERN = """This is the game of 1995, with the bugs fixed that could crash it or spoil its memory. TREK --version tells which version it is, and TREK --script FILE plays from a script.
The other MS-DOS archive, dos-original, is the program as it was.
"""
SDL = """{name} version

Start it with the directory of the CD, or of your copy of it (the one with STTNG.ZIP):

    {start}

{more}Options, saved games and crash reports are kept in a directory of your own user account ("A Final Unity").
--save DIRECTORY keeps them somewhere else.
"""
WATCOM = """{name}

{about}
1. Copy {program} into a directory of its own on the hard disk. Options and saved games are kept there.
2. Start it there with the drive of the CD, or with the directory of your copy of it (the one with STTNG.ZIP), or with an image of it (.ISO):

    {program} D:

Or copy {program} into your copy of the CD and start it there.
"""
WIN16 = """This is a Windows 3.1 program with a 32-bit extender in it. Windows must run in 386 enhanced mode.
"""
WIN32 = """This is a program for the first 32-bit Windows systems: it needs nothing but Windows itself. It was tried on Windows 98 and on newer Windows, but not on NT 3.1.
On today's Windows the SDL versions (windows-x64-sdl and windows-x86-sdl) are the better choice.
"""
WINDOWS = "Or copy trek.exe into your copy of the CD and double-click it there.\n\n"
MACOS = """macOS version (Apple silicon)

1. The program is not signed by a registered developer, so macOS blocks it after a download. To allow it, once, in a terminal:

    xattr -dr com.apple.quarantine "A Final Unity.app"

2. Move "A Final Unity.app" into your copy of the CD (the directory with STTNG.ZIP) and open it there.

Or start it in a terminal with the directory of the CD:

    "A Final Unity.app/Contents/MacOS/trek" /path/to/the/cd

Options, saved games and crash reports are kept in ~/Library/Application Support/A Final Unity.
"""
APP = "A Final Unity.app"
# platform: files (name in the archive: built file), the text for README.txt
PACKAGES = {
    "dos-original": ({"TREK.EXE": "build/dos_link/trek.exe", "DOS4GW.EXE": "vendor/WATCOM10/bin/dos4gw.exe"}, DOS.format(kind="dos-original", about=ORIGINAL)),
    "dos-modern": ({"TREK.EXE": "build/dos_modern/trek.exe", "DOS4GW.EXE": "vendor/WATCOM10/bin/dos4gw.exe"}, DOS.format(kind="dos-modern", about=MODERN)),
    "windows-win16-watcom": ({"TREK16.EXE": "build/win/trek16.exe"}, WATCOM.format(name="Windows 3.1 version", program="TREK16.EXE", about=WIN16)),
    "windows-win32-watcom": ({"TREKWIN.EXE": "build/win/trekwin.exe"}, WATCOM.format(name="Windows NT 3.1 and Windows 95 version", program="TREKWIN.EXE", about=WIN32)),
    "windows-x64-sdl": ({"trek.exe": "build/sdl/windows64-release-static/trek.exe"}, SDL.format(name="Windows (64-bit, SDL)", start="trek.exe D:\\", more=WINDOWS)),
    "windows-x86-sdl": ({"trek.exe": "build/sdl/windows32-release-static/trek.exe"}, SDL.format(name="Windows (32-bit, SDL)", start="trek.exe D:\\", more=WINDOWS)),
    "windows-arm64-sdl": ({"trek.exe": "build/sdl/windows64-release-static/trek.exe"}, SDL.format(name="Windows (ARM, SDL)", start="trek.exe D:\\", more=WINDOWS)),
    "linux-x64": ({"trek": "build/sdl/linux64-release-static/trek"}, SDL.format(name="Linux (64-bit)", start="./trek /path/to/the/cd", more="")),
    "macos-arm64": ({APP + "/Contents/MacOS/trek": "build/sdl/darwin64-release-static/trek", APP + "/Contents/Resources/trek.icns": "assets/icon/trek.icns"}, MACOS),
}


def mac_app(contents, version):
    """Adds the description of the app (its name, its icon) and, on a Mac, a signature without a name, which Apple silicon asks for."""
    number = re.search(r"\d+(\.\d+)*", version) if version.startswith("v") else None
    number = number[0] if number else "0"
    contents[APP + "/Contents/Info.plist"] = plistlib.dumps({
        "CFBundleName": "A Final Unity", "CFBundleDisplayName": "A Final Unity", "CFBundleIdentifier": "org.obsoletemadness.afinalunity",
        "CFBundleExecutable": "trek", "CFBundleIconFile": "trek", "CFBundlePackageType": "APPL", "CFBundleInfoDictionaryVersion": "6.0",
        "CFBundleShortVersionString": number, "CFBundleVersion": number, "LSMinimumSystemVersion": "11.0", "NSHighResolutionCapable": True,
        "LSApplicationCategoryType": "public.app-category.adventure-games"})
    if sys.platform != "darwin": return
    work = OUT.parent / "macos-app"
    shutil.rmtree(work, ignore_errors=True)
    for f, data in contents.items():
        if not f.startswith(APP): continue
        (work / f).parent.mkdir(parents=True, exist_ok=True)
        (work / f).write_bytes(data)
    (work / APP / "Contents/MacOS/trek").chmod(0o755)
    subprocess.run(["iconutil", "--convert", "iconset", "--output", str(work / "check.iconset"), str(work / APP / "Contents/Resources/trek.icns")], check=True)
    subprocess.run(["codesign", "--force", "--sign", "-", str(work / APP)], check=True)
    subprocess.run(["codesign", "--verify", "--strict", "--verbose", str(work / APP)], check=True)
    for f in (work / APP).rglob("*"):
        if f.is_file(): contents[f.relative_to(work).as_posix()] = f.read_bytes()


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("platform", choices=PACKAGES)
    p.add_argument("--version")
    a = p.parse_args()
    if a.version: os.environ["TREK_VERSION"] = a.version
    version = versions.version()
    files, text = PACKAGES[a.platform]
    missing = [f for f in files.values() if not (R / f).is_file()]
    if missing: sys.exit(f"not built: {', '.join(missing)}")
    unix = a.platform.startswith(("linux", "macos"))
    text = ABOUT.format(version=version) + text
    contents = {name: (R / f).read_bytes() for name, f in files.items()}
    contents["README.txt"] = text.replace("\n", "\n" if unix else "\r\n").encode("ascii")
    if a.platform.startswith("macos"): mac_app(contents, version)
    OUT.mkdir(parents=True, exist_ok=True)
    name = f"trek-{version}-{a.platform}"
    archive = OUT / (name + (".tar.gz" if unix else ".zip"))
    if unix:
        with tarfile.open(archive, "w:gz") as t:           # a zip would lose the mark that says that trek is a program
            for f, data in contents.items():
                info = tarfile.TarInfo(f"{name}/{f}")
                info.size, info.mode, info.mtime = len(data), 0o755 if f.endswith("trek") else 0o644, int(time.time())
                t.addfile(info, io.BytesIO(data))
    else:
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
            for f, data in contents.items(): z.writestr(f if a.platform.startswith("dos") or a.platform.endswith("watcom") else f"{name}/{f}", data)
    print(archive.relative_to(R).as_posix(), archive.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
