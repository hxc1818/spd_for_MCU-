# tools/ — asset bake pipeline

Python 3.11, standard library preferred. Output lands in `assets/`, which is
**generated and not committed** (see `.gitignore`); the tools and `docs/ASSETS.md`
are what we version.

| Script | Purpose |
| --- | --- |
| `bake_textures.py` | PNGs → RGB565 atlas + index keyed by the Java asset path |
| `bake_font.py` | 3×5 Latin bitmap font + 12px CJK subset from the message files |
| `bake_text.py` | `.properties` (en, zh) → blob + sorted key→offset index |
| `gen_class_registry.py` | Scans the Java sources for `Bundlable` implementors and emits a C++ class table |

Each step is standalone and idempotent: running it twice produces byte-identical
output. `bake_all.py` runs the lot in order.

## Running

```bash
python tools/bake_textures.py --src ../shattered-pixel-dungeon/core/src/main/assets --out assets
python tools/bake_font.py     --src ../shattered-pixel-dungeon/core/src/main/assets --out assets
python tools/bake_text.py     --src ../shattered-pixel-dungeon/core/src/main/assets --out assets
```

## Ground rules

* **The Java tree is read only.** Never write, move or delete anything under
  `../shattered-pixel-dungeon`.
* **Report bytes.** Every script prints input and output size and a ratio. A bake
  step that does not say what it saved is a bake step nobody will trust on a
  device with 8 MB of flash.
* **Lossless where it matters.** Opaque pixel values must survive the bake
  unchanged; only alpha may be reduced (and the strategy has to be justified with
  measured byte counts in `docs/ASSETS.md`).
* **Third-party fonts need a recorded licence.** Do not vendor a font whose
  licence is unstated. `docs/ASSETS.md` carries the provenance table.

## Not wired into the build yet

`gen_class_registry.py` is written but its output is not consumed by CMake. The
class table is declared by one worker and generated here; wiring happens once
both halves exist.
