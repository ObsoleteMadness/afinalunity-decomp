"""emu_portable.py: runs the portable C of the drawing, unpacking and ADPCM routines (src/lib/draw_*.c, unpack.c, adpcm.c, as the SDL build compiles
them) and the original's code (STTNG.OVL, under the Unicorn emulator) on the same random input, and compares every byte they write.
  python tools/src/emu_portable.py [rounds]      A comparison tool: no build reads the original.  Needs `pip install unicorn` and MSYS2's 64-bit GCC."""
import ctypes as C, os, pathlib, random, struct, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[2]; sys.path[:0] = [str(R / "tools/re"), str(R / "tools/src")]
import le_loader, unicorn
from unicorn.x86_const import UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_EAX, UC_X86_REG_ES, UC_X86_REG_ESP, UC_X86_REG_GDTR, UC_X86_REG_SS
from check_operands import global_addresses

W, H = 640, 480; STACK = 0x7000000; HEAP = 0x6000000; STOP = 0x5000000; FRAME = 0x4000000; PAD = 0x10000
GCC = pathlib.Path(os.environ.get("MSYS2") or "C:/msys64") / "ucrt64/bin/gcc.exe" if os.name == "nt" else pathlib.Path("gcc")
SRC = ["draw_image", "unpack", "draw_text", "draw_line", "adpcm"]

def library():
    out = R / "build/sdl/portable"; out.mkdir(parents=True, exist_ok=True); dll = out / "portable.dll"; glue = out / "glue.c"
    glue.write_text("unsigned char *g_frame_buffer; int g_screen_width = %d, g_screen_height = %d; char *g_current_font, *g_font_table[10];\n" % (W, H))
    env = dict(os.environ); env["PATH"] = str(GCC.parent) + os.pathsep + env["PATH"]
    subprocess.run([str(GCC), "-shared", "-O1", "-g", "-std=gnu89", "-DPLATFORM_SDL", "-funsigned-char", "-fpack-struct=1", "-fno-strict-aliasing", "-fwrapv", "-I" + str(R / "src/include"),
                    "-o", str(dll), str(glue), *[str(R / f"src/lib/{s}.c") for s in SRC]], check=True, env=env)
    return C.CDLL(str(dll))

class Original:
    def __init__(self):
        le = le_loader.LE(str(R / "original/stunity/cd/STTNGINS/STTNG.OVL")); self.at = {}
        for l in (R / "src/MERGED.tsv").read_text("utf-8").splitlines()[1:]: c = l.split("\t"); self.at[c[1]] = int(c[0], 16)
        self.data = global_addresses(); self.u = u = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        for a, n in ((0, 0x800000), (STOP, 0x1000), (HEAP, 0x200000), (STACK, 0x100000), (FRAME, 0x100000)): u.mem_map(a, n)
        for o in le.objs: u.mem_write(o["base"], bytes(o["buf"]))
        gdt = 0x700000; u.mem_write(gdt, struct.pack("<3Q", 0, 0xCF9B000000FFFF, 0xCF93000000FFFF)); u.reg_write(UC_X86_REG_GDTR, (0, gdt, 23, 0))      # flat segments: the text routines load ES from DS
        u.reg_write(UC_X86_REG_CS, 8); [u.reg_write(k, 16) for k in (UC_X86_REG_SS, UC_X86_REG_DS, UC_X86_REG_ES)]
        self.put("g_frame_buffer", FRAME + PAD); self.put("g_screen_width", W); self.put("g_screen_height", H); self.put("g_screen_page_size", W * H)
        u.mem_write(self.data["g_screen_row_table"], struct.pack("<%dI" % H, *[FRAME + PAD + W * y for y in range(H)]))
    def put(self, name, v): self.u.mem_write(self.data[name], struct.pack("<I", v & 0xFFFFFFFF))
    def call(self, f, *args):
        sp = STACK + 0x80000; self.u.mem_write(sp, struct.pack("<%dI" % (len(args) + 1), STOP, *[a & 0xFFFFFFFF for a in args])); self.u.reg_write(UC_X86_REG_ESP, sp)
        self.u.emu_start(self.at[f], STOP, count=60000000); return self.u.reg_read(UC_X86_REG_EAX)

