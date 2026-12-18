#!/usr/bin/env python3
"""Pre-bake the staged art into an RP2350-ready RGB565 blob + index.

Why this exists
    The desktop build decodes PNG at runtime (src/hal/asset_io.h). The RP2350
    has no room for a PNG decoder plus a full ARGB32 image on top of the game,
    so the art is baked ahead of time to the panel's native format: raw
    little-endian RGB565 (hal.h: 0bRRRRRGGGGGGBBBBB in a uint16_t) plus a
    1-bit alpha mask for images that are not fully opaque. The firmware then
    streams one flat blob out of flash/PSRAM with no decode step.

What is written
    assets/rgb565/assets.rgb565.bin     the blob (git-ignored, generated)
    assets/rgb565_manifest.json        committed index of the blob
    src/compat/rgb565_manifest.h       the same index as constexpr C++

Pixel conversion (exact, documented in docs/ASSETS.md)
    r5 = (r * 31 + 127) // 255
    g6 = (g * 63 + 127) // 255
    b5 = (b * 31 + 127) // 255
    value = (r5 << 11) | (g6 << 5) | b5
    The uint16 is written little-endian: low byte first, which is what the
    RP2350 (and SDL_PIXELFORMAT_RGB565 on a little-endian host) expects.

Alpha
    bit = 1 when a >= --alpha-threshold, else 0. The mask is MSB-first over
    the row-major pixel order (bit 7 of byte 0 is pixel 0), with no per-row
    padding: (w*h + 7) // 8 bytes. An image whose every pixel is fully opaque
    (a == 255) gets no mask at all (mask_offset -1, mask_bytes 0); otherwise
    the FULL mask is emitted. RGB565 has no alpha, so a transparent pixel
    keeps its converted colour and the mask decides whether it is drawn.

Blob layout
    Images sorted by staged path. Each record is RGB565 bytes then the
    optional mask bytes, padded with zero bytes to a 4-byte boundary before
    the NEXT record (the last record is not padded). Offsets in the manifest
    are byte offsets into this one blob.

Determinism
    Sorted walk, sorted filters, no timestamps, no absolute paths, no set/dict
    iteration leaking into the output: the same input tree gives byte-identical
    blob/manifest/header regardless of PYTHONHASHSEED or file order.

Usage
    python tools/bake_rgb565.py [--src DIR] [--out FILE] [--manifest FILE]
                               [--header FILE] [--alpha-threshold N]
                               [--only GLOB]... [--exclude GLOB]...
                               [--check] [--quiet]

Exit codes: 0 ok, 1 drift (--check) or bake failure, 2 bad arguments/missing
--src.
"""

from __future__ import annotations

import argparse
import fnmatch
import json
import os
import struct
import sys

import bake_common

# --------------------------------------------------------------------------
# defaults (relative to the working directory, like stage_assets.py)
# --------------------------------------------------------------------------

DEFAULT_SRC = os.path.join("assets", "generated")
DEFAULT_OUT = os.path.join("assets", "rgb565", "assets.rgb565.bin")
DEFAULT_MANIFEST = os.path.join("assets", "rgb565_manifest.json")
DEFAULT_HEADER = os.path.join("src", "compat", "rgb565_manifest.h")
DEFAULT_ALPHA_THRESHOLD = 128

# The staged tree keeps the Java names: .jpg splashes are PNG payloads (with
# Pillow they may also be real JPEGs). Everything else is ignored.
IMAGE_EXTENSIONS = (".png", ".jpg", ".jpeg")

MANIFEST_FORMAT = "rgb565-le+1bpp-mask"

# width/height go into std::int16_t and offsets into std::int32_t.
MAX_DIMENSION = 0x7FFF
MAX_BLOB_BYTES = 0x7FFFFFFF


# --------------------------------------------------------------------------
# input selection
# --------------------------------------------------------------------------

def collect_inputs(src):
    """Every .png/.jpg/.jpeg under src as a sorted forward-slash rel path."""
    entries = []
    for root, dirs, names in os.walk(src):
        dirs.sort()
        for name in sorted(names):
            ext = os.path.splitext(name)[1].lower()
            if ext not in IMAGE_EXTENSIONS:
                continue
            full = os.path.join(root, name)
            if not os.path.isfile(full):
                continue
            rel = os.path.relpath(full, src).replace(os.sep, "/")
            if rel.startswith("../") or rel == "..":
                raise SystemExit("error: walked outside %s: %s" % (src, rel))
            entries.append(rel)
    entries.sort()
    return entries


