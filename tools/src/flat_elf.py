"""flat_elf.py: wraps build/re/flat.bin (STTNG.OVL flattened by tools/re/le_loader.py: code at 0x10000, data at 0xf0000) in
a minimal ELF32 i386 executable, with a function symbol for every function in tools/re/tables/funcs.tsv (named from
src/MERGED.tsv where the function has a name there).  Tools that cannot set a load base or create functions by
address (Binary Ninja's MCP server, for one) then see our addresses and function extents.  Writes build/re/flat.elf.
"""
import struct, pathlib
R = pathlib.Path(__file__).resolve().parents[2]
BASE, DATA = 0x10000, 0xf0000
img = (R / "build/re/flat.bin").read_bytes()
end = BASE + len(img)

names = {}
for row in (R / "src/MERGED.tsv").read_text("utf-8").splitlines()[1:]:
    p = row.split("\t")
    if len(p) >= 2:
        names[int(p[0], 16)] = p[1]
funcs = []
for row in (R / "tools/re/tables/funcs.tsv").read_text("utf-8").splitlines():
    p = row.split("\t")
    if len(p) >= 3 and p[0].strip():
        va, size = int(p[0], 16), int(p[1])
        funcs.append((va, size, names.get(va, p[2])))

# file layout: ehdr, 2 phdrs, image (one blob), strtab, symtab, shstrtab, section headers
EH, PH, SH = 52, 32, 40
img_off = 0x1000
shstr = b"\0.text\0.data\0.symtab\0.strtab\0.shstrtab\0"
def sidx(n): return shstr.index(n.encode() + b"\0")
strtab = bytearray(b"\0"); syms = [b"\0" * 16]
seen = set()
for va, size, nm in sorted(funcs):
    n = nm.encode("ascii", "replace")
    if n in seen:
        n += b"_%x" % va
    seen.add(n)
    off = len(strtab); strtab += n + b"\0"
    syms.append(struct.pack("<IIIBBH", off, va, size, 0x12, 0, 1))   # GLOBAL FUNC in .text (section 1)
symtab = b"".join(syms)
str_off = img_off + len(img)
sym_off = (str_off + len(strtab) + 3) & ~3
shs_off = sym_off + len(symtab)
sh_off = (shs_off + len(shstr) + 3) & ~3
text_len = DATA - BASE
ehdr = struct.pack("<16sHHIIIIIHHHHHH", b"\x7fELF\x01\x01\x01" + b"\0" * 9, 2, 3, 1, BASE, EH, sh_off, 0, EH, PH, 2, SH, 6, 5)
ph = struct.pack("<IIIIIIII", 1, img_off, BASE, BASE, text_len, text_len, 5, 0x1000)
ph += struct.pack("<IIIIIIII", 1, img_off + text_len, DATA, DATA, len(img) - text_len, len(img) - text_len, 6, 0x1000)
sh = [b"\0" * SH,
      struct.pack("<IIIIIIIIII", sidx(".text"), 1, 6, BASE, img_off, text_len, 0, 0, 16, 0),
      struct.pack("<IIIIIIIIII", sidx(".data"), 1, 3, DATA, img_off + text_len, len(img) - text_len, 0, 0, 16, 0),
      struct.pack("<IIIIIIIIII", sidx(".symtab"), 2, 0, 0, sym_off, len(symtab), 4, 1, 4, 16),
      struct.pack("<IIIIIIIIII", sidx(".strtab"), 3, 0, 0, str_off, len(strtab), 0, 0, 1, 0),
      struct.pack("<IIIIIIIIII", sidx(".shstrtab"), 3, 0, 0, shs_off, len(shstr), 0, 0, 1, 0)]
out = bytearray(ehdr + ph)
out += b"\0" * (img_off - len(out)) + img + strtab
out += b"\0" * (sym_off - len(out)) + symtab + shstr
out += b"\0" * (sh_off - len(out)) + b"".join(sh)
(R / "build/re/flat.elf").write_bytes(out)
print("build/re/flat.elf: %d functions, %d bytes" % (len(funcs), len(out)))
