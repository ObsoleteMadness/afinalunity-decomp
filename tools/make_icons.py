"""Cut assets/icon/icon-sheet.png into the program's icons, and make the icon files of Windows and macOS from them.

    python tools/make_icons.py        writes assets/icon/icon-16.png ... icon-1024.png, trek.ico and trek.icns
Each size has a drawing of its own on the sheet (the small ones have less in them).  Run it after a change of the sheet."""
import io, pathlib, struct
from PIL import Image

DIR = pathlib.Path(__file__).resolve().parents[1] / "assets/icon"
# size: the drawing's box on the sheet (left, top, right, bottom), without the label below it
DRAWINGS = {1024: (218, 123, 1352, 1349), 512: (1587, 106, 2249, 809), 256: (1559, 974, 1933, 1371), 128: (2078, 971, 2276, 1157),
            64: (2389, 1027, 2535, 1159), 32: (2130, 1292, 2212, 1380), 16: (2434, 1323, 2483, 1378)}
FAINT = 8                                                 # less opaque than this is dirt around the drawings


def cut(sheet, size):
    drawing = sheet.crop(DRAWINGS[size])
    drawing.putalpha(drawing.getchannel("A").point(lambda a: a if a >= FAINT else 0))
    side = max(drawing.size)
    side += 2 * round(side / 64)                          # a narrow margin
    square = Image.new("RGBA", (side, side))
    square.paste(drawing, ((side - drawing.width) // 2, (side - drawing.height) // 2))
    return square.resize((size, size), Image.LANCZOS)


def png(image):
    out = io.BytesIO()
    image.save(out, "PNG", optimize=True)
    return out.getvalue()


def bitmap(image):
    """The form of an icon's small pictures: BGRA rows from the bottom up, then a mask of 1 bit for each pixel (unused: there is alpha)."""
    w, h = image.size
    rows = image.transpose(Image.FLIP_TOP_BOTTOM).tobytes("raw", "BGRA")
    mask = bytes((w + 31) // 32 * 4 * h)
    return struct.pack("<IiiHHIIiiII", 40, w, 2 * h, 1, 32, 0, len(rows) + len(mask), 0, 0, 0, 0) + rows + mask


def ico(icons):
    """Windows: 256 is the largest size that the format has."""
    pictures = [(s, png(icons[s]) if s == 256 else bitmap(icons[s])) for s in sorted(icons) if s <= 256]
    head, body = struct.pack("<3H", 0, 1, len(pictures)), b""
    for s, data in pictures:
        head += struct.pack("<4B2H2I", s & 255, s & 255, 0, 0, 1, 32, len(data), 6 + 16 * len(pictures) + len(body))
        body += data
    return head + body


def packed(channel):
    """The run-length packing of icns: 0-127 = that many bytes and one more follow, 128-255 = the next byte, 3-130 times."""
    out, plain, i = bytearray(), bytearray(), 0
    def flush():
        for k in range(0, len(plain), 128): out.extend([len(plain[k:k + 128]) - 1, *plain[k:k + 128]])
        plain.clear()
    while i < len(channel):
        n = 1
        while n < 130 and i + n < len(channel) and channel[i + n] == channel[i]: n += 1
        if n >= 3: flush(); out.extend([n + 125, channel[i]])
        else: plain.extend(channel[i:i + n])
        i += n
    flush()
    return bytes(out)


def argb(image):
    r, g, b, a = image.split()
    return b"ARGB" + b"".join(packed(c.tobytes()) for c in (a, r, g, b))


def icns(icons):
    """macOS: each size, and again as the sharp version of the size half as large."""
    kinds = [("ic04", 16), ("ic05", 32), ("ic11", 32), ("ic12", 64), ("ic07", 128), ("ic13", 256), ("ic08", 256), ("ic14", 512), ("ic09", 512), ("ic10", 1024)]
    body = b""
    for kind, size in kinds:
        data = argb(icons[size]) if kind in ("ic04", "ic05") else png(icons[size])
        body += kind.encode() + struct.pack(">I", len(data) + 8) + data
    return b"icns" + struct.pack(">I", len(body) + 8) + body


def main():
    sheet = Image.open(DIR / "icon-sheet.png").convert("RGBA")
    icons = {size: cut(sheet, size) for size in DRAWINGS}
    for size, image in icons.items(): (DIR / f"icon-{size}.png").write_bytes(png(image))
    (DIR / "trek.ico").write_bytes(ico(icons))
    (DIR / "trek.icns").write_bytes(icns(icons))


if __name__ == "__main__":
    main()
