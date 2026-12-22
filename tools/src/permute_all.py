"""permute_all.py [--seconds N] [--min S] [--jobs N] [--skip FILE,...] [FILE...]: run permute.py's search over every differing function of build/w10/match_rows.tsv (most promising first)."""
import argparse, csv, multiprocessing, os, pathlib, sys, time
sys.path[:0] = [str(pathlib.Path(__file__).resolve().parent)]
import permute
from slots import R
if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__); ap.add_argument("files", nargs="*"); ap.add_argument("--seconds", type=int, default=12); ap.add_argument("--min", type=float, default=0.0); ap.add_argument("--skip", default=""); ap.add_argument("--loose", action="store_true"); ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2 - 2))
    a = ap.parse_args(); t0 = time.time()
    rows = [r for r in csv.DictReader(open(R / "build/w10/match_rows.tsv", encoding="utf-8"), delimiter="\t") if r["exact"] != "1" and float(r["similarity"]) >= a.min and r["file"].endswith(".cpp") and r["file"] not in a.skip.split(",") and (not a.files or r["file"] in a.files)]
    rows.sort(key=lambda r: -float(r["similarity"])); print(len(rows), "functions", flush=True)
    with multiprocessing.Pool(a.jobs, permute.init, (multiprocessing.Lock(),)) as pool:
        for _ in pool.imap_unordered(permute.safe, [(r["file"], r["name"], a.seconds, False, a.loose) for r in rows], 1): pass
    print(f"done in {time.time() - t0:.0f}s")
