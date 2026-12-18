# tools/ — asset bake pipeline

Python 3.11, standard library preferred. Binary payloads land in `assets/`
(`assets/generated/`, `assets/audio/`), which is **generated and not committed**
(see `.gitignore`); the index files (`assets/manifest.json`,
`src/compat/asset_manifest.h`), the baked message tables, the tools and
`docs/ASSETS.md` are what we version.

| Script | Purpose |
| --- | --- |
| `stage_assets.py` | Stages the Java art/sound tree (JPEG splashes re-encoded as PNG) and writes the committed `assets/manifest.json` + `src/compat/asset_manifest.h` index; `--check` verifies freshness |
| `convert_audio.py` | OGG music + MP3 SFX → mono 16-bit 22050 Hz WAV (ffmpeg) in the gitignored `assets/audio/`, plus the id→file `manifest.json`; `--check`, `--list`, `--force` |
| `bake_messages.py` | Messages' nine `.properties` bundles -> committed C++ tables; `--check` verifies freshness |
| `bake_rgb565.py` | Pre-bakes the staged art to the RP2350's RGB565 + 1-bit alpha mask blob with the committed manifest/header index; `--check` verifies freshness. See `docs/ASSETS.md`. |
| `bake_common.py` | Shared bake helpers (repo/Java paths, PNG decode via Pillow or a pure-Python fallback) - imported by the bake tools, not run directly |
| `gen_class_registry.py` | Java tree → the committed Bundlable class table; `--check` verifies it is fresh. See "The class registry pipeline" below. |
| `gen_items.py` | Java item sources → the committed mechanical C++ for an item family (fields, stat formulas, identity seams, registration); `--check` verifies freshness. See "The item converter" below. |
| `gen_rooms.py` | Java room sources → the committed mechanical C++ for a room family (size clamps, size-category weights, flags, Painter-only paint bodies, registration) plus a committed skip report; `--check` verifies all three. See "The room converter" below. |

Build checks (not bake steps — these run in CI, see below):

| Script | Purpose |
| --- | --- |
| `check_presets.py` | Validates `CMakePresets.json` against the CMake schema per section. Must run before anything invokes `cmake --preset`. |
| `check_cmake.py` | CMake tree invariants: paren balance, preset schema (delegates to `check_presets.py`), load-bearing include ordering, float guard present *and called*, skeleton invariants. |
| `check_flags.py` | **Semantic** determinism check: tokenises the real compile commands and rejects any that receive a non-deterministic float flag. Tokenised with `shlex`, not regex, so `-DMSG="never use -Ofast"` is not a false positive. |
| `check_includes.py` | Enforces "include relative to `src/`, never `../`" across `src/` and `tests/`. |
| `check_shadowing.py` | Rejects a parameter whose name equals its method name and is called unqualified — the Java→C++ bug where `GameMath.speed(...)` becomes `speed(speed, ...)`. |
| `check_alias_collision.py` | Rejects a member function whose name collides with a type alias in its class (e.g. an `iterator` alias plus a Java-style `iterator()` method). |
| `check_no_rtti.py` | Forbids `typeid`, `dynamic_cast`, `throw` and `try`/`catch` in a build that compiles with `-fno-rtti -fno-exceptions`. |
| `check_unconstrained_ctor.py` | Rejects an unconstrained forwarding/range constructor in a container shim (gcc accepts it, clang rejects it). |
| `check_hash_comments.py` | Catches Python-style `#` comments in C/C++ sources, where the compiler reads them as preprocessor directives. |
| `check_workflows.py` | The workflows' own contract: no `pull_request` trigger, `permissions: contents: write`, `persist-credentials: false`, shared publish script, every job has `runs-on`+`steps`, publish steps all `continue-on-error` except the push, liveness record present. |
| `check_rng_order.py` | Rejects a full-expression that draws the shared RNG twice with no sequencing point between the draws (operands of `+`/`-`/..., sibling call arguments, assignment sides); `&&`, `||`, ternary branches, braced initialiser lists and a draw nested as another draw's argument are ordered. Java evaluates left to right, C++ leaves the order unspecified, so gcc and clang can consume the draws differently and diverge the RNG stream. |
| `check_run_deadcode.py` | Catches shell dead code in CI workflow `run:` blocks (commands after an unconditional `exit 0`). |
| `check_scale.py` | Reports TU counts against the 1324-file reference tree and warns past the glob threshold. |
| `make_ci_report.py` | Builds `report.md` + `status.json`; never raises, tolerates zero artifacts. |
| `publish_ci_artifacts.sh` | Merges into the orphan branch and force-pushes it (the pc workflow owns `pc` + `pc-windows`, pico owns `pico`). |
| `gen_source_list.py` | Writes `cmake/spd_sources.cmake` for `-DSPD_EXPLICIT_SOURCES=ON`. |
| `verify_all.py` | Runs the checker and generator-test suite and prints one pass/fail table (the aggregate gate). |

### Every checker must be proven to bite

`tools/test_checkers_bite.py` copies the repo, applies one mutation per known bug
class, and asserts the corresponding checker rejects it — with an unmutated
baseline first, so a checker cannot "pass" by failing on everything.

