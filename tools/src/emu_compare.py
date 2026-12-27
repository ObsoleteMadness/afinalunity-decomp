"""emu_compare.py: runs 3D library functions that are not byte-identical in the original (STTNG.OVL) and in our build (build/dos_link/trek.exe) on the
same random input, under the Unicorn CPU emulator, and compares results and memory.   python tools/src/emu_compare.py [rounds]
A comparison tool like verify_trek.py: the build itself never reads the original.  Needs `pip install unicorn` and an up-to-date link."""
import pathlib, random, re, struct, sys
R = pathlib.Path(__file__).resolve().parents[2]; sys.path[:0] = [str(R / "tools/re"), str(R / "tools/src")]
import le_loader, unicorn
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP
from check_operands import global_addresses, data_symbols

STACK = 0x7000000; HEAP = 0x6000000; STOP = 0x5000000

class Machine:
    def __init__(self, path, addr):
        le = le_loader.LE(str(path)); self.addr = addr; self.bases = [o["base"] for o in le.objs]
        self.u = u = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32); u.mem_map(0, 0x800000); u.mem_map(STOP, 0x1000); u.mem_map(HEAP, 0x200000); u.mem_map(STACK, 0x100000)
        for o in le.objs: u.mem_write(o["base"], bytes(o["buf"]))
    def call(self, f, *args, count=20000000):
        sp = STACK + 0x80000; self.u.mem_write(sp, struct.pack("<%dI" % (len(args) + 1), STOP, *[a & 0xFFFFFFFF for a in args])); self.u.reg_write(UC_X86_REG_ESP, sp)
        self.u.emu_start(self.addr(f), STOP, count=count); return self.u.reg_read(UC_X86_REG_EAX)
    def put(self, a, fmt, *v): self.u.mem_write(a if isinstance(a, int) else self.addr(a), struct.pack("<" + fmt, *v))
    def get(self, a, n): return bytes(self.u.mem_read(a if isinstance(a, int) else self.addr(a), n))

def functions(path):
    """{name: address} of the code of our build"""
    out = {}
    for l in (R / "build/dos_link/trek.map").read_text("latin1").splitlines():
        m = re.match(r"^0001:([0-9a-f]{8})[+*]?\s+(\w+)\s*$", l)
        if m: out.setdefault(m[2], 0x10000 + int(m[1], 16))
    return out

def machines():
    orig = {}
    for l in (R / "src/MERGED.tsv").read_text("utf-8").splitlines()[1:]:
        c = l.split("\t"); orig[c[1]] = int(c[0], 16)
    data = global_addresses(); a = Machine(R / "original/stunity/cd/STTNGINS/STTNG.OVL", lambda n: orig.get(n) or data[n])
    b = Machine(R / "build/dos_link/trek.exe", None); mine = functions(b); d = {n: x for x, n in reversed(data_symbols(b.bases))}
    b.addr = lambda n: mine.get(n) or d[n]
    return a, b

def view(rnd):
    """a render buffer and the frustum that viewport_update makes of it"""
    w = rnd.choice((320, 512, 640)); h = rnd.choice((200, 300, 400)); x0 = rnd.choice((0, 16)); y0 = rnd.choice((0, 8)); p = rnd.uniform(200, 600)
    x1 = x0 + w - 1; y1 = y0 + h - 1; cx = (x0 + x1) // 2; cy = (y0 + y1) // 2
    return dict(g_rb_x0=x0, g_rb_x1=x1, g_rb_y0=y0, g_rb_y1=y1, g_rb_cx=cx, g_rb_cy=cy), dict(g_proj_x=p, g_proj_y=p * rnd.uniform(.9, 1.1), g_frustum_left=(x0 - cx) / p, g_frustum_right=(x1 - cx) / p, g_frustum_top=(y0 - cy) / p, g_frustum_bottom=(y1 - cy) / p)

PITCH = 256; ROWS = 24; SCREEN = HEAP + 0x40000; ZBUF = HEAP + 0x60000; TEXELS = HEAP + 0x80000; TABLES = HEAP + 0x120000; STATE = HEAP + 0x38000; LINES = HEAP + 0x39000

