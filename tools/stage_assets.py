#!/usr/bin/env python3
"""Stage the Shattered Pixel Dungeon art/sound assets and index them.

The Java game ships its assets as loose files under core/src/main/assets.
spd_mcu wants the same tree staged (so a loader can address a file by its
original relative path) plus a checked-in index that both C++ and the tests
can look at without touching the filesystem:

    assets/manifest.json          path + size of every staged file
    src/compat/asset_manifest.h   the same table as constexpr C++

Binary payloads (PNG/OGG/MP3/WAV/...) are staged into assets/generated/, which
.gitignore already excludes. Only the two index files are ever committed.

JPEG images are re-encoded as PNG while staging (Pillow): the C++ runtime only
has a PNG decoder, so the staged payload must be PNG even for the Java .jpg
splashes. The Java relative path is kept so Assets.h and callers keep
addressing splashes/warrior.jpg; only the bytes change format.

Everything is deterministic: files are walked and emitted sorted by their
forward-slash relative path, with no timestamps and no absolute paths, so the
same input tree always produces byte-identical outputs (Pillow's PNG encoder
writes no time chunk).

Usage
    python tools/stage_assets.py                 # stage + regenerate indexes
    python tools/stage_assets.py --check         # verify, non-zero on drift
    python tools/stage_assets.py --src DIR --dst DIR --manifest M --header H

Exit codes: 0 ok, 1 drift (--check) or staging failure, 2 bad arguments.
"""

from __future__ import annotations

import argparse
import io
import json
import os
import shutil
import sys

# The Java original, read only. On this machine it lives here; override with
# --src (or move the tree and pass the new location).
DEFAULT_SRC = r"E:\整合\项目\spn\shattered-pixel-dungeon\core\src\main\assets"
DEFAULT_DST = os.path.join("assets", "generated")
DEFAULT_MANIFEST = os.path.join("assets", "manifest.json")
DEFAULT_HEADER = os.path.join("src", "compat", "asset_manifest.h")

# Junk that occasionally ends up in asset trees and must never be staged.
SKIP_NAMES = {".DS_Store", "Thumbs.db", "desktop.ini"}

# Image formats re-encoded as PNG at staging time. The Java .jpg path is kept
# (the manifest and callers address the original name); only the payload
# format changes, because the C++ runtime only decodes PNG.
CONVERT_TO_PNG = {".jpg", ".jpeg"}

# Sizes go into a std::int32_t, so refuse anything that would not fit.
MAX_SIZE = 0x7FFFFFFF

CHUNK = 1 << 16


# ---------------------------------------------------------------------------
# staging payloads (JPEG -> PNG)
# ---------------------------------------------------------------------------

def needs_png_conversion(rel):
    return os.path.splitext(rel)[1].lower() in CONVERT_TO_PNG


def convert_to_png(path):
    """Decode an image and return deterministic PNG bytes."""
    try:
        from PIL import Image
    except ImportError:
        raise SystemExit(
            "error: Pillow is required to stage JPEG assets as PNG "
            "(pip install Pillow)")
    with Image.open(path) as image:
        rgb = image.convert("RGB")
        buffer = io.BytesIO()
        rgb.save(buffer, format="PNG")
    return buffer.getvalue()


def staged_payload(src, rel, cache):
    """Bytes to stage for `rel`, or None to copy the source file verbatim.

    Converted payloads are memoised per run so collect/stage/check share one
    decode of each JPEG.
    """
    if not needs_png_conversion(rel):
        return None
    if rel not in cache:
        cache[rel] = convert_to_png(host_path(src, rel))
    return cache[rel]


# ---------------------------------------------------------------------------
# walking / manifest
# ---------------------------------------------------------------------------

def collect(src, cache=None):
    """Return [(relative_path, size)] sorted by forward-slash path.

    The path is the staged (Java) path; the size is the staged size, so a
    JPEG indexed here carries the size of its converted PNG payload.
    """
    if cache is None:
        cache = {}
    entries = []
    for root, dirs, names in os.walk(src):
        dirs.sort()
        for name in sorted(names):
            if name in SKIP_NAMES:
                continue
            full = os.path.join(root, name)
            if not os.path.isfile(full):
                continue
            rel = os.path.relpath(full, src).replace(os.sep, "/")
            if rel.startswith("../") or rel == "..":
                raise SystemExit("error: walked outside %s: %s" % (src, rel))
            payload = staged_payload(src, rel, cache)
            size = len(payload) if payload is not None \
                else os.path.getsize(full)
            if size > MAX_SIZE:
                raise SystemExit("error: %s is too large for int32 (%d bytes)"
                                 % (rel, size))
            entries.append((rel, size))
    entries.sort(key=lambda item: item[0])
    return entries


