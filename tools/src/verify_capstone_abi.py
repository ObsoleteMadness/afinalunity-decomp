#!/usr/bin/env python3
"""Capstone behavioural check of a function: Watcom register arguments, written registers, memory access widths and side effects.

Evidence tag [asm].  Reads either a raw file slice (--bin/--offset/--size) or, by default, a function of STTNG.OVL by virtual address
(--va 0x5efac, size from tools/re/tables/funcs.tsv unless --size is given), through tools/re/le_loader.py (fixups applied).  The build in src/
uses the stack convention (-3s), so "register args" should normally be empty there; a non-empty list means the function was compiled with
the register convention (-3r / #pragma aux).  Compare the report of the original with that of the compiled object slice:
  python tools/src/verify_capstone_abi.py --va 0x5efac
  python tools/src/verify_capstone_abi.py --bin build/w10/x.obj --offset 0x40 --size 0x120 --mode 32
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def add_vendored_capstone(repo_root: Path) -> None:
    """The Python binding comes from PyPI (capstone==5.0.9); a built vendor/capstone/bindings/python is only a fallback."""
    try:
        import capstone  # noqa: F401
        return
    except ImportError:
        pass
    for p in (repo_root / "vendor/capstone/bindings/python", repo_root / "vendor/capstone/python", repo_root / "vendor/capstone"):
        if p.is_dir():
            sys.path.insert(0, str(p))


def analyze_bytes(cs_mod, code: bytes, base_addr: int, mode_32: bool) -> dict:
    from capstone.x86 import X86_OP_MEM  # type: ignore

    md = cs_mod.Cs(cs_mod.CS_ARCH_X86, cs_mod.CS_MODE_32 if mode_32 else cs_mod.CS_MODE_16)
    md.detail = True
    valid_arg_regs = {"eax", "edx", "ebx", "ecx"} if mode_32 else {"ax", "dx", "bx", "cx"}
    callee_saved = {"ebx", "esi", "edi", "ebp"} if mode_32 else {"bx", "si", "di", "bp"}

    seen_written: set[str] = set()
    first_read_args: list[str] = []
    all_written: set[str] = set()
    pushed: list[str] = []
    popped: list[str] = []
    mem_accesses: list[str] = []
    side_effects: list[str] = []
    branches: list[str] = []
    ret_cleanup = None

    for insn in md.disasm(code, base_addr):
        r_read, r_write = insn.regs_access()
        read_names = [insn.reg_name(r).lower() for r in r_read]
        write_names = [insn.reg_name(r).lower() for r in r_write]
        saving = insn.mnemonic == "push" and insn.op_str in callee_saved      # prologue save: a read, but not an argument
        for reg in ([] if saving else read_names):
            if reg in valid_arg_regs and reg not in seen_written and reg not in first_read_args:
                first_read_args.append(reg)
        all_written.update(write_names)
        seen_written.update(write_names)
        if insn.mnemonic == "push" and insn.op_str in callee_saved:
            pushed.append(insn.op_str)
        elif insn.mnemonic == "pop" and insn.op_str in callee_saved:
            popped.append(insn.op_str)
        if insn.mnemonic == "ret":
            ret_cleanup = int(insn.op_str, 0) if insn.op_str else 0
        for op in insn.operands:
            if op.type == X86_OP_MEM:
                base_r = insn.reg_name(op.mem.base) if op.mem.base else None
                idx_r = insn.reg_name(op.mem.index) if op.mem.index else None
                mem_accesses.append(f"0x{insn.address:08x}: {insn.mnemonic:7} {op.size}B base={base_r} idx={idx_r} disp=0x{op.mem.disp & 0xffffffff:x}"
                                    + ("  [sign-extend]" if insn.mnemonic.startswith("movsx") else "  [zero-extend]" if insn.mnemonic.startswith("movzx") else ""))
        mn = insn.mnemonic
        if mn.startswith("call") or mn in {"int", "into", "in", "insb", "insw", "insd", "out", "outsb", "outsw", "outsd"} or mn.startswith("rep") \
                or mn.startswith("f") or mn.startswith("movs") and mn not in ("movsx", "movsxd"):
            side_effects.append(f"0x{insn.address:08x}: {mn} {insn.op_str}".strip())
        if mn.startswith("j") or mn in ("loop", "loope", "loopne"):
            branches.append(f"0x{insn.address:08x}: {mn} {insn.op_str}")
    return {"first_read_args": first_read_args, "all_written_regs": sorted(all_written), "pushed": pushed, "popped": popped,
            "ret_cleanup": ret_cleanup, "mem_accesses": mem_accesses, "side_effects": side_effects, "branches": branches}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--repo-root", type=Path, default=ROOT)
    ap.add_argument("--bin", type=Path, help="raw file or object (default: STTNG.OVL through le_loader, by --va)")
    ap.add_argument("--offset", type=lambda x: int(x, 0), default=0)
    ap.add_argument("--size", type=lambda x: int(x, 0))
    ap.add_argument("--va", type=lambda x: int(x, 0))
    ap.add_argument("--mode", choices=["32", "16"], default="32")
    ap.add_argument("--brief", action="store_true", help="omit the memory-access and branch listings")
    args = ap.parse_args()
    add_vendored_capstone(args.repo_root.resolve())
    import capstone as cs  # type: ignore

    if args.bin:
        if args.size is None:
            ap.error("--size is required with --bin")
        data = args.bin.read_bytes()[args.offset:args.offset + args.size]
        va = args.va if args.va is not None else args.offset
    else:
        if args.va is None:
            ap.error("give --va (or --bin)")
        sys.path.insert(0, str(ROOT / "tools/re"))
        import le_loader
        size = args.size
        if size is None:
            for line in (ROOT / "tools/re/tables/funcs.tsv").read_text().splitlines():
                a, s, *_ = line.split("\t")
                if int(a, 16) == args.va:
                    size = int(s)
        if not size:
            ap.error("size unknown for that VA: give --size")
        data = bytes(le_loader.LE(str(ROOT / "original/stunity/cd/STTNGINS/STTNG.OVL")).read(args.va, size))
        va = args.va
    info = analyze_bytes(cs, data, va, args.mode == "32")
    print(f"Candidate Watcom register args (read before written): {info['first_read_args'] or '(none: stack convention)'}")
    print(f"All registers written in slice                       : {info['all_written_regs']}")
    print(f"Callee-saved pushed / popped                         : {info['pushed']} / {info['popped']}"
          + ("" if sorted(info['pushed']) == sorted(info['popped']) else "   <-- unbalanced"))
    print(f"Return cleanup (ret N)                               : {info['ret_cleanup']}")
    print("Side-effect instructions (calls / int / port I/O / rep / x87):")
    for line in info["side_effects"] or ["(none)"]:
        print(f"  {line}")
    if not args.brief:
        print("Memory accesses (width, extension, displacement):")
        for line in info["mem_accesses"] or ["(none)"]:
            print(f"  {line}")
        print("Branches:")
        for line in info["branches"] or ["(none)"]:
            print(f"  {line}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