A checker with no failing case is decoration. Add a mutation pair whenever you
add a checker or discover a bug class.

| Test script | Covers |
| --- | --- |
| `test_checkers_bite.py` | meta: all checkers detect their bug class |
| `test_check_presets.py` | `binaryDir` in `testPresets` must be rejected |
| `test_check_cmake.py` | `#` inside a quoted string is not a comment |
| `test_check_workflows.py` | 7 workflow mutations, incl. a deleted job key |
| `test_check_includes.py` | 7 include fixtures, incl. both real CI failures |
| `test_check_alias_collision.py` | alias/member-name collision fixtures |
| `test_check_unconstrained_ctor.py` | unconstrained container-constructor fixtures |
| `test_check_rng_order.py` | 20 RNG-order fixtures: every hazard shape (arithmetic operands, sibling call arguments, assignment LHS index vs RHS value, nested call arguments, multi-line expressions, unqualified draws inside `Random`'s own implementation, header files) and every exclusion (hoisted locals, `&&`, `||`, ternary branches, braced initialiser list, nested draw argument, control-flow boundaries, comments/strings, the suppression marker) |
| `test_check_flags.py` | 8 flag fixtures, incl. the prose false positive |
| `test_make_ci_report.py` | report shape, SHA provenance, staleness liveness, adaptive error budget, root-cause grouping |
| `test_bake_messages.py` | `.properties` parser fixtures (escapes, continuations, duplicate last-wins) and I18NBundle merge order |
| `test_bake_rgb565.py` | RGB565 rounding/byte order, alpha threshold and MSB-first mask packing, record alignment/offsets, `--only`/`--exclude`, idempotence, `--check` drift, missing `--src`, `PYTHONHASHSEED` determinism |
| `test_gen_items.py` | `gen_items.py` parsing/emission on a synthetic Java fixture, expression translation, skip reasons, `PYTHONHASHSEED` determinism and `--check` drift |
| `test_gen_rooms.py` | `gen_rooms.py` planning on a synthetic Java fixture (mechanical room vs. unique override/static table/nested type/bad weights/unported terrain), `PYTHONHASHSEED` determinism and `--check` drift of header, implementation and skip report |
| `test_build_stats.py` | `.ninja_log` tab parsing, slowest-N, link detection |
| `test_flatten_artifacts.py` | `cp glob file` loses logs (control case) |
| `test_publish_ci_artifacts.sh` | 27 checks against a throwaway bare repo (incl. the `pc-windows` owned path) |

## Why the flag check is semantic

An earlier version grepped the source tree for `-ffast-math` and `-Ofast`. It
failed twice in CI on its own documentation — once on a comment reading
"`-Os`, never `-Ofast`". No regex tuning fixes that class of false positive,
because the question is not "does this string appear" but "does the compiler
receive this flag". `check_flags.py` answers the real question by reading the
compile commands the generator produced, which also catches flags injected by a
toolchain file or an `INTERFACE` property — invisible to any source grep.

The configure-time `FATAL_ERROR` in `cmake/spd_options.cmake` remains the first
line of defence, so a developer finds out locally rather than in CI.

Each step is standalone and idempotent: running it twice produces byte-identical
output.

## Running

```bash
python tools/stage_assets.py    # stage art/sound + write the manifest/index
python tools/convert_audio.py   # OGG/MP3 -> WAV in the gitignored assets/audio
python tools/bake_messages.py   # bake the .properties bundles into C++ tables
```

## Ground rules

* **The Java tree is read only.** Never write, move or delete anything under
  `../shattered-pixel-dungeon`.
* **Report bytes.** A bake step prints its input and output size. A step that
  does not say what it saved is a bake step nobody will trust on a device with
  8 MB of flash.
* **Lossless where it matters.** Opaque pixel values must survive the bake
  unchanged; only alpha may be reduced (and the strategy has to be justified with
  measured byte counts in `docs/ASSETS.md`).
* **Third-party fonts need a recorded licence.** Do not vendor a font whose
  licence is unstated. `docs/ASSETS.md` carries the provenance table.

## The class registry pipeline

`gen_class_registry.py` is not a bake step: its output is **committed
source**, versioned like hand-written code, because the whole port has to
build from a checkout with no Java tree present.

* **Scan** the read-only Java tree (`core` + `SPD-classes`) for `Bundlable`
  roots and everything reachable from them by inheritance; cross-check the
  names hand-registered in `src/` against that set so a C++ registration
  cannot silently miss its Java counterpart.
* **Emit** `src/compat/bundle_class_registry.generated.cpp`: one
  `registerClassWithFactory` per restorable class. A class with no C++ port
  yet gets a stub factory that aborts naming the class, so a save referencing
  it cannot load with the object silently missing. Byte-deterministic:
  same tree in, same file out, independent of `PYTHONHASHSEED`.
* **Build** it with everything else: the file sits under `src/compat/` and
  spd_core's glob picks it up; no CMake edit is needed to add it.
* **Link** it despite being an unreferenced static-library member:
  `Bundle.cpp` references `bundleRegistryLinkAnchor()` from that TU so the
  linker cannot prune it; `tests/bundle/test_bundle.cpp` fails if that stops
  working.
* **Check** freshness after touching the Java tree (also part of the CI
  verify pass):

```bash
python tools/gen_class_registry.py --src ../shattered-pixel-dungeon --check
```

Semantics (fatal policy, aliases, hand registration) are documented in
`docs/SAVES.md`, "The class registry".

## The item converter

`gen_items.py` implements docs/PORTING.md's "write the converter" step for the
item family: it reads the read-only Java item sources and writes the
mechanical C++ (`--out-h`/`--out-cpp`), so the hand-written pilots stay the
only reviewed-by-hand item code.

* **Generate** what is mechanical: class identity seams (`javaClassName` with
  the JVM binary name, the full `MessageClass` chain, `isInstanceOf`),
  initializer-block field data, `super(<literal>)` constructors, static
  constants, pure stat formulas (`min`/`max`/`STRReq`/`value`/`DRMin`/`DRMax`/
  `energyVal`), the standard `targetingPrompt()`, mechanical `Bundle`
  overrides, nested types that are themselves mechanical, class literals
  (`X.class` split into the binary name and the `MessageClass` chain) and
  `SPD_REGISTER_CLASS`.
* **Translate field data through tables**: a field initializer may be a
  literal or a constant expression over `CONSTANT_EXPRESSIONS` (unported
  classes' constants, e.g. `Hunger.HUNGRY`, `Ballistica.MAGIC_BOLT`), which is
  how enum-valued fields (`collisionProperties`) and float data (`energy`)
  keep their Java meaning. A `Class`-valued field becomes its JVM binary name.
* **Refuse** the rest: a class with a unique override, a non-mechanical
  member type, an untranslatable formula or a field with no known counterpart
  is skipped and named in the printed skip report. Non-mechanical boilerplate
  that is safe to inherit is listed as a TODO in the generated header -- the
  converter never invents a body. Static helpers (in the families that opt in)
  and private helpers are documented the same way: they are not part of the
  instance contract.
* **Never self-detect**: `.generated.` files are excluded from the
  hand-registered scan, so a second run sees the same candidates.
* **Report** the whole item family: `--report` writes
  `tools/item_conversion_report.txt`, a deterministic TSV of the summary,
  skip reasons grouped by count, and one record per class. `--check` covers
  it too when both flags are passed.
* **Check** freshness after touching the Java tree or the generator:

```bash
python tools/gen_items.py --src ../shattered-pixel-dungeon --check
```

Generated families: melee weapons
(`items/weapon/melee/generated_melee_weapons.generated.*`), armour pieces
(`items/armor/generated_armor_pieces.generated.*`), plants with their
nested seeds (`plants/generated_plants.generated.*`), the consumable
families potions (`items/potions/generated_potions.generated.*`) and scrolls
(`items/scrolls/generated_scrolls.generated.*`), and the newest families wands
(`items/wands/generated_wands.generated.*`), rings
(`items/rings/generated_rings.generated.*`) and food
(`items/food/generated_food.generated.*`). The family bases (`Potion`,
`Scroll`, `Wand`, `DamageWand`, `Ring`, `Food`, `Gold`) are hand-ported next to
them; a generated subclass inherits the base's loud effect stub and documents
that omission in its header.
Stat formulas may use the family pattern `isKnown() ? <price> : super.value()`
(the ternary and a parent call are translated only in that exact shape).
`tests/items/java/README.md` documents the Java goldens that verify them.

## The room converter

`gen_rooms.py` is the room family's version of the same step. Its Java model
and statement splitting are its own; it shares only the generic Java parser of
`gen_items.py`. It writes three files:

* the generated header/implementation
  (`src/game/.../levels/rooms/standard/generated_standard_rooms.generated.{h,cpp}`),
* a committed **skip report**
  (`...generated.skip.txt`) naming every class it refused and why. Refusal is
  a feature: a converter that emits plausible-looking wrong code is worse than
  none (docs/PORTING.md).

What it accepts is deliberately narrow: `Math.max(super.minWidth(), n)`-style
size clamps, three-entry `sizeCatProbs()` literals, `isExit()`/`isEntrance()`
flags, and `paint()` bodies made only of `Painter.fill`/`fillEllipse` plus the
two shared door-loop shapes. Anything else -- a static room table, a nested
type, a merge/resize override, a local variable in `paint` -- refuses the WHOLE
class, so no class is ever half-generated.

A class that overrides `sizeCatProbs()` also needs
`StandardRoom`'s `DeferSizeCat` constructor: Java's instance initialiser
dispatches virtually, while a C++ base constructor cannot, and re-rolling in
the subclass constructor without the tag would consume an extra random draw.

```bash
python tools/gen_rooms.py --src ../shattered-pixel-dungeon
python tools/gen_rooms.py --src ../shattered-pixel-dungeon --check
```

The Java golden that verifies the generated rooms (dimensions, weights, flag
arrays and painted maps) is documented in `tests/rooms/README.md`.
