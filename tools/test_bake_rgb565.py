#!/usr/bin/env python3
"""Unit tests for tools/bake_rgb565.py.

What is covered
    * Pixel conversion: exact RGB565 for known colours, rounding (not
      truncation) for mid values, and little-endian byte order.
    * Alpha: the threshold boundary, MSB-first mask packing with no per-row
      padding (3x3, a non-multiple of 8), and no mask at all for a fully
      opaque image.
    * Blob layout: 4-byte record alignment, zero padding, offsets and byte
      counts matching the manifest, no trailing padding.
    * --only/--exclude filtering, idempotent re-runs, --check passing after a
      bake and failing on a mutated PNG, a tampered manifest, a tampered
      header and a deleted blob, and exit 2 for a missing --src.
    * Header/manifest textual invariants and PYTHONHASHSEED determinism.

Fixtures are real 8-bit RGBA PNGs built locally with zlib+struct, so the test
needs neither Pillow nor the Java asset tree. Plain checks, nonzero exit.
"""
from __future__ import annotations

import json
import os
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / 'tools'
BAKE = TOOLS / 'bake_rgb565.py'

sys.path.insert(0, str(TOOLS))
import bake_rgb565  # noqa: E402  (needs tools/ on sys.path)

failures = 0
checks = 0


def check(ok: bool, what: str) -> None:
    global failures, checks
    checks += 1
    if not ok:
        print(f'FAIL: {what}')
        failures += 1


def check_eq(got, want, what: str) -> None:
    check(got == want, f'{what} (got {got!r}, want {want!r})')


# ---------------------------------------------------------------------------
# fixture builders
# ---------------------------------------------------------------------------

PNG_SIG = b'\x89PNG\r\n\x1a\n'


def png_bytes(rows) -> bytes:
    """A real 8-bit RGBA PNG from rows of (r,g,b,a) tuples."""
    height = len(rows)
    width = len(rows[0])
    raw = bytearray()
    for row in rows:
        assert len(row) == width, 'ragged fixture rows'
        raw.append(0)                      # filter: none
        for r, g, b, a in row:
            raw.extend((r, g, b, a))

    def chunk(tag: bytes, body: bytes) -> bytes:
        return (struct.pack('>I', len(body)) + tag + body
                + struct.pack('>I', zlib.crc32(tag + body) & 0xFFFFFFFF))

    return (PNG_SIG
            + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6,
                                        0, 0, 0))
            + chunk(b'IDAT', zlib.compress(bytes(raw), 9))
            + chunk(b'IEND', b''))


def solid(width, height, pixel):
    return [[pixel] * width for _ in range(height)]


# 3x3 alpha pattern: one bit per pixel, row-major.
ALPHA_3X3 = [255, 0, 255,
             0, 255, 0,
             255, 0, 255]


def make_tree(base: Path) -> Path:
    (base / 'sprites').mkdir(parents=True, exist_ok=True)
    (base / 'ui').mkdir(exist_ok=True)
    (base / 'effects').mkdir(exist_ok=True)

    # 2x1 opaque: 4 RGB bytes, no mask -> exactly one aligned record.
    (base / 'sprites' / 'red.png').write_bytes(png_bytes(
        [[(255, 0, 0, 255), (0, 255, 0, 255)]]))

    # 3x3 with a translucent checker: 18 RGB + 2 mask = 20 bytes.
    rows = []
    for y in range(3):
        rows.append([(10 * x, 10 * y, 100, ALPHA_3X3[y * 3 + x])
                     for x in range(3)])
    (base / 'sprites' / 'alpha3x3.png').write_bytes(png_bytes(rows))

    # Fully opaque 5x2: no mask.
    (base / 'ui' / 'checker.png').write_bytes(png_bytes(
        solid(5, 2, (1, 2, 3, 255))))

    # 1x1 fully transparent: 2 RGB + 1 mask = 3 bytes -> one pad byte.
    (base / 'ui' / 'odd.png').write_bytes(png_bytes([[(9, 9, 9, 0)]]))

    # 1x1 translucent in effects.
    (base / 'effects' / 'grid.png').write_bytes(png_bytes(
        [[(7, 8, 9, 100)]]))

    # A .jpg name carrying a PNG payload (exactly what staging produces).
    (base / 'splash.jpg').write_bytes(png_bytes([[(255, 255, 255, 255)]]))

    # Not an image: must be ignored.
    (base / 'notes.txt').write_text('ignore me', encoding='utf-8')
    return base


def image_paths(base: Path):
    out = []
    for path in base.rglob('*'):
        if path.is_file() and path.suffix.lower() in ('.png', '.jpg', '.jpeg'):
            out.append(path.relative_to(base).as_posix())
    return sorted(out)


