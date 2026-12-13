"""Shared helpers for the SPD asset bake pipeline.

No third-party deps are required: Pillow is used when it is importable (much
faster, handles every PNG variant), otherwise a minimal pure-python PNG
decoder in this file is used.  Both paths return the same thing:
(width, height, list of (r,g,b,a) tuples, row-major).
"""

from __future__ import annotations

import io
import os
import struct
import sys
import zlib

# --------------------------------------------------------------------------
# paths
# --------------------------------------------------------------------------

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_DIR = os.path.dirname(TOOLS_DIR)          # spd_mcu/
ASSETS_OUT = os.path.join(REPO_DIR, "assets")

# The Java original.  READ ONLY.  Override with SPD_SRC if the tree moves.
SPD_SRC = os.environ.get(
    "SPD_SRC",
    os.path.join(os.path.dirname(REPO_DIR), "shattered-pixel-dungeon"),
)
SPD_ASSETS = os.path.join(SPD_SRC, "core", "src", "main", "assets")
SPD_JAVA = os.path.join(SPD_SRC, "core", "src", "main", "java")
SPD_CLASSES_JAVA = os.path.join(SPD_SRC, "SPD-classes", "src", "main", "java")

# Gameplay art that gets baked into atlases.
ART_DIRS = ("environment", "sprites", "interfaces", "effects", "fonts")


def jpath(*parts: str) -> str:
    return os.path.join(SPD_ASSETS, *parts)


def out_path(*parts: str) -> str:
    return os.path.join(ASSETS_OUT, *parts)


# --------------------------------------------------------------------------
# minimal PNG decoder (fallback; no deps)
# --------------------------------------------------------------------------

_PNG_SIG = b"\x89PNG\r\n\x1a\n"


def _unfilter(raw: bytes, w: int, h: int, bpp: int, stride: int) -> bytearray:
    out = bytearray(h * stride)
    prev = bytearray(stride)
    pos = 0
    for y in range(h):
        ft = raw[pos]
        pos += 1
        line = bytearray(raw[pos:pos + stride])
        pos += stride
        if ft == 0:
            pass
        elif ft == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i - bpp]) & 0xFF
        elif ft == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 0xFF
        elif ft == 3:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                line[i] = (line[i] + ((a + prev[i]) >> 1)) & 0xFF
        elif ft == 4:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                c = prev[i - bpp] if i >= bpp else 0
                b = prev[i]
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[i] = (line[i] + pr) & 0xFF
        else:
            raise ValueError("bad PNG filter type %d" % ft)
        out[y * stride:(y + 1) * stride] = line
        prev = line
    return out


def _decode_png(data: bytes):
    if not data.startswith(_PNG_SIG):
        raise ValueError("not a PNG")
    pos = 8
    w = h = depth = ctype = None
    idat = bytearray()
    plte = None
    trns = None
    while pos < len(data):
        (length,) = struct.unpack(">I", data[pos:pos + 4])
        ctag = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if ctag == b"IHDR":
            w, h, depth, ctype, _comp, _filt, interlace = struct.unpack(">IIBBBBB", body)
            if interlace:
                raise ValueError("interlaced PNG not supported by fallback decoder")
        elif ctag == b"PLTE":
            plte = body
        elif ctag == b"tRNS":
            trns = body
        elif ctag == b"IDAT":
            idat += body
        elif ctag == b"IEND":
            break
    raw = zlib.decompress(bytes(idat))

    nch = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[ctype]
    bits = nch * depth
    stride = (w * bits + 7) // 8
    bpp = max(1, bits // 8)
    px = _unfilter(raw, w, h, bpp, stride)

    samples = []          # list of per-pixel tuples in native depth
    if depth == 8:
        for y in range(h):
            row = px[y * stride:(y + 1) * stride]
            samples.append([tuple(row[i:i + nch]) for i in range(0, w * nch, nch)])
    else:                  # 1/2/4-bit greyscale or palette
        per = 8 // depth
        mask = (1 << depth) - 1
        for y in range(h):
            row = px[y * stride:(y + 1) * stride]
            vals = []
            for byte in row:
                for k in range(per):
                    vals.append((byte >> (8 - depth * (k + 1))) & mask)
                if len(vals) >= w:
                    break
            samples.append(vals[:w])

    out = []
    for y in range(h):
        for x in range(w):
            s = samples[y][x]
            if ctype == 6:
                r, g, b, a = s
            elif ctype == 3:
                idx = s if isinstance(s, int) else s[0]
                r, g, b = plte[idx * 3:idx * 3 + 3]
                a = trns[idx] if (trns and idx < len(trns)) else 255
            elif ctype == 2:
                r, g, b = s
                a = 255
            elif ctype == 0:
                v = s if isinstance(s, int) else s[0]
                if depth < 8:
                    v = v * 255 // mask
                r = g = b = v
                a = 255
            else:  # ctype 4
                v = s if isinstance(s, int) else s[0]
                r = g = b = v
                a = samples[y][x][1] if isinstance(s, tuple) else 255
            out.append((r, g, b, a))
    return w, h, out


def load_png(path: str):
    """Return (w, h, [(r,g,b,a), ...]) row-major."""
    with open(path, "rb") as f:
        data = f.read()
    try:
        from PIL import Image
    except ImportError:
        Image = None
    if Image is not None:
        im = Image.open(io.BytesIO(data))
        if im.mode != "RGBA":
            im = im.convert("RGBA")
        return im.size[0], im.size[1], list(im.getdata())
    return _decode_png(data)


# --------------------------------------------------------------------------
# output helpers
# --------------------------------------------------------------------------

def write_if_changed(path: str, blob: bytes) -> bool:
    """Write only when contents differ, so re-running the bake is idempotent.

    Returns True if the file was (re)written.
    """
    if os.path.exists(path):
        with open(path, "rb") as f:
            if f.read() == blob:
                return False
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(blob)
    os.replace(tmp, path)
    return True


def write_text_if_changed(path: str, text: str) -> bool:
    return write_if_changed(path, text.encode("utf-8"))


def human(n: int) -> str:
    if n < 1024:
        return "%d B" % n
    if n < 1024 * 1024:
        return "%.1f KiB" % (n / 1024.0)
    return "%.2f MiB" % (n / 1048576.0)


def banner(title: str) -> None:
    sys.stdout.write("\n=== %s ===\n" % title)
