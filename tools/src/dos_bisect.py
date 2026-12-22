"""Find which trek/ code breaks the DOS build at run time, using the original binary as the oracle.

Each trial links trek.exe with a chosen set of trek/ functions replaced by the original's bytes (tools/src/image_obj.py --orig-from),
boots it in dosbox-automation (build/dos_run/rerun.ps1, which autostarts STTNG) and watches the files the game opens
(tools/re/dosbox_stage.py): a trial passes when a path matching --until (default: any .FVF movie, i.e. past the legal screen)
appears within --timeout seconds.

    python tools/src/dos_bisect.py --check                 # one trial with nothing replaced
    python tools/src/dos_bisect.py --check --orig file:*_near*.cpp
    python tools/src/dos_bisect.py --files                 # bisect over trek/ source files, then over that file's functions
    python tools/src/dos_bisect.py --reduce                # every culprit: shrink the all-original set while it still passes

Needs the DOSBox instance started by rerun.ps1 (API on port 8386).  Evidence tag: [obs]."""
import argparse
import os
import pathlib
import re
import subprocess
import sys
import time

R = pathlib.Path(__file__).resolve().parents[2]
os.environ.setdefault("DOSBOX_API_URL", "http://127.0.0.1:8386")
sys.path.insert(0, str(R / "tools/re"))
import dosbox_stage  # noqa: E402

PY = str(R / ".venv/Scripts/python.exe")
LIST = R / "build/dos_link/orig_list.txt"


def trial(entries, until, timeout):
    """Link with `entries` from the original, boot, and return (passed, last paths seen)."""
    LIST.write_text("\n".join(entries) + "\n")
    subprocess.run([PY, str(R / "tools/src/image_obj.py"), "--orig-from", str(LIST)], check=True, capture_output=True)
    p = subprocess.run([PY, str(R / "tools/src/link_trek.py"), "--no-compile"], capture_output=True, text=True)
    if "undefined symbols 0" not in p.stdout:
        raise SystemExit("link failed: " + p.stdout[-500:])
    subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(R / "build/dos_run/rerun.ps1")],
                   check=True, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)   # no pipes: DOSBox inherits them and never closes them
    t0 = time.time(); seen = set()
    while time.time() - t0 < timeout:
        try:
            names = dosbox_stage.open_files()
        except OSError:
            time.sleep(1); continue
        seen |= set(names)
        if any(re.search(until, n, re.I) for n in names):
            return True, sorted(seen)
        time.sleep(1)
    return False, sorted(seen)


def bisect(items, until, timeout, base=()):
    """Smallest subset of `items` that, taken from the original (with `base`), makes the trial pass: halves while it can."""
    cur = list(items)
    while len(cur) > 1:
        half = cur[:len(cur) // 2]
        ok, _ = trial(list(base) + half, until, timeout)
        print("  %d items, first half -> %s" % (len(cur), "pass" if ok else "fail"), flush=True)
        cur = half if ok else cur[len(cur) // 2:]
    return cur


def reduce(items, until, timeout, base=()):
    """Shrink `items` (taken from the original, with `base`) while the trial still passes: hands chunks back to trek/,
    halving the chunk size down to 1.  Finds every culprit, not only one (bisect() assumes exactly one)."""
    keep = list(items)
    size = max(1, len(keep) // 2)
    while True:
        i = 0
        while i < len(keep):
            chunk = keep[i:i + size]
            rest = keep[:i] + keep[i + size:]
            ok, _ = trial(list(base) + rest, until, timeout)
            print("  %d kept, try without %s%s -> %s" % (len(keep), chunk[0], " +%d" % (len(chunk) - 1) if len(chunk) > 1 else "",
                                                       "pass" if ok else "fail"), flush=True)
            if ok:
                keep = rest
            else:
                i += size
        if size == 1:
            return keep
        size = max(1, size // 2)


def tsv_rows():
    return [l.split("\t") for t in ("MERGED", "EXACT", "NEAR") if (R / ("trek/%s.tsv" % t)).exists()
            for l in (R / ("trek/%s.tsv" % t)).read_text().splitlines()[1:] if l.count("\t") >= 2]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true"); ap.add_argument("--files", action="store_true")
    ap.add_argument("--reduce", action="store_true")
    ap.add_argument("--orig", nargs="*", default=[]); ap.add_argument("--until", default=r"\.fvf$")
    ap.add_argument("--timeout", type=int, default=45)
    a = ap.parse_args()
    if a.check:
        ok, seen = trial(a.orig, a.until, a.timeout)
        print("PASS" if ok else "FAIL", seen)
        return
    if a.reduce:
        files = sorted({r[2] for r in tsv_rows()})
        bad = reduce(["file:" + f for f in files], a.until, a.timeout, base=a.orig)
        print("files:", bad, flush=True)
        funcs = []
        for k, f in enumerate(bad):                      # files before k are already reduced to `funcs`, later ones stay whole
            names = [r[1] for r in tsv_rows() if r[2] == f[5:]]
            funcs += reduce(names, a.until, a.timeout, base=a.orig + bad[k + 1:] + funcs)
            print("functions so far:", funcs, flush=True)
        print("functions:", funcs)
        return
    if a.files:
        files = sorted({l.split("\t")[2] for f in ("MERGED", "EXACT", "NEAR")
                        for l in (R / ("trek/%s.tsv" % f)).read_text().splitlines()[1:]})
        ok, _ = trial(a.orig + ["file:*"], a.until, a.timeout)
        if not ok:
            raise SystemExit("even with every function from the original the trial fails: check the setup / --until")
        bad = bisect(["file:" + f for f in files], a.until, a.timeout, base=a.orig)
        print("file:", bad)
        f = bad[0][5:]
        names = [l.split("\t")[1] for t in ("MERGED", "EXACT", "NEAR")
                 for l in (R / ("trek/%s.tsv" % t)).read_text().splitlines()[1:] if l.split("\t")[2] == f]
        print("function:", bisect(names, a.until, a.timeout, base=a.orig))


if __name__ == "__main__":
    main()
