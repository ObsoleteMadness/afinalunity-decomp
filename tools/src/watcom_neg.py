"""Build build/watcom10a_neg: a copy of the vendored Watcom 10.0a C++ compiler with ONE byte of its code generator changed.

The game was built with a later 10.0 patch level than our 10.0a.  For `x = -y` (4-byte unary operation, memory to a different
memory operand) the original always has `mov eax,[y]; neg eax; mov [x],eax`; stock 10.0a writes `mov eax,[y]; mov [x],eax; neg [x]`.
The code generator picks this from a table of 6-byte rows {operand classes, condition, verify, action, registers, unit}.  The row
at file offset 0xbd8b0 of BINB/WPP386.EXE is `74 30 00 8b 12 00`; with action 0x8f instead of 0x8b the output is the original's.

Evidence (2026-12-22): over all of trek/, 25 functions become byte-identical and no function stops matching.  Which of the
equivalent actions (0x8c 0x8f 0x90 0x98 0x99 0x9b) the real patch used is not known.

This is a reconstruction, not a Watcom release: the default compiler of every tool stays the stock one, and results from this one
must be reported as such.  vendor/ is not modified.
  python tools/src/watcom_neg.py
  TREK_WATCOM=<repo>/build/watcom10a_neg python tools/src/match_report.py"""
import pathlib, shutil
R = pathlib.Path(__file__).resolve().parents[2]
SRC, DST = R / "vendor/WATCOM10a", R / "build/watcom10a_neg"
ROW, OLD, ACTION = 0xbd8b0, bytes.fromhex("7430008b1200"), 0x8f

def main():
    for d in ("binb", "binnt", "binw", "h", "lib386"):
        shutil.copytree(SRC / d, DST / d, dirs_exist_ok=True)
    exe = DST / "binb/wpp386.exe"
    b = bytearray(exe.read_bytes())
    if b[ROW:ROW + 6] != OLD:
        raise SystemExit("unexpected bytes at 0x%x: not the 10.0a compiler this was worked out on" % ROW)
    b[ROW + 3] = ACTION
    exe.write_bytes(b)
    print("wrote", exe)

if __name__ == "__main__":
    main()
