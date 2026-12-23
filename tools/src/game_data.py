"""Write trek/platform/sdl/game_variables.cpp and game_functions.cpp: the storage, layout and original address of every global of the game,
and the functions that its tables point to.  The SDL build fills them at the start from the player's STTNG.OVL (trek/platform/sdl/game_data.h).

  python tools/src/game_data.py           (after tools/build_trek_dos.py, whose map gives the addresses)
Run it when a global of trek/ is added, renamed or gets another type.  How it works: every source file is compiled for 32 bits with gcc, the
globals that no file defines are the ones of the original's data segment, a probe object per file holds a pointer to each of them, and gdb
reads their types from the debug information.  Needs MSYS2's mingw32 gcc and gdb (local_paths.json, key `mingw32`, default
C:/msys64/mingw32/bin)."""
import bisect, collections, concurrent.futures, json, os, pathlib, re, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[2]; T = R / "trek"; W = R / "build/sdl/data"; DATA = 0xF0000
sys.path.insert(0, str(R / "tools/re"))
# globals that the SDL layer has its own values for: the span fillers of the 3D renderer (platform/sdl/spans.cpp)
OWN = {f"g_spans{z}{s}{x}" for z in ("", "_z") for s in ("", "_shade") for x in ("_1x", "_2x")}
# tables without a name that a named one points to: the choices of the options file (config.cpp, struct Choice)
UNNAMED = [(0x102AC8, "sound_driver_choices", 11), (0x102B28, "sound_rate_choices", 8)]
LAST_ARRAY = 800     # bytes of the array at the highest address: g_clip_verts, as many corners as g_poly_verts
PORTABLE = {"fvfaudio.cpp", "screenio.cpp", "util.cpp", "fvfaudio_opt.cpp"}      # the files of platform/dos that every build compiles
FLAGS = ["-c", "-g", "-O0", "-DPLATFORM_SDL", "-funsigned-char", "-fshort-enums", "-fpack-struct=1", "-w", "-include", str(T / "platform/sdl/compat.h"),
         "-I" + str(T), "-I" + str(T / "include"), "-I" + str(R / "src/include")]

GDB = r'''
import gdb, json, sys
def desc(t):
    t = t.strip_typedefs(); c = t.code
    if c == gdb.TYPE_CODE_PTR: return ["fptr" if t.target().strip_typedefs().code == gdb.TYPE_CODE_FUNC else "ptr", 4]
    if c == gdb.TYPE_CODE_ARRAY: lo, hi = t.range(); return ["arr", hi - lo + 1, desc(t.target())]
    if c in (gdb.TYPE_CODE_STRUCT, gdb.TYPE_CODE_UNION):
        if any(getattr(x, "bitsize", 0) for x in t.fields()): return ["int", t.sizeof]
        return ["struct" if c == gdb.TYPE_CODE_STRUCT else "union", t.sizeof, t.tag or "", [[x.bitpos // 8, desc(x.type)] for x in t.fields() if hasattr(x, "bitpos")]]
    if c == gdb.TYPE_CODE_FUNC: return ["func", 0]
    return ["int", t.sizeof]
out = {}
for obj, names in json.load(open(JOB)).items():
    gdb.execute("file " + obj.replace(chr(92), "/"), to_string=True)
    for n in names:
        s = gdb.lookup_global_symbol("probe_" + n) or gdb.lookup_static_symbol("probe_" + n)
        if s: out.setdefault(n, []).append(desc(s.type.target()))
json.dump(out, open(OUT, "w"))
'''

def tools():
    p = R / "tools/local_paths.json"; d = json.loads(p.read_text("utf-8")) if p.exists() else {}
    b = d.get("mingw32", "C:/msys64/mingw32/bin"); return b, dict(os.environ, PATH=b + os.pathsep + os.environ["PATH"])

def compiler(b, f): return [b + "/gcc", *FLAGS, "-std=gnu89"] if f.suffix == ".c" else [b + "/g++", *FLAGS, "-std=gnu++98", "-fpermissive"]

