"""Makes a copy of the ORIGINAL program that runs a test of src/tests/dos_*.cpp in place of its main, with the original's own functions.

  python tools/src/original_test.py ORIGINAL.OVL TEST_SOURCES...        -> build/tests/original/SAVETEST.EXE and SAVETEST.BIN

The same sources, linked with src/ (link_trek.py --test), test our DOS build: so both programs do exactly the same steps and what they
save can be compared byte for byte (tools/test_trek.py, target `original`).  How it works:
  - the sources are compiled as always; every function and global of the game that they name gets its address in the original
    (semantic_check.Names: src/MERGED.tsv, globals.txt, ...); nothing of src/'s code is linked;
  - SAVETEST.BIN holds the linked code and data, and the places in it that depend on where DOS/4GW loads the original;
  - SAVETEST.EXE is the original with two changes: a jump at the start of main, and a loader for SAVETEST.BIN (original_loader.asm) in the
    unused end of its code's last page.
The original file is only read; the copy is the original game's code, so it stays in build/."""
import os, pathlib, re, struct, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[2]
sys.path[:0] = [str(R / "tools/re"), str(R / "tools/src")]
import le_loader, patch_ovl, semantic_check as sc, verify_trek as vt
OUT = R / "build/tests/original"
ASM = R / "tools/src/original_loader.asm"
MAIN, FREE = 0x13bd4, 0xe8900                              # main; the unused end of the code
FILE_BYTES, HEADER_BYTES = 131072, 16                       # as in original_loader.asm
CODE, DATA, SELF = range(3)                                # kinds of relocations, as in original_loader.asm
NEW_COMPUTER = 'W?$nw:Computer$n(uipnxai)pnv'               # inline: in the test's own object


def rel(p):
    """p relative to OUT, where the tools run: wlink crashes or hangs when its paths are long (see link_trek.py)."""
    try: return os.path.relpath(p, OUT)
    except ValueError: return str(p)                        # on another drive


def tool(name, *args):
    env = dict(os.environ, WATCOM=rel(vt.W)); env["PATH"] = rel(vt.W / "binnt") + os.pathsep + env["PATH"]
    for _ in range(3):                                     # wlink very occasionally hangs
        try: p = subprocess.run([str(vt.W / "binnt" / name), *map(str, args)], env=env, cwd=OUT, capture_output=True, text=True, stdin=subprocess.DEVNULL, timeout=30)
        except subprocess.TimeoutExpired: continue
        return p.returncode, p.stdout + p.stderr
    sys.exit(f"{name} hung")


def assemble(obj, *defines):
    code, log = tool("wasm.exe", "-zq", "-5pr", *["-d" + d for d in defines], f"-fo={rel(obj)}", rel(ASM))
    if code: sys.exit(log)


def symbols(obj):
    """-> (names the object refers to, names it defines)"""
    d = obj.read_bytes(); i = 0; external, public = [], []
    while i < len(d):
        t, n = d[i], struct.unpack_from("<H", d, i + 1)[0]
        b = d[i + 3:i + 2 + n]; i += 3 + n; j = 0
        index = lambda j: j + (2 if b[j] & 0x80 else 1)
        if t == 0x8C:
            while j < len(b):
                external.append(b[j + 1:j + 1 + b[j]].decode("latin1")); j = index(j + 1 + b[j])
        elif t in (0x90, 0x91):
            segment = index(0); j = index(segment)
            if b[segment] == 0: j += 2
            while j < len(b):
                public.append(b[j + 1:j + 1 + b[j]].decode("latin1")); j = index(j + 1 + b[j] + (4 if t == 0x91 else 2))
    return external, public


def addresses(names, wanted):
    """{symbol: address in the original}, and the symbols that are not in it"""
    found, missing = {}, []
    for s in wanted:
        constructor = re.fullmatch(r"W\?\$ct:(\w+)\$n\(\)_", s)
        if constructor: va = names.va(f"{constructor[1]}::{constructor[1]}")
        else: va = names.by_name.get("crt_" + s.removeprefix("crt_")) or names.va(s)       # the name tables have crt_ before the C runtime's names
        if va: found[s] = va
        else: missing.append(s)
    return found, missing


