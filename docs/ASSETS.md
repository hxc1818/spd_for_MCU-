# Asset pipeline

Binary asset payloads are generated and never committed; the indexes are.
`tools/README.md` describes the individual steps and the ground rules.

## RGB565 pre-bake for the RP2350 (`tools/bake_rgb565.py`)

The desktop build decodes PNG at runtime (`src/hal/asset_io.h`). The RP2350
cannot afford a PNG decoder plus a full ARGB32 image, so the staged art is
pre-baked into the panel's native format and streamed as one flat blob.

```bash
python tools/stage_assets.py     # stage the Java tree into assets/generated
python tools/bake_rgb565.py      # bake the blob + the committed indexes
python tools/bake_rgb565.py --check   # CI: fail on drift
```

### Inputs

Every `.png`, `.jpg` and `.jpeg` under `--src` (default `assets/generated`),
walked sorted, addressed by forward-slash path relative to `--src`. Staged
`.jpg` files are PNG payloads (with Pillow they may also be real JPEGs);
anything else is ignored. `--only GLOB` / `--exclude GLOB` filter that relative
path with `fnmatch` (case-sensitive, `/` is the separator on every host).

### Pixel conversion

RGB565 is `0bRRRRRGGGGGGBBBBB` in a `uint16_t` (`src/hal/hal.h`), written
**little-endian** (low byte first), matching the RP2350 and
`SDL_PIXELFORMAT_RGB565` on a little-endian host:

```
r5 = (r * 31 + 127) // 255
g6 = (g * 63 + 127) // 255
b5 = (b * 31 + 127) // 255
value = (r5 << 11) | (g6 << 5) | b5
```

The `+ 127` is round-to-nearest, not truncation: `5/255 * 31 = 0.61` becomes 1,
and 128 becomes 16 (not 15). The 5/6/5 bit split is lossy by nature; that is
the panel format, not an extra approximation.

### Alpha mask

RGB565 has no alpha, so an image that is not fully opaque also gets a 1-bit
mask plane:

* bit = 1 when `a >= --alpha-threshold` (default 128), else 0;
* MSB-first over the row-major pixel order: bit 7 of byte 0 is pixel 0, and
  there is **no per-row padding**, so the mask is `(w*h + 7) // 8` bytes;
* an image whose every pixel is fully opaque (`a == 255`) gets **no mask**
  (`mask_offset = -1`, `mask_bytes = 0`); otherwise the full mask is emitted.

A fully transparent pixel keeps its converted RGB565 value; the mask decides
whether it is drawn. There is no compositing during the bake.

### Blob layout

Images sorted by path. Each record is the RGB565 bytes followed by the
optional mask bytes, then zero padding to a 4-byte boundary **before the next
record** (the last record is not padded). All offsets in the manifest are byte
offsets into this one blob:

```
offset 0    image A: 2*w*h bytes RGB565 [+ mask] [pad to 4]
offset 4k   image B: ...
```

### Manifest (`assets/rgb565_manifest.json`)

Committed, deterministic JSON (`indent=2`, sorted paths, no timestamps):

```json
{
  "format": "rgb565-le+1bpp-mask",
  "alpha_threshold": 128,
  "images": [
    {
      "path": "sprites/foo.png",
      "width": 16,
      "height": 16,
      "rgb_offset": 0,
      "rgb_bytes": 512,
      "mask_offset": 512,
      "mask_bytes": 32
    }
  ],
  "counts": { "images": 1, "with_alpha": 1 },
  "top_level_bytes": {
    "sprites": { "images": 1, "rgb_bytes": 512, "mask_bytes": 32 }
  },
  "blob_bytes": 544
}
```

`top_level_bytes` groups the same totals per top-level directory (`(root)`
for files directly under `--src`).

### Header (`src/compat/rgb565_manifest.h`)

The same index as `constexpr` C++, in the style of `asset_manifest.h`:

```cpp
struct BakedImageEntry {
	const char* path;
	std::int16_t width;
	std::int16_t height;
	std::int32_t rgbOffset;
	std::int32_t maskOffset;
	std::int32_t maskBytes;
};

inline constexpr BakedImageEntry BAKED_IMAGE_MANIFEST[];
inline constexpr int BAKED_IMAGE_COUNT;
inline constexpr std::int32_t BAKED_IMAGE_BLOB_BYTES;
inline const BakedImageEntry* findBakedImage(const char* path);
```

`findBakedImage` is a nullptr-safe linear `strcmp` lookup by exact relative
path. The blob itself is `assets/rgb565/assets.rgb565.bin`, which is
git-ignored like the rest of the binary payloads; only the manifest and the
header are committed.

### Size and flash budget (measured 2026-12-17)

Reproduce with `python tools/stage_assets.py` then `python tools/bake_rgb565.py`
and read `assets/rgb565_manifest.json` / `assets/rgb565/assets.rgb565.bin`:

| Quantity | Bytes | Note |
| --- | --- | --- |
| Source images | 152 | 9,855,712 pixels |
| RGB565 planes | 19,711,424 | 2 B/px |
| 1-bit alpha masks | 735,780 | 132 images are not fully opaque |
| Record padding | 4 | 4-byte alignment between records |
| **Blob** | **20,447,208 (19.50 MiB)** | no header, raw records |
| ARGB32 equivalent | 39,422,848 (37.60 MiB) | what the runtime holds decoded |

The blob is 51.9% of the decoded ARGB32 it replaces and needs no inflate, but
19.50 MiB does **not** fit a 16 MB QSPI flash image next to the firmware and
littlefs. Per top-level directory: `splashes` 14,604,672 B (15 title/hero
splashes are 71% of everything), `environment` 2,013,952, `sprites` 1,912,128,
`interfaces` 1,451,842, `effects` 446,080, `fonts` 17,408, `gdx` 1,122. Baking
without splashes (`--exclude "splashes/*"`) leaves about 5,842,536 B, which
fits; the full set only works streamed from SD card or PSRAM at runtime.

### CLI

```
python tools/bake_rgb565.py [--src DIR] [--out FILE] [--manifest FILE]
                           [--header FILE] [--alpha-threshold N]
                           [--only GLOB]... [--exclude GLOB]...
                           [--check] [--quiet]
```

Defaults: `--src assets/generated`,
`--out assets/rgb565/assets.rgb565.bin`,
`--manifest assets/rgb565_manifest.json`,
`--header src/compat/rgb565_manifest.h`, `--alpha-threshold 128`.

Exit codes: 0 ok; 1 drift (`--check`) or a bake failure; 2 bad
arguments or a missing `--src`. `--check` verifies the blob, the manifest and
the header, printing `DRIFT: ...` lines on stderr. `--quiet` suppresses
progress output, never errors.

### Byte report and determinism

A bake prints the input image bytes, the RGB565 bytes, the mask bytes, the
blob bytes and the blob/input ratio, plus one line per top-level directory
(the ground rule in `tools/README.md`: a bake step must say what it saved).

The output is a pure function of the selected input tree: sorted walk, sorted
filters, no timestamps and no absolute paths, so it is byte-identical across
runs, file order and `PYTHONHASHSEED`. Re-running an unchanged tree writes
nothing (`unchanged`).

### Tests

`python tools/test_bake_rgb565.py` covers the conversion values and byte
order, threshold and MSB-first mask packing (including a 3x3 image and the
no-mask opaque case), record alignment and manifest offsets, filtering,
idempotence, `--check` drift on a mutated PNG / tampered manifest / tampered
header / deleted blob, exit 2 for a missing source, the textual header and
manifest invariants, and `PYTHONHASHSEED` determinism. Its fixtures are real
RGBA PNGs built locally with `zlib` + `struct`, so neither Pillow nor the Java
tree is needed.

## Per-file RGB565 bake (`tools/bake_textures.py`) - alternative, not shipped