def spans(M, rnd, rounds, check):
    """one triangle's rows for every way to fill (src/3d/spans_*.c), through fill_rows_z and fill_rows"""
    noise = lambda n: bytes(rnd.getrandbits(8) for _ in range(n)); screen = noise(PITCH * 64); texels = bytes(x if x > 60 else 0 for x in noise(0x10000)) * 8; tables = bytes(range(256)) + noise(0x10000 - 256)
    inverse = noise(0x8000); shades = b"".join(struct.pack("<H", sum(rnd.randrange(16) << k for k in (0, 5, 10))) for _ in range(0x4000))
    for m in M:
        for a, b in ((TEXELS, texels), (TABLES, tables), (m.addr("g_inverse"), inverse), (HEAP + 0x140000, shades), (m.addr("g_fade_tables"), tables[:17 * 256])): m.u.mem_write(a, b)
        m.put("g_fill_cur", "I", STATE); m.put("g_screen_pitch", "i", PITCH); m.put("g_rb_width", "i", 100); m.put("g_rb_width2", "i", 100)
    kinds = [(kind, l, f) for kind in range(12) for l in (0, 1) for f in (0, 1)]
    for i in range(rounds):
        for depth in (0, 1):
            for scale in (1, 2):
                for blend in (0, 0x20):
                    kind, l, f = kinds[(i * 7 + depth * 5 + scale * 3 + (blend and 11)) % len(kinds)] if i >= len(kinds) else kinds[i]
                    right = rnd.choice((0, 0x40)); r32 = lambda: rnd.getrandbits(32); wide = rnd.random() < .5; fix = lambda n: rnd.randrange(-n * 65536, n * 65536)
                    left = rnd.randrange(20 << 16, 40 << 16); end = left + rnd.randrange(-2 << 16, 40 << 16); W = 256
                    def uv(): return [0 if rnd.random() < .3 else r32(), rnd.choice((0, 0, 1, -1, W, -W, W + 1)), 0]
                    def tex():
                        u = [0 if rnd.random() < .3 else r32(), 0, 0]; v = uv(); v[2] = rnd.choice((W, -W)); return u, v
                    step = lambda on: [r32(), rnd.choice((0, -256, 256))] if on else [0, 0]
                    (ud, vd), (u1, v1), (u2, v2) = tex(), tex(), tex(); level = rnd.random() < .4
                    state = [0, rnd.randrange(0x8000), kind | blend | right, rnd.randrange(0, 10), rnd.randrange(0, 10), left, end, fix(1), rnd.randrange(20 << 16, 80 << 16), fix(1), fix(1), rnd.randrange(0, 1 << 30), rnd.randrange(0, 1 << 30), fix(200), fix(200), fix(2000),
                        r32(), r32(), *step(1), *step(1), *step(l), TABLES + 0x4000 + 256 * rnd.randrange(32), TABLES + 0x4000 + 256 * rnd.randrange(32), r32(), r32(), *step(not level), *step(not level), *step(f and not level), 0, TABLES + 0x4000 + 256 * rnd.randrange(32),
                        r32(), r32(), r32(), r32(), *ud, *u1, *u2, *vd, *v1, *v2, TEXELS + 0x40000 + rnd.randrange(0x1000), TEXELS + 0x40000 + rnd.randrange(0x1000), HEAP + 0x140000 + 0x200, HEAP + 0x140000 + 0x800]
                    depths = b"".join(struct.pack("<I", rnd.randrange(0, 1 << 30)) for _ in range(100 * 32)); used = bytes(rnd.randrange(2) for _ in range(64)); out = []; rows = rnd.randrange(1, ROWS); fade = TABLES + 0x4000 + 256 * rnd.randrange(32)
                    for m in M:
                        # g_fade_tables[0], no fade, is a case of its own in some of the original's fillers
                        state[34] = m.addr("g_fade_tables") if level else fade
                        if level: state[35] = state[34]
                        m.put(STATE, "62I", *[x & 0xFFFFFFFF for x in state]); m.u.mem_write(SCREEN, screen); m.u.mem_write(ZBUF, depths); m.u.mem_write(LINES, used)
                        m.put("g_render_scale", "i", scale); m.put("g_rb_pitch", "i", PITCH * (2 if scale == 1 else 1)); m.put("g_fill_dst", "I", SCREEN); m.put("g_fill_zbuf", "I", ZBUF); m.put("g_fill_lines", "I", LINES)
                        m.call("fill_rows_z" if depth else "fill_rows", rows); out.append((m.get(SCREEN, PITCH * 64), m.get(ZBUF, 400 * 32), m.get(LINES, 64)))
                    check("span %s%s%s kind %d light %d fade %d" % ("z " if depth else "", "blend " if blend else "", "%dx" % scale, kind, l, f), (out[0] == out[1],), (True,))

