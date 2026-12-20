"""Print the original game's mono debug text page from a running dosbox-automation.

    python -I tools/re/dosbox_mono.py [--base 0xD0000]

    python -I tools/re/dosbox_mono.py --cursor     # also report the pointer cell (attribute 0x78/0x79) and inverse (0x70) runs

Needs the game started from an OVL patched with `patch_ovl.py ... debug-menu,mono-ram`
(the page is at 0xD0000 instead of 0xB0000) and the emulator's web API enabled
(docs/engine/debug-and-launch.md). Prints 80x25 cells (CP437 chars; attribute 0x70 = inverse).
"""
import argparse
import base64
import json
import os
import sys
import urllib.request

TOKEN = os.path.expandvars(r"%LOCALAPPDATA%\dosbox-automation\webserver\api_token")


def read(offset, length, url=os.environ.get("DOSBOX_API_URL", "http://127.0.0.1:8390")):
    tok = open(TOKEN).read().strip()
    req = urllib.request.Request("%s/api/v1/memory/%d/%d" % (url, offset, length),
                                 headers={"Authorization": "Bearer " + tok})
    resp = urllib.request.urlopen(req, timeout=10)
    raw = resp.read()
    if "json" in resp.headers.get("Content-Type", ""):  # JSON with base64 data (raw bytes can start with '{')
        j = json.loads(raw)
        return base64.b64decode(j.get("memory", j)["data"])
    return raw


def page(base=0xD0000):
    return read(base, 4000)


def render(buf):
    rows = []
    for r in range(25):
        cells = buf[r * 160:(r + 1) * 160]
        rows.append("".join(bytes([c]).decode("cp437") if c >= 32 else " " for c in cells[0::2]).rstrip())
    return "\n".join(rows)


def cursor_cells(buf):
    """(row, col) of every pointer cell: win_02fc15 toggles the attribute byte between 0x78 and 0x79."""
    return [(i // 160, (i % 160) // 2) for i in range(1, 4000, 2) if buf[i] in (0x78, 0x79)]


def inverse_runs(buf):
    """(row, first col, last col, text) for each run of inverse-video cells (attribute 0x70): the highlighted menu title or item."""
    out = []
    for r in range(25):
        row = buf[r * 160:(r + 1) * 160]
        c = 0
        while c < 80:
            if row[c * 2 + 1] == 0x70:
                e = c
                while e + 1 < 80 and row[(e + 1) * 2 + 1] == 0x70:
                    e += 1
                out.append((r, c, e, "".join(bytes([row[k * 2]]).decode("cp437") for k in range(c, e + 1))))
                c = e + 1
            else:
                c += 1
    return out


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")  # the page uses CP437 block characters; the Windows console default fails
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", type=lambda x: int(x, 0), default=0xD0000)
    ap.add_argument("--cursor", action="store_true")
    a = ap.parse_args()
    buf = page(a.base)
    print(render(buf))
    if a.cursor:
        print("pointer cells (row, col):", cursor_cells(buf))
        for run in inverse_runs(buf):
            print("inverse run row %d cols %d-%d %r" % run)