A second, independent RGB565 bake: instead of one flat blob it wrote one
payload per source image plus a JSON index. Same motivation (the RP2350 cannot
afford a PNG decoder plus an ARGB32 image), different trade-off: per-file
payloads can be streamed individually, while a flat blob needs its own offset
table.

> **Status (2026-12-17):** removed from the tree. `bake_rgb565.py` is the
> shipping bake (decision below); this section is the comparison record.

### Which bake ships (PICO-21 decision)

**`bake_rgb565.py` ships**; the per-file bake is removed. Measured on the
staged tree on 2026-12-17 (152 images, 9,855,712 px) by running the surviving
`__pycache__` bytecode of the removed per-file tool over `assets/generated`
and comparing with `assets/rgb565_manifest.json`:

| `--alpha` | Output bytes | Payloads | Keeps | Loses |
| --- | --- | --- | --- | --- |
| `mask` (default) | 20,447,208 (19.50 MiB) | 152 | 1-bit coverage | 8-bit partial alpha -> 1 bit |
| `key` | 19,711,424 (18.80 MiB) | 152 | Opaque colours | Partial alpha *and* the key colour |
| `refuse` | 7,938,944 (7.57 MiB) | 20 | Everything | 132 of 152 images skipped |

The decisive points, in order:

1. **Byte tie.** With the mask strategy both tools produce exactly
   20,447,208 bytes: 19,711,424 RGB565 + 735,780 mask + 4 record padding for
   `bake_rgb565`, versus the same planes + 735,784 row-strided mask bytes
   (4 more) and no record padding for the per-file tool. On a tie, the
   simpler loader wins.
2. **Committed index.** `bake_rgb565`'s index is committed and reviewable
   (`assets/rgb565_manifest.json` plus the generated
   `src/compat/rgb565_manifest.h`), so a clean checkout resolves every
   texture offset with a `strcmp` lookup - no JSON parse, no directory walk,
   no decoder at boot. The per-file index (`assets/generated/textures.json`,
   36,305 B for mask) was git-ignored with the rest of the staged tree.
3. **Mask addressing.** The `bake_rgb565` mask has no per-row padding - one
   contiguous plane - while the per-file mask is row-strided, which the
   loader must address knowing the width.
4. **One artifact.** Both bakes are ~19.5 MiB and neither fits the 16 MB QSPI
   flash next to firmware and littlefs, so both must stream from SD/PSRAM
   anyway; one blob plus an offset table is the simpler thing to place and
   verify.

The per-file tool used the renderer's exact truncation
`((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)` while `bake_rgb565` rounds to
nearest: rounding is closer to the source colour, truncation is exactly what
the runtime would have shown. 5/6/5 is lossy either way (max error 7 for
red/blue, 3 for green), so this did not outweigh the points above.

Pixel classes over the 152 images: 5,380,957 opaque, 4,260,821 fully
transparent and 213,934 partial (2.2%). The decoded ARGB the runtime would
hold is 39,422,848 bytes, so the masked bake is 51.9% of it and needs no
inflate; 43.2% of pixels are fully transparent, so a packer could shrink it
further later.

## Provenance and licences

| Asset | Origin | Licence |
| --- | --- | --- |
| Game art, sound, messages, `fonts/pixel_font.png`, `fonts/pixel_font.ttf` | Shattered Pixel Dungeon 4.0.3 (Evan Debenham) | GPLv3+ |
| `gdx/` runtime assets | libGDX defaults, as shipped with SPD | Distributed with SPD (GPLv3+) |
| `stb_vorbis` v1.22 (`third_party/stb_vorbis`) | nothings/stb | Public domain / MIT (dual) |
| `dr_mp3` v0.7.3 (`third_party/dr_mp3`) | mackron/dr_libs | Public domain / MIT-0 (dual) |
| `miniz` (`third_party/miniz`) | richgel999/miniz | MIT |
| SDL2 (build/link dependency, not vendored) | libsdl-org | zlib |

No third-party font is vendored: the only fonts are the two from the Java
tree, covered by the SPD licence. Do not vendor a font whose licence is
unstated.