def palettes(M, rnd, check):
    """inverse_build: the nearest colour of random palettes for all 32768 colours (about 100 million instructions each)"""
    for few in (False, True):
        channels = [bytes(rnd.choice((0, 7, 8, 128, 255)) if few else rnd.randrange(256) for _ in range(256)) for _ in range(3)]; out = []
        for m in M:
            for n, c in zip("rgb", channels): m.u.mem_write(m.addr("g_pal_" + n), c)
            m.u.mem_write(m.addr("g_inverse"), bytes(0x8000)); m.put("g_lib3d_work", "I", HEAP + 0x10000); m.call("inverse_build", count=0)
            out.append((m.get("g_inverse", 0x8000), m.get("g_pal_hicolour", 512)))
        assert len(set(out[0][0])) > 1; check("inverse_build", *out)

def gif_stream(rnd, pixels, bits):
    """the LZW codes of a GIF's image data, in sub-blocks"""
    clear = 1 << bits; acc = n = 0; out = bytearray(); size = bits + 1; table = {}; free = clear + 2; old = None
    def put(code):
        nonlocal acc, n
        acc |= code << n; n += size
        while n >= 8: out.append(acc & 255); acc >>= 8; n -= 8
    put(clear)
    for c in pixels:
        if old is None: old = c; continue
        if (old, c) in table: old = table[old, c]; continue
        put(old)
        if free < 4096:
            table[old, c] = free; free += 1
            if free > 1 << size and size < 12: size += 1
        elif rnd.random() < .01: put(clear); table = {}; free = clear + 2; size = bits + 1
        old = c
    put(old); free += 1
    if free > 1 << size and size < 12: size += 1
    put(clear + 1); out.append(acc & 255); blocks = bytearray()
    while out: k = min(rnd.choice((255, 255, rnd.randrange(1, 256))), len(out)); blocks += bytes([k]) + out[:k]; del out[:k]
    return blocks + b"\0"

def gifs(M, rnd, rounds, check):
    """gif_decode on whole, damaged and cut data; the emulator serves its reads of the file"""
    whole = 0; file = {}
    def serve(m, name):
        def hook(u, address, size, _):
            sp = u.reg_read(UC_X86_REG_ESP); back, buf, n = struct.unpack("<3I", bytes(u.mem_read(sp, 12))); d, at = file["data"], file["at"]
            if name == "sttng3d_getc": r = d[at] if at < len(d) else 0xFFFFFFFF; file["at"] += 1
            else: x = bytes(d[at:at + n]); u.mem_write(buf, x); r = len(x); file["at"] += r
            u.reg_write(UC_X86_REG_EAX, r); u.reg_write(UC_X86_REG_ESP, sp + 4); u.reg_write(unicorn.x86_const.UC_X86_REG_EIP, back)
        a = m.addr(name); return m.u.hook_add(unicorn.UC_HOOK_CODE, hook, begin=a, end=a)
    hooks = [(m, serve(m, name)) for m in M for name in ("sttng3d_getc", "sttng3d_read")]
    for i in range(rounds):
        w = rnd.randrange(1, 200); h = rnd.randrange(1, 160); bits = rnd.randrange(2, 9); run = rnd.choice((1, 4, 30)); damage = i % 4 == 3; flags = 0 if damage else rnd.choice((0, 0x40)); pixels = []
        while len(pixels) < w * h: pixels += [rnd.randrange(1 << bits)] * rnd.randrange(1, run + 1)
        data = gif_stream(rnd, pixels[:w * h], bits); minimum = bits
        if damage:
            k = rnd.randrange(4)
            if k == 0: data = data[:rnd.randrange(len(data))]
            elif k == 1: data[rnd.randrange(len(data))] ^= 1 << rnd.randrange(8)
            elif k == 2: data[1] = rnd.randrange(256)
            else: minimum = rnd.choice((0, 1, 9, -1))
        out = []
        for m in M:
            file["data"] = data; file["at"] = 0; m.u.mem_write(HEAP + 0x10000, b"\xEE" * (w * h + 64)); m.u.mem_write(HEAP + 0x4000, struct.pack("<2h2xB9xI", w, h, flags, HEAP + 0x10000))
            r = m.call("gif_decode", minimum, HEAP + 0x4000) & 0xFFFF; out.append((r, file["at"], m.get(HEAP + 0x10000, w * h + 64)))
        check("gif_decode", *out); whole += out[0][0] == 0 and not damage and bool(flags or out[0][2][:w * h] == bytes(pixels[:w * h]))
    for m, k in hooks: m.u.hook_del(k)
    print(f"GIF pictures decoded whole: {whole} of {rounds - rounds // 4}")