def run_cli(src: Path, out: Path, manifest: Path, header: Path, *extra: str,
            seed: str | None = None) -> subprocess.CompletedProcess:
    env = dict(os.environ)
    if seed is not None:
        env['PYTHONHASHSEED'] = seed
    return subprocess.run(
        [sys.executable, str(BAKE), '--src', str(src), '--out', str(out),
         '--manifest', str(manifest), '--header', str(header), *extra],
        capture_output=True, text=True, env=env, cwd=str(ROOT))


# ---------------------------------------------------------------------------
# tests
# ---------------------------------------------------------------------------

def test_pixel_conversion() -> None:
    rgb565 = bake_rgb565.rgb565
    check_eq(rgb565(0, 0, 0), 0x0000, 'black is 0x0000')
    check_eq(rgb565(255, 255, 255), 0xFFFF, 'white is 0xFFFF')
    check_eq(rgb565(255, 0, 0), 0xF800, 'pure red is 0xF800')
    check_eq(rgb565(0, 255, 0), 0x07E0, 'pure green is 0x07E0')
    check_eq(rgb565(0, 0, 255), 0x001F, 'pure blue is 0x001F')
    # 128/255 * 31 = 15.56 -> 16, * 63 = 31.62 -> 32: proves rounding up.
    check_eq(rgb565(128, 128, 128), 0x8410, 'mid grey rounds to nearest')
    # 5/255 * 31 = 0.608 -> 1: truncation would give 0.
    check_eq(rgb565(5, 5, 5), 0x0821, 'small value rounds up, not truncates')

    rgb, mask = bake_rgb565.encode_pixels(
        2, 1, [(255, 0, 0, 255), (0, 255, 0, 255)], 128)
    check_eq(rgb, b'\x00\xf8\xe0\x07', 'RGB565 is little-endian (low byte first)')
    check(mask is None, 'fully opaque image gets no mask')