def read_types():
    """-> {global: [descriptor as each file sees it]} for the globals that no source file defines."""
    W.mkdir(parents=True, exist_ok=True); b, env = tools(); run = lambda c: subprocess.run(c, capture_output=True, text=True, env=env, errors="replace")
    fs = [p for p in sorted(T.rglob("*")) if p.suffix in (".c", ".cpp") and p.parent.name not in ("sdl", "hmi", "scitech")
          and (p.parent.name != "dos" or p.name in PORTABLE) and p.name != "fvf.c"]
    key = lambda f: f.relative_to(T).as_posix().replace("/", "_")
    def build(f):
        o = W / (key(f) + ".o"); p = run(compiler(b, f) + ["-o", str(o), str(f)])
        if p.returncode: sys.exit(f"{f}: {p.stderr[:600]}")
        L = [l.split() for l in run([b + "/nm", str(o)]).stdout.splitlines()]
        return {l[-1] for l in L if l[-2] == "U"}, {l[-1] for l in L if l[-2] != "U"}
    with concurrent.futures.ThreadPoolExecutor(10) as ex: seen = list(ex.map(build, fs))
    defined = set().union(*(d for u, d in seen))
    def probe(k):
        f = fs[k]; names = [n[1:] for n in sorted(seen[k][0] - defined) if re.match(r"_[A-Za-z]\w*$", n)]; t = W / ("probe_" + key(f)); bad = set()
        for _ in range(4):          # drop the names that the file knows only as a built-in function
            t.write_text(f'#include "{f.as_posix()}"\n' + "".join(f"__typeof__(&{n}) probe_{n} = 0;\n" for n in names if n not in bad))
            p = run(compiler(b, f) + ["-o", str(t) + ".o", str(t)])
            if not p.returncode: return str(t) + ".o", [n for n in names if n not in bad]
            e = set(re.findall(r"error:.*\n[^\n]*__typeof__\(&(\w+)\)", p.stderr))
            if not e: break
            bad |= e
        sys.exit(f"{f}: {p.stderr[:600]}")
    with concurrent.futures.ThreadPoolExecutor(10) as ex: job = dict(ex.map(probe, range(len(fs))))
    (W / "job.json").write_text(json.dumps(job))
    (W / "types.py").write_text(f"JOB = {str(W / 'job.json')!r}\nOUT = {str(W / 'types.json')!r}\n" + GDB)
    p = run([b + "/gdb", "--batch", "-x", str(W / "types.py")])
    if p.returncode: sys.exit(p.stderr[-800:])
    return {n: d for n, d in json.loads((W / "types.json").read_text()).items() if any(x[0] != "func" for x in d)}

def addresses():
    va = {}
    for l in (R / "build/dos_link/trek.map").read_text("latin1").splitlines():
        m = re.match(r"^0002:([0-9a-f]{8})[+*]?\s+(.+?)\s*$", l, re.I)
        if m: va.setdefault(re.sub(r"\[.*$", "", m[2]).split(" ")[-1].split("(")[0].strip("*"), int(m[1], 16) + DATA)
    for p in T.rglob("*"):          # the map writes pointers to functions in another form: take the comments of the declarations
        if p.suffix in (".h", ".cpp", ".c") and p.parent.name != "sdl":
            for m in re.finditer(r"extern\s[^;\n(]*?\b(\w+)\s*(?:\[[^\]\n]*\])*\s*;\s*/\*\*?<?\s*(?:DOS\s+)?0x([0-9a-f]{5,6})\b", p.read_text("latin1")):
                va.setdefault(m[1], int(m[2], 16))
    return va

unsized = lambda d: d[0] == "arr" and d[1] <= 1       # gdb gives an array without a size one element
def size(d): return (0 if unsized(d) else d[1] * size(d[2])) if d[0] == "arr" else d[1]

def flatten(d, out):
    """The layout as (count, (atom...)) items; an atom is a kind letter or such an item."""
    if d[0] == "int": out.append((1, ({1: "b", 2: "h", 4: "i", 8: "q"}[d[1]],)))
    elif d[0] in ("ptr", "fptr"): out.append((1, (d[0][0],)))
    elif d[0] == "arr": o = []; flatten(d[2], o); o = pack(o); out.append((d[1] * o[0][0], o[0][1]) if len(o) == 1 else (d[1], tuple(o)))
    elif d[0] == "union": m = max((f[1] for f in d[3]), key=lambda x: (size(x), x[0] == "ptr")); assert size(m) == d[1]; flatten(m, out)
    else:
        pos = 0
        for at, f in d[3]: assert at == pos, d; flatten(f, out); pos += size(f) or (f[1] * size(f[2]) if f[0] == "arr" else 0)
        if pos < d[1]: out.append((d[1] - pos, ("b",)))

def pack(o):
    r = []
    for c, u in o:
        if r and r[-1][1] == u: r[-1] = (r[-1][0] + c, u)
        elif c: r.append((c, u))
    return r

def text(o):
    s = ""
    for c, u in o:
        if len(u) == 1 and isinstance(u[0], str): s += (str(c) if c > 1 else "") + u[0]
        else: s += text(u) if c == 1 else f"{c}({text(u)})"
    return s