def write_absolute(path, values):
    """An object file that gives names fixed addresses (WASM cuts such an address to 16 bits)."""
    def record(kind, data):
        data = bytes([kind]) + struct.pack("<H", len(data) + 1) + data
        return data + bytes([-sum(data) & 0xff])
    text = lambda t: bytes([len(t)]) + t.encode("latin1")
    path.write_bytes(record(0x80, text("at")) + b"".join(record(0x91, bytes(4) + text(n) + struct.pack("<I", v) + b"\0") for n, v in values.items())
                     + record(0x8a, b"\0"))


def write_jumps(obj, functions):
    """A jump to each function of the original (WLINK cannot call a fixed address); their addresses are the table behind the jumps."""
    lines = [".386", ".model flat", "_TEXT segment dword public 'CODE' use32"]
    for s, va in functions.items(): lines += [f"public to_{va:x}", f"to_{va:x}: jmp dword ptr [at_{va:x}]"]
    lines += [f"at_{va:x} dd 0{va:x}h" for va in functions.values()]
    source = obj.with_suffix(".asm")
    source.write_text("\n".join(lines + ["_TEXT ends", "end", ""]))
    code, log = tool("wasm.exe", "-zq", "-5pr", f"-fo={rel(obj)}", rel(source))
    if code: sys.exit(log)


def link(objects, data, aliases, shift, name):
    """Links the test for an original whose data is `shift` bytes further on -> LE, undefined symbols"""
    obj, exe, script = OUT / f"{name}_at.obj", OUT / f"{name}.le", OUT / f"{name}.lnk"
    exe.unlink(missing_ok=True)                             # a failed link must not leave the last program behind
    write_absolute(obj, {f"datum_{va:x}": va + shift for va in data.values()})
    script.write_text("\n".join(["system dos4g", f"option stub={rel(vt.W / 'binb/wstub.exe')}", "option caseexact", "option quiet", "option nodefaultlibs",
        "option undefsok", f"option map={name}.map", f"name {exe.name}", *[f"file {rel(o)}" for o in (*objects, obj)],
        *[f"alias '{s}'='{t}'" for s, t in aliases.items()], f"libpath {rel(vt.W / 'lib386/dos')}", "library clib3s", ""]))
    _, log = tool("wlink.exe", f"@{script.name}")
    return le_loader.LE(str(exe)), set(re.findall(r"undefined symbol (.+)", log))


def image(le):
    """-> (base, bytes) of the code and the data in one piece (behind them is only the linker's stack)"""
    objects = [o for o in le.objs if o["pc"]]
    low, high = min(o["base"] for o in objects), max(o["base"] + len(o["buf"]) for o in objects)
    data = bytearray(high - low)
    for o in objects: data[o["base"] - low:o["base"] - low + len(o["buf"])] = o["buf"]
    return low, data