def test_mask_packing() -> None:
    pixels = [(0, 0, 0, alpha) for alpha in ALPHA_3X3]
    rgb, mask = bake_rgb565.encode_pixels(3, 3, pixels, 128)
    check_eq(len(rgb), 3 * 3 * 2, '3x3 rgb byte count')
    # Row-major bits 101 010 101 -> 10101010 1_______ (MSB-first).
    check_eq(mask, b'\xaa\x80', 'MSB-first mask, no per-row padding, 3x3')
    check_eq(len(mask), (3 * 3 + 7) // 8, 'mask bytes = ceil(w*h/8)')

    _rgb, mask = bake_rgb565.encode_pixels(
        2, 1, [(1, 1, 1, 128), (1, 1, 1, 127)], 128)
    check_eq(mask, b'\x80', 'bit set at a == threshold, clear below')

    _rgb, mask = bake_rgb565.encode_pixels(
        2, 1, [(1, 1, 1, 200), (1, 1, 1, 100)], 255)
    check_eq(mask, b'\x00', 'custom threshold decides the bits')

    _rgb, mask = bake_rgb565.encode_pixels(1, 1, [(1, 2, 3, 255)], 0)
    check(mask is None, 'all-opaque never gets a mask, even at threshold 0')


def test_blob_layout(tmp: Path) -> None:
    base = make_tree(tmp / 'layout')
    result = bake_rgb565.bake(str(base), 128)
    manifest = result['manifest']
    blob = result['blob']
    images = manifest['images']

    check_eq([image['path'] for image in images], image_paths(base),
             'manifest lists every image, sorted')
    check_eq(manifest['blob_bytes'], len(blob), 'manifest blob_bytes == blob')

    for index, image in enumerate(images):
        rel = image['path']
        check_eq(image['rgb_offset'] % 4, 0, f'record start aligned: {rel}')
        check_eq(image['rgb_bytes'],
                 image['width'] * image['height'] * 2,
                 f'rgb bytes = w*h*2: {rel}')

        width, height, pixels = bake_rgb565.bake_common.load_png(
            str(base / rel))
        rgb, mask = bake_rgb565.encode_pixels(width, height, pixels, 128)
        start = image['rgb_offset']
        check_eq(blob[start:start + image['rgb_bytes']], rgb,
                 f'rgb slice matches direct encode: {rel}')

        end = start + image['rgb_bytes']
        if mask is None:
            check_eq(image['mask_offset'], -1, f'no mask offset: {rel}')
            check_eq(image['mask_bytes'], 0, f'no mask bytes: {rel}')
        else:
            check_eq(image['mask_offset'], end,
                     f'mask follows rgb: {rel}')
            check_eq(image['mask_bytes'], len(mask),
                     f'mask byte count: {rel}')
            check_eq(blob[end:end + len(mask)], mask,
                     f'mask slice matches direct encode: {rel}')
            end += len(mask)

        if index + 1 < len(images):
            nxt = images[index + 1]['rgb_offset']
            padding = blob[end:nxt]
            check_eq(nxt % 4, 0, f'next record aligned: {rel}')
            check_eq(len(padding), nxt - end, f'padding length: {rel}')
            check(all(byte == 0 for byte in padding),
                  f'padding is zero bytes: {rel}')
            check(nxt - end < 4, f'padding is the minimum: {rel}')
        else:
            check_eq(end, manifest['blob_bytes'],
                     'last record is not padded')

    # A fully opaque image must really have no mask in the output.
    checker = next(i for i in images if i['path'] == 'ui/checker.png')
    check_eq(checker['mask_offset'], -1, 'opaque fixture has no mask')


def test_filters(tmp: Path) -> None:
    base = make_tree(tmp / 'filters')
    out = tmp / 'filters-out.bin'
    manifest = tmp / 'filters-manifest.json'
    header = tmp / 'filters-header.h'

    r = run_cli(base, out, manifest, header, '--only', 'sprites/*', '--quiet')
    check_eq(r.returncode, 0, f'--only run succeeds\n{r.stderr}')
    paths = [i['path'] for i in json.loads(manifest.read_text())['images']]
    check(paths and all(p.startswith('sprites/') for p in paths),
          '--only keeps just the matching subtree')
    check('splash.jpg' not in paths, '--only drops the rest')

    r = run_cli(base, out, manifest, header, '--exclude', '*.jpg', '--quiet')
    check_eq(r.returncode, 0, f'--exclude run succeeds\n{r.stderr}')
    paths = [i['path'] for i in json.loads(manifest.read_text())['images']]
    check('splash.jpg' not in paths, '--exclude drops the jpg')
    check('sprites/red.png' in paths, '--exclude keeps the other images')

    r = run_cli(base, out, manifest, header, '--only', 'sprites/*',
                '--exclude', '*alpha*', '--quiet')
    check_eq(r.returncode, 0, f'--only + --exclude run succeeds\n{r.stderr}')
    paths = [i['path'] for i in json.loads(manifest.read_text())['images']]
    check_eq(paths, ['sprites/red.png'], '--only and --exclude combine')


def test_idempotent(tmp: Path) -> None:
    base = make_tree(tmp / 'idempotent')
    out = tmp / 'idem.bin'
    manifest = tmp / 'idem.json'
    header = tmp / 'idem.h'

    first = run_cli(base, out, manifest, header)
    check_eq(first.returncode, 0, f'first bake succeeds\n{first.stderr}')
    check('wrote' in first.stdout, 'first bake writes')
    before = (out.read_bytes(), manifest.read_bytes(), header.read_bytes())

    second = run_cli(base, out, manifest, header)
    check_eq(second.returncode, 0, f'second bake succeeds\n{second.stderr}')
    check('unchanged' in second.stdout, 'second bake reports unchanged')
    after = (out.read_bytes(), manifest.read_bytes(), header.read_bytes())
    check_eq(after, before, 're-running the bake is byte-identical')


def bake_fixture(tmp: Path, name: str):
    base = make_tree(tmp / name)
    out = tmp / f'{name}.bin'
    manifest = tmp / f'{name}.json'
    header = tmp / f'{name}.h'
    r = run_cli(base, out, manifest, header, '--quiet')
    assert r.returncode == 0, r.stderr
    return base, out, manifest, header


def test_check(tmp: Path) -> None:
    base, out, manifest, header = bake_fixture(tmp, 'check-ok')
    r = run_cli(base, out, manifest, header, '--check', '--quiet')
    check_eq(r.returncode, 0, f'--check passes after a bake\n{r.stderr}')

    # Mutated PNG: the blob no longer matches the tree.
    base, out, manifest, header = bake_fixture(tmp, 'check-png')
    (base / 'sprites' / 'red.png').write_bytes(png_bytes(
        [[(0, 0, 255, 255), (0, 255, 0, 255)]]))
    r = run_cli(base, out, manifest, header, '--check', '--quiet')
    check_eq(r.returncode, 1, 'mutated PNG fails --check')
    check('DRIFT:' in r.stderr, 'mutated PNG reports DRIFT')

    # Tampered manifest.
    base, out, manifest, header = bake_fixture(tmp, 'check-manifest')
    manifest.write_text(manifest.read_text() + '\n', encoding='utf-8')
    r = run_cli(base, out, manifest, header, '--check', '--quiet')
    check_eq(r.returncode, 1, 'tampered manifest fails --check')
    check('DRIFT:' in r.stderr and 'manifest' in r.stderr,
          'tampered manifest reports DRIFT')

    # Tampered header.
    base, out, manifest, header = bake_fixture(tmp, 'check-header')
    header.write_text(header.read_text() + '// drift\n', encoding='utf-8')
    r = run_cli(base, out, manifest, header, '--check', '--quiet')
    check_eq(r.returncode, 1, 'tampered header fails --check')
    check('DRIFT:' in r.stderr and 'header' in r.stderr,
          'tampered header reports DRIFT')

    # Deleted blob.
    base, out, manifest, header = bake_fixture(tmp, 'check-blob')
    out.unlink()
    r = run_cli(base, out, manifest, header, '--check', '--quiet')
    check_eq(r.returncode, 1, 'deleted blob fails --check')
    check('DRIFT:' in r.stderr and 'missing' in r.stderr,
          'deleted blob reports DRIFT')


def test_missing_src(tmp: Path) -> None:
    r = run_cli(tmp / 'does-not-exist', tmp / 'x.bin', tmp / 'x.json',
                tmp / 'x.h', '--quiet')
    check_eq(r.returncode, 2, 'missing --src is exit 2')
    check('not found' in r.stderr, 'missing --src explains itself')


def test_text_invariants(tmp: Path) -> None:
    base, out, manifest, header = bake_fixture(tmp, 'text')
    data = json.loads(manifest.read_text(encoding='utf-8'))
    paths = [image['path'] for image in data['images']]
    check_eq(paths, sorted(paths), 'manifest paths are sorted')
    check_eq(len(paths), len(set(paths)), 'manifest paths are unique')
    check_eq(data['format'], 'rgb565-le+1bpp-mask', 'manifest format string')
    check_eq(data['alpha_threshold'], 128, 'manifest records the threshold')
    check_eq(data['counts']['images'], len(paths), 'manifest image count')
    check_eq(data['counts']['with_alpha'],
             sum(1 for i in data['images'] if i['mask_offset'] >= 0),
             'manifest with_alpha count')
    check_eq(data['blob_bytes'], out.stat().st_size,
             'manifest blob size matches the file')
    check_eq(sorted(data['top_level_bytes']),
             ['(root)', 'effects', 'sprites', 'ui'],
             'top_level_bytes covers each top-level dir (root files too)')

    text = header.read_text(encoding='utf-8')
    lines = text.splitlines()
    check_eq(lines[0],
             '// Generated by tools/bake_rgb565.py - do not edit by hand.',
             'header begins with the generated banner')
    check('struct BakedImageEntry {' in text, 'header declares the entry')
    check('\tconst char* path;' in text, 'header emits tab-indented fields')
    check(f'inline constexpr int BAKED_IMAGE_COUNT = {len(paths)};' in text,
          'header count constant')
    check('inline constexpr std::int32_t BAKED_IMAGE_BLOB_BYTES = '
          f'{data["blob_bytes"]};' in text, 'header blob size constant')
    check('inline const BakedImageEntry* findBakedImage(const char* path)'
          in text, 'header has findBakedImage')
    check('\tif (!path) return nullptr;' in text,
          'findBakedImage is nullptr-safe')
    check('\t{ "sprites/red.png", 2, 1,' in text,
          'header entry for a known image')
    check('#pragma once' in text, 'header is guarded')
    check('#include <cstring>' in text, 'header includes cstring')


def test_determinism(tmp: Path) -> None:
    base = make_tree(tmp / 'determinism')
    out1, man1, hdr1 = tmp / 'det1.bin', tmp / 'det1.json', tmp / 'det1.h'
    out2, man2, hdr2 = tmp / 'det2.bin', tmp / 'det2.json', tmp / 'det2.h'

    r = run_cli(base, out1, man1, hdr1, '--quiet', seed='1')
    check_eq(r.returncode, 0, f'first determinism run\n{r.stderr}')
    r = run_cli(base, out2, man2, hdr2, '--quiet', seed='987654')
    check_eq(r.returncode, 0, f'second determinism run\n{r.stderr}')

    check_eq(out2.read_bytes(), out1.read_bytes(),
             'blob is identical across PYTHONHASHSEED')
    check_eq(man2.read_bytes(), man1.read_bytes(),
             'manifest is identical across PYTHONHASHSEED')
    check_eq(hdr2.read_bytes(), hdr1.read_bytes(),
             'header is identical across PYTHONHASHSEED')


def main() -> int:
    with tempfile.TemporaryDirectory(prefix='bake_rgb565_test_') as td:
        tmp = Path(td)
        test_pixel_conversion()
        test_mask_packing()
        test_blob_layout(tmp)
        test_filters(tmp)
        test_idempotent(tmp)
        test_check(tmp)
        test_missing_src(tmp)
        test_text_invariants(tmp)
        test_determinism(tmp)
    if failures:
        print(f'\ntest_bake_rgb565: {failures} of {checks} checks FAILED')
        return 1
    print(f'test_bake_rgb565: all {checks} checks passed')
    return 0


if __name__ == '__main__':
    sys.exit(main())