def build_manifest(entries):
    counts = {}
    for rel, _size in entries:
        top = rel.split("/", 1)[0]
        counts[top] = counts.get(top, 0) + 1
    return {
        "files": [{"path": rel, "size": size} for rel, size in entries],
        "counts": {key: counts[key] for key in sorted(counts)},
        "total_bytes": sum(size for _rel, size in entries),
    }


def render_manifest(manifest):
    return json.dumps(manifest, indent=2, ensure_ascii=False) + "\n"


def c_string_literal(text):
    out = text.replace("\\", "\\\\").replace('"', '\\"')
    return '"' + out + '"'


def render_header(entries):
    lines = [
        "// Generated by tools/stage_assets.py - do not edit by hand.",
        "// Index of the staged art/sound assets: path relative to the asset",
        "// root and size in bytes, sorted by path for deterministic lookup.",
        "#pragma once",
        "",
        "#include <cstdint>",
        "#include <cstring>",
        "",
        "namespace spd {",
        "namespace compat {",
        "",
        "struct AssetEntry {",
        "\tconst char* path;",
        "\tstd::int32_t size;",
        "};",
        "",
        "inline constexpr AssetEntry ASSET_MANIFEST[] = {",
    ]
    for rel, size in entries:
        lines.append("\t{ %s, %d }," % (c_string_literal(rel), size))
    lines.extend([
        "};",
        "",
        "inline constexpr int ASSET_MANIFEST_COUNT = %d;" % len(entries),
        "",
        "// Linear lookup by exact relative path; nullptr when absent.",
        "inline const AssetEntry* findAsset(const char* path) {",
        "\tif (!path) return nullptr;",
        "\tfor (int i = 0; i < ASSET_MANIFEST_COUNT; ++i) {",
        "\t\tif (std::strcmp(ASSET_MANIFEST[i].path, path) == 0) {",
        "\t\t\treturn &ASSET_MANIFEST[i];",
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


# ---------------------------------------------------------------------------
# io helpers
# ---------------------------------------------------------------------------

def write_if_changed(path, data):
    """Write bytes only when they differ; returns True when rewritten."""
    if os.path.exists(path):
        with open(path, "rb") as handle:
            if handle.read() == data:
                return False
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "wb") as handle:
        handle.write(data)
    return True


def same_contents(a, b):
    if os.path.getsize(a) != os.path.getsize(b):
        return False
    with open(a, "rb") as fa, open(b, "rb") as fb:
        while True:
            ca = fa.read(CHUNK)
            cb = fb.read(CHUNK)
            if ca != cb:
                return False
            if not ca:
                return True


def host_path(root, rel):
    return os.path.join(root, *rel.split("/"))


def stage(src, dst, entries, cache, quiet=False):
    copied = 0
    kept = 0
    for rel, size in entries:
        source = host_path(src, rel)
        target = host_path(dst, rel)
        parent = os.path.dirname(target)
        if parent:
            os.makedirs(parent, exist_ok=True)
        payload = staged_payload(src, rel, cache)
        if payload is not None:
            current = None
            if os.path.exists(target):
                with open(target, "rb") as handle:
                    current = handle.read()
            if current == payload:
                kept += 1
            else:
                with open(target, "wb") as handle:
                    handle.write(payload)
                copied += 1
        elif os.path.exists(target) and same_contents(source, target):
            kept += 1
        else:
            shutil.copyfile(source, target)
            copied += 1
        staged_size = os.path.getsize(target)
        if staged_size != size:
            raise SystemExit("error: staged size mismatch for %s (%d != %d)"
                             % (rel, staged_size, size))

    # Remove files that no longer exist in the source tree so the staging dir
    # and the manifest can never disagree.
    expected = {rel for rel, _size in entries}
    removed = 0
    for root, dirs, names in os.walk(dst):
        dirs.sort()
        for name in sorted(names):
            full = os.path.join(root, name)
            rel = os.path.relpath(full, dst).replace(os.sep, "/")
            if rel not in expected:
                os.remove(full)
                removed += 1

    if not quiet:
        print("staged %d file(s): %d copied, %d already current, %d removed"
              % (len(entries), copied, kept, removed))


def read_manifest(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return json.load(handle)
    except (OSError, ValueError) as exc:
        return {"__error__": str(exc)}


def check(src, dst, manifest_path, header_path, entries, cache):
    problems = []

    expected = build_manifest(entries)
    actual = read_manifest(manifest_path)
    if actual != expected:
        if "__error__" in actual:
            problems.append("manifest %s unreadable: %s"
                            % (manifest_path, actual["__error__"]))
        else:
            problems.append("manifest %s is out of date" % manifest_path)
            want = {item["path"]: item["size"] for item in expected["files"]}
            got = {item["path"]: item["size"]
                   for item in actual.get("files", [])
                   if isinstance(item, dict) and "path" in item}
            for rel in sorted(set(want) | set(got)):
                if rel not in got:
                    problems.append("  manifest missing %s" % rel)
                elif rel not in want:
                    problems.append("  manifest extra %s" % rel)
                elif want[rel] != got[rel]:
                    problems.append("  manifest size %s: %d != %d"
                                    % (rel, got[rel], want[rel]))
            if expected["counts"] != actual.get("counts"):
                problems.append("  manifest counts differ")
            if expected["total_bytes"] != actual.get("total_bytes"):
                problems.append("  manifest total_bytes %r != %d"
                                % (actual.get("total_bytes"),
                                   expected["total_bytes"]))

    expected_header = render_header(entries)
    try:
        with open(header_path, "r", encoding="utf-8", errors="replace") as handle:
            actual_header = handle.read()
    except OSError as exc:
        actual_header = ""
        problems.append("header %s unreadable: %s" % (header_path, exc))
    if actual_header != expected_header:
        problems.append("header %s is out of date" % header_path)

    for rel, size in entries:
        target = host_path(dst, rel)
        if not os.path.isfile(target):
            problems.append("  staged file missing: %s" % rel)
        elif os.path.getsize(target) != size:
            problems.append("  staged size %s: %d != %d"
                            % (rel, os.path.getsize(target), size))
        else:
            payload = staged_payload(src, rel, cache)
            if payload is not None:
                with open(target, "rb") as handle:
                    if handle.read() != payload:
                        problems.append(
                            "  staged content %s is not the converted PNG"
                            % rel)

    expected_paths = {rel for rel, _size in entries}
    if os.path.isdir(dst):
        for root, dirs, names in os.walk(dst):
            dirs.sort()
            for name in sorted(names):
                full = os.path.join(root, name)
                rel = os.path.relpath(full, dst).replace(os.sep, "/")
                if rel not in expected_paths:
                    problems.append("  staged file not in manifest: %s" % rel)
    else:
        problems.append("staging directory missing: %s" % dst)

    if problems:
        for line in problems:
            print("DRIFT: %s" % line, file=sys.stderr)
        print("asset check FAILED (%d problem(s))" % len(problems),
              file=sys.stderr)
        return 1
    print("asset check passed: %d file(s), %d byte(s) staged and indexed"
          % (len(entries), expected["total_bytes"]))
    return 0


# ---------------------------------------------------------------------------
# cli
# ---------------------------------------------------------------------------

def parse_args(argv):
    parser = argparse.ArgumentParser(
        description="Stage SPD art/sound assets and regenerate the manifest.")
    parser.add_argument("--src", default=DEFAULT_SRC,
                        help="Java asset tree (read only)")
    parser.add_argument("--dst", default=DEFAULT_DST,
                        help="staging dir for the binary assets (git-ignored)")
    parser.add_argument("--manifest", default=DEFAULT_MANIFEST,
                        help="checked-in JSON index")
    parser.add_argument("--header", default=DEFAULT_HEADER,
                        help="checked-in generated C++ index")
    parser.add_argument("--check", action="store_true",
                        help="verify only; non-zero exit on drift")
    parser.add_argument("--quiet", action="store_true",
                        help="no progress output")
    parser.add_argument("--verbose", action="store_true",
                        help="print per-file detail")
    return parser.parse_args(argv)


def main(argv):
    args = parse_args(argv)

    src = os.path.abspath(args.src)
    dst = os.path.abspath(args.dst)
    manifest_path = os.path.abspath(args.manifest)
    header_path = os.path.abspath(args.header)

    if not os.path.isdir(src):
        print("error: asset source directory not found: %s" % src,
              file=sys.stderr)
        return 2

    payload_cache = {}
    entries = collect(src, payload_cache)
    if not entries:
        print("error: no asset files found under %s" % src, file=sys.stderr)
        return 2

    if args.check:
        return check(src, dst, manifest_path, header_path, entries,
                     payload_cache)

    stage(src, dst, entries, payload_cache, quiet=args.quiet)

    manifest = build_manifest(entries)
    wrote_manifest = write_if_changed(manifest_path,
                                      render_manifest(manifest).encode("utf-8"))
    wrote_header = write_if_changed(header_path,
                                    render_header(entries).encode("utf-8"))

    if not args.quiet:
        print("%s %s (%d file(s), %d byte(s))"
              % ("wrote" if wrote_manifest else "unchanged", manifest_path,
                 len(entries), manifest["total_bytes"]))
        print("%s %s" % ("wrote" if wrote_header else "unchanged", header_path))
        if args.verbose:
            for rel, size in entries:
                print("  %10d  %s" % (size, rel))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