class Bits:
    def __init__(self): self.v = 0; self.n = 0
    def add(self, v, n): self.v = self.v << n | v; self.n += n
    def bytes(self): p = -self.n % 8; return (self.v << p).to_bytes((self.n + p) // 8, "big") + b"\0" * 8

def packed(rnd, w, h, kind, background):
    """a random packed picture of w x h pixels, or None if its last run came out too long"""
    b = Bits(); left = w * h
    if kind == 4: return struct.pack("<HH", background, 4) + bytes(rnd.choice((background, rnd.randrange(256))) for _ in range(left))
    while left > 0:
        r = rnd.randrange
        if kind == 2:
            k = r(4); n = 1
            b.add(k, 2)
            if k == 0: n = r(1, 257); b.add(n - 1, 8)
            else:
                b.add(rnd.choice((r(256), background)), 8)
                if k == 2: n = r(1, 9); b.add(n - 1, 3)
                if k == 3: n = r(1, 257); b.add(n - 1, 8)
        else:
            k = r(7)
            if k == 0: b.add(r(8), 4); n = 1
            elif k == 1: n = r(1, 9); b.add(2 << 5 | r(4) << 3 | n - 1, 7)
            elif k == 2: n = r(1, 3); b.add(6 << 8 | r(128) << 1 | n - 1, 11)
            elif k == 3: n = r(1, 33); b.add(14 << 5 | n - 1, 9)
            elif k == 4: n = r(1, 17); b.add(30 << 11 | r(128) << 4 | n - 1, 16)
            elif k == 5: n = r(1, 257); b.add(62 << 16 | r(256) << 8 | n - 1, 22)
            elif left >= w and r(4) == 0 and left % w == 0: n = w; b.add(0x7F, 7)
            else: continue
        if n > left: return None              # the original does not check that a run fits
        left -= n
    return struct.pack("<BBHI", background, rnd.randrange(256), kind, 0)[:4] + b.bytes()

def picture(rnd, kind, background):
    while True:
        w, h = (rnd.randrange(1, 40), rnd.randrange(1, 30)) if rnd.random() < .7 else (rnd.randrange(20, 90), rnd.randrange(4, 30)); data = packed(rnd, w, h, kind, background)
        if data: return w, h, data

def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 150; seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    rnd = random.Random(seed); L = library(); O = Original(); n = {}; bad = {}
    buf = (C.c_ubyte * 0x100000)(); C.c_void_p.in_dll(L, "g_frame_buffer").value = C.addressof(buf) + PAD
    noise = bytes(rnd.getrandbits(8) for _ in range(0x100000))
    def compare(name, note, f, args, mem=b"", spill=None, result=False):
        """args: ints, or ('mem', offset) for a place in `mem`; `spill`: the original may write up to 16 bytes too many there"""
        C.memmove(buf, noise, len(noise)); O.u.mem_write(FRAME, noise); m = (C.c_ubyte * (len(mem) + 64))(); C.memmove(m, mem, len(mem)); O.u.mem_write(HEAP, mem + b"\0" * 64)
        x = O.call(f, *[HEAP + a[1] if isinstance(a, tuple) else a for a in args])
        g = getattr(L, f); y = g(*[C.c_void_p(C.addressof(m) + a[1]) if isinstance(a, tuple) else C.c_int(a) for a in args])
        if spill is not None: O.u.mem_write(HEAP + spill, bytes(m)[spill:spill + 16])
        ok = bytes(buf) == bytes(O.u.mem_read(FRAME, len(noise))) and bytes(m)[:len(mem)] == bytes(O.u.mem_read(HEAP, len(mem))) and (not result or x == y & 0xFFFFFFFF)
        n[name] = n.get(name, 0) + 1
        if not ok:
            bad[name] = bad.get(name, 0) + 1
            if bad[name] < 4:
                a, b = bytes(buf), bytes(O.u.mem_read(FRAME, len(noise))); k = [i for i in range(len(a)) if a[i] != b[i]]
                c, d = bytes(m)[:len(mem)], bytes(O.u.mem_read(HEAP, len(mem))); q = [i for i in range(len(c)) if c[i] != d[i]]
                print(name, note, "args", args, "| screen", len(k), [((i - PAD) % W, (i - PAD) // W, a[i], b[i]) for i in k[:4]], "| memory", len(q), [(i, c[i], d[i]) for i in q[:4]], "| result", x, y)
    def both(f, *args): O.call(f, *args); getattr(L, f)(*[C.c_int(a) for a in args])
    # a font of each kind
    fonts = []
    for k, colored in enumerate((0, 0, 1, 1)):
        width_bytes, height, first, last = (rnd.randrange(1, 3), rnd.randrange(5, 12), 32, 127) if not colored else (1, 12, 32, 127)
        stride = rnd.randrange(6, 14); size = 1 + (width_bytes if not colored else stride) * height; fixed = 0
        fonts.append(bytes([width_bytes, height, first, last]) + struct.pack("<H", size) + bytes([fixed, colored, stride]) + b"".join(
            bytes([rnd.randrange(2, stride + 1 if colored else 8 * width_bytes + 1)]) + bytes(rnd.choice((0, 0xD, rnd.randrange(256))) for _ in range(size - 1)) for _ in range(256)))
    keep = [C.create_string_buffer(f, len(f)) for f in fonts]; table = (C.c_void_p * 10).in_dll(L, "g_font_table"); at = HEAP + 0x100000
    for k, f in enumerate(fonts):
        O.u.mem_write(at, f); O.u.mem_write(O.data["g_font_table"] + 4 * k, struct.pack("<I", at)); table[k] = C.addressof(keep[k]); at += len(f) + 16 & ~15
    for i in range(rounds):
        r = rnd.randrange; w, h = r(1, 60), r(1, 40); pic = struct.pack("<HH", w, h) + bytes(rnd.choice((0xD, 0, r(256))) for _ in range(w * h)); x, y = r(0, W - w), r(0, H - h)
        compare("screen_draw_image", "", "screen_draw_image", [x, y, ("m", 0)], pic)
        compare("screen_draw_transparent", "", "screen_draw_transparent", [x, y, ("m", 0)], pic)
        both("blit_set_transparent_color", rnd.choice((0, 0xD, r(256)))); compare("screen_draw_image_clipped", "%dx%d" % (w, h), "screen_draw_image_clipped", [r(-40, W + 40), r(-40, H + 40), ("m", 0)], pic)
        scale = rnd.choice((256, r(40, 256), r(256, 900))); compare("screen_draw_scaled", "%dx%d" % (w, h), "screen_draw_scaled", [r(-30, W + 30), r(-30, H + 30), ("m", 0), len(pic), scale, r(-w, 4), r(-h, 4)], pic)
        compare("screen_grab_rect", "", "screen_grab_rect", [x, y, w, h, ("m", 0), 0], bytes(w * h + 8))
        compare("image_to_masked_words", "", "image_to_masked_words", [("m", 0), ("m", len(pic))], pic + bytes(2 * w * h + 4))
        for kind in (1, 2, 4):
            background = rnd.choice((0, 0xD, r(256))); pw, ph, data = picture(rnd, kind, background); note = "kind %d, %dx%d" % (kind, pw, ph); start = 4 + pw * ph + 32; start += -start % 4
            ref = data + b"\0" * (-len(data) % 4) if rnd.random() < .3 else None; mem = bytes(start) + (ref + struct.pack("<HHI", 0, 3, len(ref)) if ref else data); src = ("m", start + (len(ref) if ref else 0))
            compare("image_unpack %d" % kind, note, "image_unpack", [pw, ph, src, ("m", 0)], mem, spill=4 + pw * ph)
            if kind != 4: compare("screen_draw_packed %d" % kind, note, "screen_draw_packed", [r(0, W - pw), rnd.choice((r(0, H - ph), H - r(1, ph + 1))), pw, ph, src], mem)
        font = r(4) | rnd.choice((0, 0x80, 0x40, 0xC0)) << 8; both("screen_select_font", font); both("screen_set_text_colors", r(256), r(256)); s = bytes(r(32, 127) for _ in range(r(0, 20))) + b"\0"
        compare("screen_draw_text", "font %x" % font, "screen_draw_text", [r(0, 300), r(0, 440), ("m", 0)], s); compare("text_pixel_width", "", "text_pixel_width", [("m", 0), r(0, 25)], s, result=True)
        if r(3) == 0: both("screen_save_text_state"); both("screen_select_font", r(4)); both("screen_set_text_colors", 1, 2); both("screen_restore_text_state")
        compare("restored text state", "font %x" % font, "screen_draw_text", [r(0, 300), r(0, 440), ("m", 0)], s)
        clip = (r(0, 200), r(0, 200), r(300, 640), r(250, 480)); compare("screen_set_clip", "", "screen_set_clip", [("m", 0)], struct.pack("<4i", *clip)); p = lambda: (r(0, W), r(0, H)); (a, b), (c, d) = p(), p()
        compare("screen_draw_line", "clip %s" % (clip,), "screen_draw_line", [a, b, c, d, r(256)]); compare("screen_put_pixel", "clip %s" % (clip,), "screen_put_pixel", [a, b, r(256)])
        if r(3) == 0: compare("screen_draw_line, level", "", "screen_draw_line", [a, b, c, b, r(256)]); compare("screen_draw_line, upright", "", "screen_draw_line", [a, b, a, d, r(256)])
        compare("screen_draw_hline", "", "screen_draw_hline", [b, min(a, c), max(a, c), r(256)]); compare("screen_draw_vline", "", "screen_draw_vline", [a, min(b, d), max(b, d), r(256)])
        for stereo in (0, 1):
            bits = rnd.choice((8, 16)); samples = r(1, 300) * 2; code = bytes(r(256) for _ in range(samples + 8)); state = b"".join(struct.pack("<iihhhh", r(-32768, 32768), 0, 7, 0, bits, 0) for _ in range(2)); room = samples * 2 + 16
            compare("adpcm_decode_%s, %d bits" % (("mono", "stereo")[stereo], bits), "", ("adpcm_decode_mono", "adpcm_decode_stereo")[stereo], [("m", 32 + room), ("m", 32), samples * 2 // (2 if stereo else 1), ("m", 0)], state + bytes(room) + code)
    for k in sorted(n): print("%-34s %6d compared, %d differ" % (k, n[k], bad.get(k, 0)))
    sys.exit(bool(bad))

main()