def test_image(objects, table, main):
    """-> the file SAVETEST.BIN"""
    data = {s: va for s, va in table.items() if va >= sc.CODE_END}
    functions = {va: va for va in sorted(set(table.values()) - set(data.values()))}
    jumps = OUT / "jumps.obj"
    write_jumps(jumps, functions)
    objects = [*objects, jumps]
    aliases = {"test_main": main, **{s: f"datum_{va:x}" if s in data else f"to_{va:x}" for s, va in table.items()}}
    here, undefined = link(objects, data, aliases, 0, "plain")
    undefined = {s for s in undefined if not s.startswith("__wcpp_2_undef")}       # of methods that no class defines
    if undefined: sys.exit("neither in the original nor in the library: " + ", ".join(sorted(undefined)))
    base, plain = image(here)
    word = lambda b, at: struct.unpack_from("<I", b, at)[0]
    # where the linked bytes change with the address of the original's data, there is a relocation
    moved = image(link(objects, data, aliases, 0x10000000, "moved")[0])[1]
    relocations = {}
    for at in (i - 3 for i in range(3, len(plain)) if moved[i] != plain[i]):
        if word(moved, at) - word(plain, at) != 0x10000000: sys.exit(f"unexpected change at {at:#x}")
        relocations[at] = DATA
    addresses_of_functions = struct.pack(f"<{len(functions)}I", *functions)
    if plain.count(addresses_of_functions) != 1: sys.exit("the table of functions is not in the linked test")
    first = plain.index(addresses_of_functions)
    relocations.update({first + 4 * i: CODE for i in range(len(functions))})
    for address, target in here.fix.items():
        struct.pack_into("<I", plain, address - base, target - base)
        relocations[address - base] = SELF
    if HEADER_BYTES + len(plain) + 4 * len(relocations) > FILE_BYTES: sys.exit("the test is too big for the loader")
    return struct.pack("<4I", here.entry - base, len(plain), len(relocations), 0) + bytes(plain) + \
        b"".join(struct.pack("<I", at | kind << 30) for at, kind in sorted(relocations.items()))


def loader(names, original):
    """-> the code of the loader for its place in the original"""
    obj = OUT / "loader.obj"
    assemble(obj, "LOADER")
    text, fixups = sc.omf(obj)
    text = bytearray(text)
    offsets = {n: o for o, n in vt.omf_publics(obj)}
    for at, (kind, symbol, _, _) in fixups.items():
        if kind != "ext": sys.exit("the loader has an address of its own")
        struct.pack_into("<i", text, at, names.by_name[symbol] - (FREE + at + 4))
    operand = min(a for a, target in original.fix.items() if a < sc.CODE_END <= target)
    here = FREE + offsets["here"]
    for name, value in (("here_address", here), ("operand_distance", operand - here), ("datum_address", original.fix[operand])):
        struct.pack_into("<i", text, offsets[name], value)
    return bytes(text)


def patched_original(names, path):
    original = le_loader.LE(str(path))
    code, jump = loader(names, original), b"\xe9" + struct.pack("<i", FREE - (MAIN + 5))
    if original.read(MAIN, 5) != bytes.fromhex("5356575589"): sys.exit(f"{path} is not the STTNG.OVL that this tool knows")
    last = FREE & ~0xfff
    if any(original.read(FREE, len(code))) or (FREE & 0xfff) + len(code) > 0x1000: sys.exit("no room for the loader")
    out = bytearray(original.raw)
    # the loader lies behind the code object's size but in its last page, which is loaded whole
    for va, data in ((MAIN, jump), (FREE, code)):
        at = patch_ovl.file_offset(original, va if va == MAIN else last) + (0 if va == MAIN else FREE - last)
        out[at:at + len(data)] = data
    return bytes(out)


def make(path, sources):
    OUT.mkdir(parents=True, exist_ok=True)
    names, objects, external, public = sc.Names(), [], [], []
    for s in sources:
        obj = OUT / (pathlib.Path(s).stem + ".obj")
        ok, log = vt.compile_obj(pathlib.Path(s).resolve(), obj, ["main=test_main"])
        if not ok: sys.exit(log)
        objects.append(obj)
    runtime = OUT / "runtime.obj"
    assemble(runtime)
    objects.append(runtime)
    for o in objects:
        e, p = symbols(o)
        external += e; public += p
    main = next(s for s in public if s.startswith("W?test_main$"))
    table, _ = addresses(names, sorted(set(external) - set(public) - {"test_main", NEW_COMPUTER}))
    (OUT / "SAVETEST.BIN").write_bytes(test_image(objects, table, main))
    (OUT / "SAVETEST.EXE").write_bytes(patched_original(names, path))
    print(f"{len(table)} symbols of the original used")


if __name__ == "__main__":
    if len(sys.argv) < 3: sys.exit(__doc__)
    make(pathlib.Path(sys.argv[1]), sys.argv[2:])