def is_selected(rel, only, exclude):
    """--only/--exclude match the forward-slash rel path with fnmatch.

    fnmatchcase is used on purpose: fnmatch.fnmatch would fold case and
    separators through os.path.normcase on Windows, making the selection
    depend on the host OS.
    """
    if only and not any(fnmatch.fnmatchcase(rel, pattern) for pattern in only):
        return False
    if any(fnmatch.fnmatchcase(rel, pattern) for pattern in exclude):
        return False
    return True


def host_path(root, rel):
    return os.path.join(root, *rel.split("/"))


# --------------------------------------------------------------------------
# pixel conversion
# --------------------------------------------------------------------------

def rgb565(r, g, b):
    """8-bit RGB -> 16-bit RGB565, rounding to nearest (see module docstring)."""
    r5 = (r * 31 + 127) // 255
    g6 = (g * 63 + 127) // 255
    b5 = (b * 31 + 127) // 255
    return (r5 << 11) | (g6 << 5) | b5


def encode_pixels(width, height, pixels, alpha_threshold):
    """Return (rgb565_le_bytes, mask_bytes_or_None) for one image."""
    count = width * height
    if len(pixels) != count:
        raise ValueError("pixel count %d != %d" % (len(pixels), count))
    if not 0 <= alpha_threshold <= 255:
        raise ValueError("alpha threshold %d outside 0..255" % alpha_threshold)

    rgb = bytearray(count * 2)
    mask = bytearray((count + 7) // 8)
    translucent = False
    for i, px in enumerate(pixels):
        r, g, b, a = px
        struct.pack_into("<H", rgb, i * 2, rgb565(r, g, b))
        if a >= alpha_threshold:
            mask[i >> 3] |= 0x80 >> (i & 7)
        if a != 255:
            translucent = True
    return bytes(rgb), (bytes(mask) if translucent else None)


# --------------------------------------------------------------------------
# baking
# --------------------------------------------------------------------------

def bake(src, alpha_threshold, only=None, exclude=None):
    """Bake the selected tree. Returns a dict with blob/manifest/header/stats.

    Paths in the result are the staged relative paths (forward slashes).
    """
    only = only or []
    exclude = exclude or []
    all_inputs = collect_inputs(src)
    selected = [rel for rel in all_inputs if is_selected(rel, only, exclude)]

    blob = bytearray()
    images = []
    input_bytes = 0
    rgb_total = 0
    mask_total = 0
    with_alpha = 0
    tops = {}

    for index, rel in enumerate(selected):
        full = host_path(src, rel)
        input_bytes += os.path.getsize(full)
        width, height, pixels = bake_common.load_png(full)
        if not (0 < width <= MAX_DIMENSION and 0 < height <= MAX_DIMENSION):
            raise ValueError("%s: %dx%d does not fit std::int16_t"
                             % (rel, width, height))
        rgb, mask = encode_pixels(width, height, pixels, alpha_threshold)

        if index:
            pad = (-len(blob)) % 4
            blob += b"\0" * pad
        rgb_offset = len(blob)
        blob += rgb
        mask_offset = -1
        mask_bytes = 0
        if mask is not None:
            mask_offset = len(blob)
            blob += mask
            mask_bytes = len(mask)
            with_alpha += 1

        rgb_total += len(rgb)
        mask_total += mask_bytes

        top = rel.split("/", 1)[0] if "/" in rel else "(root)"
        stats = tops.setdefault(top, {"images": 0, "rgb_bytes": 0,
                                     "mask_bytes": 0})
        stats["images"] += 1
        stats["rgb_bytes"] += len(rgb)
        stats["mask_bytes"] += mask_bytes

        images.append({
            "path": rel,
            "width": width,
            "height": height,
            "rgb_offset": rgb_offset,
            "rgb_bytes": len(rgb),
            "mask_offset": mask_offset,
            "mask_bytes": mask_bytes,
        })

    if len(blob) > MAX_BLOB_BYTES:
        raise ValueError("blob is %d bytes, does not fit std::int32_t"
                         % len(blob))

    manifest = {
        "format": MANIFEST_FORMAT,
        "alpha_threshold": alpha_threshold,
        "images": images,
        "counts": {"images": len(images), "with_alpha": with_alpha},
        "top_level_bytes": {key: tops[key] for key in sorted(tops)},
        "blob_bytes": len(blob),
    }
    return {
        "blob": bytes(blob),
        "manifest": manifest,
        "manifest_text": json.dumps(manifest, indent=2,
                                    ensure_ascii=False) + "\n",
        "header_text": render_header(images, len(blob)),
        "blob_bytes": len(blob),
        "input_bytes": input_bytes,
        "rgb_bytes": rgb_total,
        "mask_bytes": mask_total,
        "padding_bytes": len(blob) - rgb_total - mask_total,
        "with_alpha": with_alpha,
        "images": len(images),
        "top_level": {key: tops[key] for key in sorted(tops)},
    }


# --------------------------------------------------------------------------
# C++ emission (same style as src/compat/asset_manifest.h)
# --------------------------------------------------------------------------

def c_string_literal(text):
    """ASCII-only C++ literal: non-ASCII UTF-8 bytes are octal-escaped."""
    out = []
    for byte in text.encode("utf-8"):
        if byte == 0x5C:
            out.append("\\\\")
        elif byte == 0x22:
            out.append('\\"')
        elif 0x20 <= byte < 0x7F:
            out.append(chr(byte))
        else:
            out.append("\\%03o" % byte)
    return '"' + "".join(out) + '"'


def render_header(images, blob_bytes):
    lines = [
        "// Generated by tools/bake_rgb565.py - do not edit by hand.",
        "// Index of the pre-baked RGB565 + 1-bit alpha image blob for the",
        "// RP2350 (see docs/ASSETS.md): path relative to the staged asset",
        "// root, size, and byte offsets into assets.rgb565.bin.",
        "#pragma once",
        "",
        "#include <cstdint>",
        "#include <cstring>",
        "",
        "namespace spd {",
        "namespace compat {",
        "",
        "struct BakedImageEntry {",
        "\tconst char* path;",
        "\tstd::int16_t width;",
        "\tstd::int16_t height;",
        "\tstd::int32_t rgbOffset;",
        "\tstd::int32_t maskOffset;",
        "\tstd::int32_t maskBytes;",
        "};",
        "",
    ]
    if images:
        lines.append("inline constexpr BakedImageEntry BAKED_IMAGE_MANIFEST[] = {")
        for image in images:
            lines.append("\t{ %s, %d, %d, %d, %d, %d },"
                         % (c_string_literal(image["path"]),
                            image["width"], image["height"],
                            image["rgb_offset"], image["mask_offset"],
                            image["mask_bytes"]))
        lines.append("};")
    else:
        # A zero-length array is ill-formed C++; one zero entry keeps the
        # symbol valid while BAKED_IMAGE_COUNT == 0 means "never iterate".
        lines.append("inline constexpr BakedImageEntry BAKED_IMAGE_MANIFEST[1]"
                     " = {};")
    lines.extend([
        "",
        "inline constexpr int BAKED_IMAGE_COUNT = %d;" % len(images),
        "",
        "inline constexpr std::int32_t BAKED_IMAGE_BLOB_BYTES = %d;"
        % blob_bytes,
        "",
        "// Linear lookup by exact relative path; nullptr when absent.",
        "inline const BakedImageEntry* findBakedImage(const char* path) {",
        "\tif (!path) return nullptr;",
        "\tfor (int i = 0; i < BAKED_IMAGE_COUNT; ++i) {",
        "\t\tif (std::strcmp(BAKED_IMAGE_MANIFEST[i].path, path) == 0) {",
        "\t\t\treturn &BAKED_IMAGE_MANIFEST[i];",
        "\t\t}",
        "\t}",
        "\treturn nullptr;",
        "}",
        "",
        "}  // namespace compat",
        "}  // namespace spd",
        "",
    ])
    return "\n".join(lines)


# --------------------------------------------------------------------------
# io / check
# --------------------------------------------------------------------------

def read_bytes(path):
    with open(path, "rb") as handle:
        return handle.read()


def read_text(path):
    with open(path, "r", encoding="utf-8", errors="replace") as handle:
        return handle.read()


def report(result, out_path, manifest_path, header_path, out_written,
           manifest_written, header_written, quiet):
    if quiet:
        return
    ratio = (result["blob_bytes"] / result["input_bytes"]
             if result["input_bytes"] else 0.0)
    print("baked %d image(s) (%d with alpha) from %d input bytes"
          % (result["images"], result["with_alpha"], result["input_bytes"]))
    print("  rgb565:  %s" % bake_common.human(result["rgb_bytes"]))
    print("  1bpp mask: %s" % bake_common.human(result["mask_bytes"]))
    print("  padding: %s" % bake_common.human(result["padding_bytes"]))
    print("  blob:    %s (ratio %.3fx blob/input)"
          % (bake_common.human(result["blob_bytes"]), ratio))
    for top, stats in result["top_level"].items():
        print("    %-24s %4d image(s)  rgb %s  mask %s"
              % (top, stats["images"],
                 bake_common.human(stats["rgb_bytes"]),
                 bake_common.human(stats["mask_bytes"])))
    print("%s %s" % ("wrote" if out_written else "unchanged", out_path))
    print("%s %s" % ("wrote" if manifest_written else "unchanged",
                    manifest_path))
    print("%s %s" % ("wrote" if header_written else "unchanged", header_path))


def check(result, out_path, manifest_path, header_path, quiet):
    problems = []
    if not os.path.isfile(out_path):
        problems.append("blob %s is missing" % out_path)
    elif read_bytes(out_path) != result["blob"]:
        problems.append("blob %s is out of date" % out_path)

    if not os.path.isfile(manifest_path):
        problems.append("manifest %s is missing" % manifest_path)
    elif read_text(manifest_path) != result["manifest_text"]:
        problems.append("manifest %s is out of date" % manifest_path)

    if not os.path.isfile(header_path):
        problems.append("header %s is missing" % header_path)
    elif read_text(header_path) != result["header_text"]:
        problems.append("header %s is out of date" % header_path)

    if problems:
        for line in problems:
            print("DRIFT: %s" % line, file=sys.stderr)
        print("rgb565 asset check FAILED (%d problem(s))" % len(problems),
              file=sys.stderr)
        return 1
    if not quiet:
        print("rgb565 asset check passed: %d image(s), %d blob byte(s)"
              % (result["images"], result["blob_bytes"]))
    return 0


# --------------------------------------------------------------------------
# cli
# --------------------------------------------------------------------------

def parse_args(argv):
    parser = argparse.ArgumentParser(
        description="Bake staged art into the RP2350 RGB565 blob + index.")
    parser.add_argument("--src", default=DEFAULT_SRC,
                        help="staged asset tree (default: assets/generated)")
    parser.add_argument("--out", default=DEFAULT_OUT,
                        help="output blob (default: %s)" % DEFAULT_OUT)
    parser.add_argument("--manifest", default=DEFAULT_MANIFEST,
                        help="committed JSON index (default: %s)"
                        % DEFAULT_MANIFEST)
    parser.add_argument("--header", default=DEFAULT_HEADER,
                        help="committed C++ index (default: %s)"
                        % DEFAULT_HEADER)
    parser.add_argument("--alpha-threshold", type=int,
                        default=DEFAULT_ALPHA_THRESHOLD,
                        help="mask bit 1 when alpha >= N (default: %d)"
                        % DEFAULT_ALPHA_THRESHOLD)
    parser.add_argument("--only", action="append", metavar="GLOB",
                        help="bake only paths matching this fnmatch glob "
                             "(repeatable)")
    parser.add_argument("--exclude", action="append", metavar="GLOB",
                        help="skip paths matching this fnmatch glob "
                             "(repeatable)")
    parser.add_argument("--check", action="store_true",
                        help="verify blob + manifest + header; exit 1 on drift")
    parser.add_argument("--quiet", action="store_true",
                        help="suppress progress, keep errors")
    return parser.parse_args(argv)


def main(argv):
    args = parse_args(argv)
    src = os.path.abspath(args.src)
    out_path = os.path.abspath(args.out)
    manifest_path = os.path.abspath(args.manifest)
    header_path = os.path.abspath(args.header)

    if not os.path.isdir(src):
        print("error: --src directory not found: %s (run "
              "tools/stage_assets.py first)" % src, file=sys.stderr)
        return 2
    if not 0 <= args.alpha_threshold <= 255:
        print("error: --alpha-threshold must be 0..255, got %d"
              % args.alpha_threshold, file=sys.stderr)
        return 2

    try:
        result = bake(src, args.alpha_threshold, args.only, args.exclude)
    except (OSError, ValueError) as exc:
        print("error: bake failed: %s" % exc, file=sys.stderr)
        return 1
    if result["images"] == 0:
        print("error: no image files selected under %s" % src,
              file=sys.stderr)
        return 2

    if args.check:
        return check(result, out_path, manifest_path, header_path, args.quiet)

    out_written = bake_common.write_if_changed(out_path, result["blob"])
    manifest_written = bake_common.write_if_changed(
        manifest_path, result["manifest_text"].encode("utf-8"))
    header_written = bake_common.write_if_changed(
        header_path, result["header_text"].encode("utf-8"))
    report(result, out_path, manifest_path, header_path, out_written,
           manifest_written, header_written, args.quiet)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
