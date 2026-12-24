#!/usr/bin/env python3
"""Full decompile of the DOS binary STTNG.OVL, from the original file to build/dos/modules/.  For reference only: src/ is not made from it.

Steps (each one can be run alone with --from):

1. analyze   RetroKit: LE loader, Watcom calling convention, library signatures, prototype recovery
             -> build/retrokit/sttng/ (the workspace `retrokit mcp` serves)
2. names     tools/re/labels.txt -> the workspace's notes/names_labels.csv, applied by `retrokit names`
3. classes   tools/re/ReconstructClasses.java on the workspace's Ghidra project
             -> build/dos/{classes.h, all.cpp, funcs.tsv}
4. split     tools/dos/partition.py -> build/dos/modules/<dir>/<module>.cpp

  python tools/dos/decompile.py [--from analyze|names|classes|split]

Needs Ghidra ($GHIDRA_INSTALL_DIR) and `retrokit` ($RETROKIT, else from the path; https://github.com/nautilusbits/retrokit, then
`retrokit install-loader`).  Afterwards `python tools/src/func_extents.py --write` corrects the lists of functions in tools/re/tables/.
"""
import argparse
import os
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent.parent
GHIDRA = os.environ.get("GHIDRA_INSTALL_DIR")          # the directory of Ghidra 12.x, with support/analyzeHeadless in it
if not GHIDRA: sys.exit("set GHIDRA_INSTALL_DIR to the directory of Ghidra")
HOME = pathlib.Path(GHIDRA)

OVL = ROOT / "original/stunity/cd/STTNGINS/STTNG.OVL"
WS = ROOT / "build/retrokit/sttng"
OUT = ROOT / "build/dos"
STEPS = ("analyze", "names", "classes", "split")


def run(*cmd):
    """Run one pipeline command with Ghidra in the environment; stop on failure."""
    env = dict(os.environ, GHIDRA_INSTALL_DIR=str(HOME), PYTHONIOENCODING="utf-8")
    print("+", " ".join(str(c) for c in cmd), flush=True)
    subprocess.run([str(c) for c in cmd], check=True, env=env, cwd=ROOT, stdin=subprocess.DEVNULL)


def write_names():
    """Turn tools/re/labels.txt into a RetroKit name-proposal CSV ([inf] names are guesses)."""
    notes = WS / "notes"
    notes.mkdir(parents=True, exist_ok=True)
    rows = ["addr,name,confidence,comment"]
    for line in (ROOT / "tools/re/labels.txt").read_text("utf-8").splitlines():
        text, _, note = line.partition("#")
        parts = text.split()
        if len(parts) < 2:
            continue
        note = note.strip().replace(",", ";").replace('"', "'")
        rows.append("%08x,%s,%s,%s" % (int(parts[0], 16), parts[1], "G" if "[inf]" in note else "V", note))
    (notes / "names_labels.csv").write_text("\n".join(rows) + "\n", "utf-8")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--from", dest="start", choices=STEPS, default=STEPS[0])
    start = STEPS.index(ap.parse_args().start)
    retrokit = os.environ.get("RETROKIT") or shutil.which("retrokit")
    if not retrokit:
        sys.exit("retrokit is not on the path: install it or set RETROKIT")
    if start <= 0:
        shutil.rmtree(WS, ignore_errors=True)
        (WS / "notes").mkdir(parents=True)
        write_names()                                   # names go in with the first analysis (--names), not as a second pass
        run(retrokit, "analyze", OVL, "-o", WS, "--names", WS / "notes")
    if start == 1:                                      # re-applying to an existing project: fails on data labels that already exist
        write_names()
        run(retrokit, "names", WS)
    if start <= 2:
        OUT.mkdir(parents=True, exist_ok=True)
        headless = HOME / "support" / ("analyzeHeadless.bat" if os.name == "nt" else "analyzeHeadless")
        run(headless, WS / "ghidra_project", "Game", "-process", "-noanalysis", "-scriptPath", ROOT / "tools/re",
            "-postScript", "ReconstructClasses.java", ROOT / "tools/re/classes.txt", OUT)
    run(sys.executable, "-I", ROOT / "tools/dos/partition.py")


if __name__ == "__main__":
    main()
