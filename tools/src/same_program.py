"""Are two dos-original programs the same but for the order of their relocations?

    python tools/src/same_program.py OLD.exe NEW.exe

Watcom 10.0 can write an object's relocations in another order when the computer is busy.  Then the sha1sum of trek.exe differs although every byte of
code and data and every relocation is the same.  Exit code 0: the same program."""
import struct, sys


def load(name):
    """-> (the relocations of each page, everything from the first page of code to the end)"""
    d = open(name, "rb").read()
    le = d.find(b"LE\0\0")
    field = lambda at: struct.unpack_from("<I", d, le + at)[0]
    count, records = field(0x14), le + field(0x6c)
    starts, pages = struct.unpack_from(f"<{count + 1}I", d, le + field(0x68)), []
    for page in range(count):
        i, end, found = records + starts[page], records + starts[page + 1], []
        while i < end:
            begin, kind, flags = i, d[i], d[i + 1]
            if kind & 0x20 or flags & 3: raise ValueError(f"{name}: a kind of relocation that Watcom does not write here")
            i += 4 + (2 if flags & 0x40 else 1)                             # kind, flags, place; the object's number
            if kind & 15 != 2: i += 4 if flags & 0x10 else 2                # its offset; a selector has none
            found.append(d[begin:i])
        pages.append(found)
    return pages, d[field(0x80):]


def main():
    (old, old_code), (new, new_code) = map(load, sys.argv[1:3])
    same = old_code == new_code and [sorted(p) for p in old] == [sorted(p) for p in new]
    print("the same program" if same else "NOT the same: " + ("the relocations differ" if old_code == new_code else "the code or data differ"), end="")
    print(f"; {sum(a != b for a, b in zip(old, new))} pages have their relocations in another order")
    return not same


if __name__ == "__main__": sys.exit(main())