def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 3000; rnd = random.Random(1); M = machines(); bad = {}; n = {}; drawn = 0
    def check(name, *results):
        n[name] = n.get(name, 0) + 1
        if results[0] != results[1]:
            bad[name] = bad.get(name, 0) + 1
            if bad[name] < 3: print(name, "differs:", *[r if not isinstance(r, tuple) else [x.hex() if isinstance(x, bytes) else x for x in r] for r in results])
    for i in range(rounds):
        if i % 50 == 0:
            ints, doubles = view(rnd)
            for m in M:
                for k, v in ints.items(): m.put(k, "i", v)
                for k, v in doubles.items(): m.put(k, "d", v)
        p = [rnd.uniform(-60, 60), rnd.uniform(-60, 60), rnd.uniform(-20, 80)]; e = [rnd.uniform(-30, 30) for _ in range(3)]
        out = []
        for m in M: m.put(HEAP, "6f", *p, *e); out.append(m.call("sphere_is_visible", HEAP, HEAP + 12))
        check("sphere_is_visible", *out)
        out = []; turn = (rnd.uniform(0, 500), rnd.randrange(-0x5000, 0x5000), rnd.randrange(-0x5000, 0x5000))
        for m in M:
            m.call("vec_from_angles", HEAP + 0x100, struct.unpack("<I", struct.pack("<f", turn[0]))[0], turn[1], turn[2]); out.append(m.get(HEAP + 0x100, 12))
        check("vec_from_angles", *out)
        # a polygon: 3 or 4 vertices, projected, then clipped
        count = rnd.choice((3, 4)); mode = rnd.randrange(0, 12); near = rnd.random() < .5; size = rnd.choice((5, 40)); c = [rnd.uniform(-40, 40), rnd.uniform(-30, 30), rnd.uniform(2, 60)]
        pts = [[c[k] + rnd.uniform(-size, size) for k in range(3)] for _ in range(count)]; vals = [[rnd.randrange(0, 0x10000) for _ in range(4)] for _ in range(count)]; out = []; heads = []
        for m in M:
            either = 0; common = -1
            for j, q in enumerate(pts):
                m.put(HEAP + 0x200, "7i", *[0] * 7); m.put(HEAP + 0x20C, "3f", *q); m.call("vertex_project", HEAP + 0x200); v = m.get(HEAP + 0x200, 28); code = struct.unpack("<i", v[24:])[0]
                either |= code; common &= code; heads.append(v)
                for t in (j, count) if j == 0 else (j,):
                    m.u.mem_write(m.addr("g_poly_verts") + 28 * t, v[:12] + struct.pack("<4i", *vals[j])); m.u.mem_write(m.addr("g_clip_verts") + 16 * t, v[12:24] + v[24:28])
            m.put("g_clip_or", "i", either); m.put("g_clip_and", "i", common); m.put(HEAP + 0x300, "i", count)
            r = m.call("polygon_clip", mode, HEAP + 0x300) if either and not common & 0x1F else 0; k = struct.unpack("<i", m.get(HEAP + 0x300, 4))[0]
            used = {0: (0, 12), 1: (0, 28), 2: (0, 28), 3: (0, 20), 4: (0, 12, 16, 20), 7: (0, 12, 16, 20), 5: (0, 12, 16, 28), 6: (0, 12, 16, 28), 8: (0, 16, 20, 28), 9: (0, 16, 20, 28), 10: (0, 12, 20, 28), 11: (0, 12, 20, 28)}[mode]
            out.append((bool(r), k if r else 0, b"".join(m.get(r + 28 * t + used[z], used[z + 1] - used[z]) for t in range(k + 1) for z in range(0, len(used), 2)) if r else b"")); drawn += bool(r)
        check("vertex_project", heads[:count], heads[count:]); check("polygon_clip", *out)
        # a random program over four variables of both kinds, with forward jumps only
        ops = []
        def value(kind): return (2000 + kind, rnd.randrange(2) * 2 + kind) if rnd.random() < .6 else (2100 + kind, rnd.randrange(-9, 10) if kind == 0 else struct.unpack("<i", struct.pack("<f", rnd.uniform(-5, 5)))[0])
        for _ in range(rnd.randrange(1, 12)):
            kind = rnd.randrange(2); w = rnd.randrange(5)
            if w == 0: ops += [value(kind), value(kind), (2200 + rnd.randrange(6), 0), (2307, 3), (2000, 0), (2302, 0)] [:4] + [(2100, rnd.randrange(16)), (2306, 1)]
            elif w == 1: ops += [(2000 + kind, rnd.randrange(2) * 2 + kind), value(kind), (2305, 0)]
            elif w == 2: ops += [value(kind), (2300, 0), (2100, 0), (2306, 0)]
            elif w == 3: ops += [value(kind), value(kind), (2301 + rnd.randrange(3), 0)]
            else: ops += [value(kind), (2101 if kind else 2100, 0x40000000 if kind else 3), (2304, 0)]
        ops.append((2308, 0)); start = [rnd.randrange(-20, 20), struct.unpack("<i", struct.pack("<f", rnd.uniform(-9, 9)))[0], rnd.randrange(-20, 20), struct.unpack("<i", struct.pack("<f", rnd.uniform(-9, 9)))[0]]
        for draw in (0, 1):
            out = []
            for m in M:
                m.u.mem_write(HEAP + 0x1000, b"\0" * 64); m.put(HEAP + 0x1100, "8i", *[z for k, s in enumerate(start) for z in (2000 + k % 2, s)]); m.put(HEAP + 0x2000, "%di" % (2 * len(ops)), *[z for o in ops for z in o])
                m.put(HEAP + 0x3000, "4I", HEAP + 0x1000, HEAP + 0x1100, HEAP + 0x2000, HEAP + 0x2000); m.put("g_model_setting_count", "i", draw * 2); m.put("g_model_settings", "4i", 0, 7, 2, 9)
                m.call("model_commands_run", HEAP + 0x3000, draw); out.append((m.get(HEAP + 0x1000, 64), m.get(HEAP + 0x1100, 32), m.get("g_model_setting_count", 4), m.get("g_model_stack_top", 4)))
            check("model_commands_run", *out)
    spans(M, rnd, max(rounds // 2, 1), check)
    gifs(M, rnd, max(rounds // 15, 4), check)
    palettes(M, rnd, check)
    for k in n:
        if not k.startswith("span"): print(f"{k}: {n[k]} runs, {bad.get(k, 0)} differ")
    k = [x for x in n if x.startswith("span")]; print(f"span fillers: {len(k)} ways to fill, {sum(n[x] for x in k)} triangles, {sum(bad.get(x, 0) for x in k)} differ, in {[x for x in k if x in bad]}")
    print(f"polygons left after clipping: {drawn // 2}")
    return bool(bad)

if __name__ == "__main__": sys.exit(main())
