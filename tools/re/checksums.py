"""Is this the program that was decompiled?  Compares original programs with tools/re/checksums.tsv.

  python tools/re/checksums.py [FILE ...]      without FILE: the CD in original/stunity/cd

Every address in src/MERGED.tsv, tools/re/ and docs/ belongs to one program: STTNG.OVL of the edition `1.01a`.
"""
import hashlib, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
TABLE = pathlib.Path(__file__).with_name("checksums.tsv")
OVL = ROOT / "original/stunity/cd/STTNGINS/STTNG.OVL"


def table():
    """[(edition, file, size, sha256, sha1, md5, date, note)]"""
    return [tuple(l.split("\t")) for l in TABLE.read_text("utf-8").splitlines()[1:] if l and l[0] != "#"]


def identify(path):
    """The rows of the table with the SHA-256 of `path`."""
    digest = hashlib.sha256(pathlib.Path(path).read_bytes()).hexdigest()
    return digest, [r for r in table() if r[3] == digest]


def is_decompiled(path):
    """Is `path` the program that src/ was made from?"""
    return any(r[0] == "1.01a" and r[1] == "STTNG.OVL" for r in identify(path)[1])


def main():
    files = sys.argv[1:]
    if not files:
        cd = ROOT / "original/stunity/cd/STTNGINS"
        files = [cd / r[1] for r in table() if r[0] == "1.01a"]
    bad = 0
    for f in files:
        if not pathlib.Path(f).is_file(): print(f"missing  {f}"); bad = 1; continue
        digest, rows = identify(f)
        if rows: print(f"known    {f}: {', '.join(r[0] for r in rows)}" + ("  <- the decompiled program" if is_decompiled(f) else ""))
        else: print(f"UNKNOWN  {f}: sha256 {digest}"); bad = 1
    sys.exit(bad)


if __name__ == "__main__": main()
