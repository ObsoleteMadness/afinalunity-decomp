"""Compile a C++ snippet with the game's Watcom 10.0a flags and print each function's code (prologue/epilogue dropped): snip.py FILE [flags...]"""
import pathlib, sys, tempfile
R = pathlib.Path(__file__).resolve().parents[2]; sys.path.insert(0, str(R / "tools/src")); sys.path.insert(0, str(R / "tools/re"))
import verify_trek as V, capstone
if len(sys.argv) > 2: V.DEBUG_FLAGS[:] = sys.argv[2:]
with tempfile.TemporaryDirectory(prefix="snip_", dir=R / "build/w10") as t:
    o = pathlib.Path(t) / "s.obj"; ok, log = V.compile_obj(pathlib.Path(sys.argv[1]).resolve(), o)
    if not ok: sys.exit(log)
    text, mask = V.omf_text(o); fl = V.disasm_funcs(o)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
for i, (a, n) in enumerate(fl):
    e = fl[i + 1][0] if i + 1 < len(fl) else len(text)
    l = [f"{x.mnemonic} {x.op_str}".replace("dword ptr ", "") for x in md.disasm(text[a:e], a)]
    l = [x for x in l if x not in ("push ebx", "push esi", "push edi", "push ebp", "mov ebp, esp", "pop edi", "pop esi", "pop ebx", "pop ebp", "leave ", "ret ")]
    print(f"{n}: " + " | ".join(l))
