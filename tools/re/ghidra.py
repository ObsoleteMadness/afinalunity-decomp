"""Run the Ghidra headless analyzer of $GHIDRA_INSTALL_DIR (Ghidra 12.2 was used; it needs a JDK 21 or later).

Projects live in build/ghidra/ (gitignored). Scripts in tools/re/ are on the script path.

  python tools/re/ghidra.py <project> [analyzeHeadless args...]

Example: import the flat LE image from le_loader.py and decompile with SeedExport.java:
  python tools/re/ghidra.py sttng -import build/re/flat.bin -overwrite ^
      -loader BinaryLoader -loader-baseAddr 0x10000 -processor x86:LE:32:default ^
      -postScript SeedExport.java build/re/funcs.txt build/re/names.txt build/re/out.c 10000-60000
"""
import os, pathlib, subprocess, sys

GHIDRA = os.environ.get("GHIDRA_INSTALL_DIR")          # the directory of Ghidra 12.x, with support/analyzeHeadless in it
if not GHIDRA: sys.exit("set GHIDRA_INSTALL_DIR to the directory of Ghidra")
HOME = pathlib.Path(GHIDRA)

ROOT = pathlib.Path(__file__).resolve().parent.parent.parent


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    exe = HOME / "support" / ("analyzeHeadless.bat" if os.name == "nt" else "analyzeHeadless")
    if not exe.exists():
        sys.exit("no " + str(exe))
    proj = ROOT / "build" / "ghidra"
    proj.mkdir(parents=True, exist_ok=True)
    cmd = [str(exe), str(proj), sys.argv[1],
           "-scriptPath", str(ROOT / "tools" / "re"), *sys.argv[2:]]
    sys.exit(subprocess.call(cmd))


if __name__ == "__main__":
    main()