def content(o):
    """-> bytes of plain data, pointers"""
    n = p = 0
    for c, u in o:
        for x in u: B, P = content([x]) if isinstance(x, tuple) else ({"b": 1, "h": 2, "i": 4, "q": 8}.get(x, 0), int(x in "pf")); n += c * B; p += c * P
    return n, p

def head(f, brief): return [f"/** @file {f}", f" *  @brief {brief}", " *  Written by tools/src/game_data.py from the declarations in trek/ and the map of the DOS build: do not edit.  See game_data.h. */",
                            "#if defined(PLATFORM_SDL)", '#include "game_data.h"']

def write(f, lines): (T / "platform/sdl" / f).write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")

def main():
    import le_loader
    le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL")); data = bytes(le.objs[1]["buf"]); types = read_types(); va = addresses()
    lost = sorted(n for n in types if n not in va and n not in OWN)
    order = sorted((va[n], n) for n in types if n in va); starts = [a for a, n in order]; rows = []; bad = 0
    for i, (a, n) in enumerate(order):
        if n in OWN: continue
        d = max(types[n], key=lambda x: (size(x), str(x).count("ptr"))); after = next((k for k in starts[i + 1:] if k > a), a + LAST_ARRAY)
        if unsized(d): d = ["arr", max(1, (after - a) // size(d[2])), d[2]]
        o = []; flatten(d, o); o = pack(o); B, P = content(o); total = B + 4 * P
        if a + total > after: print(f"{n} at {a:x} ({total} bytes) runs into the next global at {after:x}"); bad = 1
        rows.append((a, n, B, P, text(o), any(data[a - DATA:a - DATA + total])))
    rows += [(a, n, 4 + 4 * k, 1 + k, f"pi{k}(pi)", True) for a, n, k in UNNAMED]; rows.sort()
    merged = {int(q[0], 16): (q[1], q[2]) for q in (l.split("\t") for l in (T / "MERGED.tsv").read_text("utf-8").splitlines()[1:])}
    header = {}
    for p in sorted((T / "include").glob("*.h")):
        for m in re.finditer(r"\b(\w+)\s*\([^;{}]*\)\s*;", p.read_text("latin1")): header.setdefault(m[1], p.name)
    starts = [r[0] for r in rows]; want = collections.defaultdict(set)
    for s, t in le.fix.items():
        i = bisect.bisect_right(starts, s) - 1
        if s >= DATA > t and i >= 0 and s < rows[i][0] + rows[i][2] + 4 * rows[i][3]: want[t].add(rows[i][1])
    functions = []; include = set(); lib3d = []
    for t in sorted(want):
        n, f = merged.get(t, ("", ""))
        # the assembly's own jump tables, and the instructions that the tactics scripts run themselves
        if not n or "::" in n or f.endswith(".asm"): continue
        if f.startswith("3d/"): lib3d.append(n)
        elif n in header: include.add(header[n])
        else: print(f"{n} ({f}) has no prototype in a header"); bad = 1; continue
        functions.append((t, n))
    write("game_variables.cpp", head("game_variables.cpp", "The game's globals for the builds other than MS-DOS, and where the original program keeps their first values.") +
          ["", "/** Storage for `bytes` of plain data and `pointers`. */", "#define STORAGE(name, bytes, pointers) alignas(16) char name[(bytes) + (pointers) * sizeof(void *)]", ""] +
          [f"STORAGE({n}, {B}, {P});" for a, n, B, P, t, i in rows] + ["", "const GameVariable game_variables[] = {"] +
          [f'    {{0x{a:x}, {n}, "{t}", {int(i)}}},' for a, n, B, P, t, i in rows] +
          ["};", "const int game_variable_count = sizeof game_variables / sizeof game_variables[0];", "#endif"])
    write("game_functions.cpp", head("game_functions.cpp", "The functions that the game's tables point to, by their address in the original program.") +
          [f'#include "{h}"' for h in sorted(include)] + ["", 'extern "C" {      /* trek/3d/raster.c */'] + [f"void {n}(void);" for n in lib3d] +
          ["}", "", "#define FUNCTION(address, name) {address, (void (*)(void))name}", "", "const GameFunction game_functions[] = {"] +
          [f"    FUNCTION(0x{t:x}, {n})," for t, n in functions] +
          ["};", "const int game_function_count = sizeof game_functions / sizeof game_functions[0];", "#endif"])
    print(f"{len(rows)} globals ({sum(r[5] for r in rows)} with a first value), {len(functions)} functions; without an address: {lost}")
    return bad

if __name__ == "__main__": sys.exit(main())
