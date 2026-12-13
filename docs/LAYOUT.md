# Source layout and ownership

Every directory below has exactly one owner at a time. If you need a change in
someone else's directory, post on the board — do not edit it.

## Directories

| Path | Contents | Notes |
| --- | --- | --- |
| `src/compat/` | Java-semantics shims: `String`, `ArrayList`, `HashMap`, `Math`, `StringBuilder`, `java.util.Random`, minimal JSON, gzip/Bundle | Must compile with `-fno-exceptions` |
| `src/noosa/` | The ported noosa framework: `Game`, `Screen`, `Input`, `Graphics`, `Audio`, `FileUtils` equivalents | Talks only to `src/hal/hal.h` |
| `src/game/` | Shattered's own content and logic, **mirroring the Java package tree** | No platform calls |
| `src/hal/hal.h` | The platform contract. Header only | One owner; changing it is a swarm-wide event |
| `src/hal/pc_sdl2/` | Desktop backend | May use SDL2 freely |
| `src/hal/rp2350/` | RP2350 backend | No dynamic allocation, no exceptions |
| `src/main_pc.cpp` | Desktop entry point | Bootstrap only, no game logic |
| `src/main_pico.cpp` | Firmware entry point | Bootstrap only |
| `tests/<suite>/` | One `test_*.cpp` = one ctest test | Build helpers may live beside it |
| `assets/` | **Generated** output of `tools/` | Never hand-edited |
| `tools/` | Python bake pipeline + build checkers | |
| `docs/` | These documents | |

## `src/game/` mirrors the Java package tree 1:1

This is a decision, not a preference:

```
src/game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.cpp
        ^ sits at exactly the same relative path as
core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.java
```

Why:

1. **Diffability is the verification story.** With ~1300 files being translated,
   the review tool is a script that pairs `X.java` with `X.cpp` *by relative
   path* and shows them side by side. Flattening destroys that mapping and
   forces an external index that silently drifts.
2. **Coverage auditing** becomes a `find`-and-sort comparison: every Java class
   either has a `.cpp` beside it or it does not.
3. The asset pipeline and the class-registry generator both already key off
   fully-qualified Java names — the same dotted path.

The Java package becomes the C++ namespace:

```cpp
namespace spd::game::com::shatteredpixel::shatteredpixeldungeon::actors::mobs {
class Rat { /* ... */ };
}
```

### Includes: absolute from the include root, never `../`

`src/` is on `spd_core`'s PUBLIC include path, so every include is rooted there:

```cpp
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"   // correct
#include "compat/java_string.h"                                               // correct
#include "hal/hal.h"                                                          // correct
#include "../compat/java_random.h"                                            // WRONG
#include "hal.h"                                                              // WRONG
```

**`../` in an `#include` is forbidden anywhere in this repository.** It resolves
relative to the *including file's own directory*, not the include root, so it
breaks the moment a file moves or the include depth is off by one — which is
exactly the bug that broke `src/game/watabou/utils/Random.h` on the first CI run
(`../compat/java_random.h` resolved to `src/game/watabou/compat/...`).

**A bare filename is also forbidden for a project header.** `#include "hal.h"`
resolves to `tests/hal/hal.h`, not `src/hal/hal.h`, and the header is at the
latter — that was the second include failure CI hit. Write `"hal/hal.h"`.

### This rule is enforced, not just documented

`tools/check_includes.py` walks every `#include "..."` in `src/` and `tests/` and
rejects any that

- contains `..` (parent-relative, always wrong), or
- neither resolves from `src/` nor exists beside the including file, and
- is not a known third-party or SDK header (`pico/…`, `hardware/…`, `SDL.h`,
  `miniz.h`, vendored headers in `third_party/`).

It runs as CI step 2, so a bad include costs 2 seconds instead of a compile
round trip. `tools/test_check_includes.py` reproduces both real failures as
fixtures and asserts the checker rejects them.

## Rules the build enforces

* **`spd_core` contains everything in `src/compat`, `src/noosa`, `src/game`.**
  All three are globbed recursively, so a new file needs no build edit.
* **`src/compat/` must not call the HAL.** Only `src/noosa/` and `src/game/`
  may. The compat layer has to stay testable on the host with no HAL at all.
* **Nothing outside `src/hal/` may `#include <SDL2/...>`.** It would compile on
  PC and then fail the RP2350 link.
* **`src/main_*.cpp` are the only non-test files with a `main()`.**
* **No platform `#ifdef` in `src/game/`.** If the game needs something platform
  specific it goes through the HAL, not through `#ifdef _WIN32`.
* **No exceptions, no RTTI on the target.** `spd_pico` applies
  `-fno-exceptions -fno-rtti` to `spd_core` **PUBLIC**, so engine translation
  units get it too; `ci-linux-noexcept` proves it on the host every CI run.

## Header hygiene

Headers in `src/compat/` are transitively included by nearly every translation
unit. Keep them:

* self-contained (include what you use),
* guarded (`#pragma once` or include guards),
* free of heavy standard headers where a forward declaration will do,
* free of `<iostream>`, `<regex>`, `<random>`, `<thread>` — they bloat compile
  times and pull in code that does not exist on the target.

## Adding a source file

Place it and build. `file(GLOB_RECURSE ... CONFIGURE_DEPENDS)` picks it up.
Ninja handles this reliably; with MSBuild you may need to re-run configure.

## Adding a test

`tests/<suite>/test_<name>.cpp` with `main()` returning non-zero on failure.
See [BUILD.md](BUILD.md#adding-a-test).

A test that fails to **link** fails the `spd_tests` target, and `pc.yml` turns
that into an `::error` naming the step. It is not silently skipped.
