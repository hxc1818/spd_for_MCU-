# Source layout and ownership

Every directory below has exactly one owner at a time. If you need a change in
someone else's directory, post on the board — do not edit it.

## Directories

| Path | Contents | Notes |
| --- | --- | --- |
| `src/compat/` | Java-semantics shims: `String`, `ArrayList`, `HashMap`, `Math`, `StringBuilder`, `java.util.Random`, minimal JSON, gzip/Bundle | Must compile with `-fno-exceptions` |
| `src/noosa/` | The ported noosa framework: `Game`, `Screen`, `Input`, `Graphics`, `Audio`, `FileUtils` equivalents | Talks only to `src/hal/hal.h` |
| `src/game/` | Shattered's own content and logic, mirroring the Java package tree (`src/game/com/shatteredpixel/...` or flattened — decided by the game workers) | No platform calls |
| `src/hal/hal.h` | The platform contract. Header only, no implementation | One owner, changes are a swarm-wide event |
| `src/hal/pc_sdl2/` | Desktop backend | May use SDL2 freely |
| `src/hal/rp2350/` | RP2350 backend | No dynamic allocation, no exceptions |
| `src/main_pc.cpp` | Desktop entry point | Bootstrap only, no game logic |
| `src/main_pico.cpp` | Firmware entry point | Bootstrap only |
| `tests/<suite>/` | One `test_*.cpp` = one ctest test | Build helpers may live beside it |
| `assets/` | **Generated** output of `tools/` | Never hand-edited |
| `tools/` | Python bake pipeline | Owned by the asset worker |
| `docs/` | These documents | |

## Rules the build enforces

* **`spd_core` contains everything in `src/compat`, `src/noosa`, `src/game`.**
  Those three are globbed recursively, so a new file needs no build edit.
* **`spd_core` must not call the HAL directly from `src/compat/`.** Only
  `src/noosa/` and `src/game/` may. The compat layer must stay testable on the
  host with no HAL at all.
* **Nothing outside `src/hal/` may `#include <SDL2/...>`.** CI would still
  compile it, and the RP2350 build would then fail to link.
* **`src/main_*.cpp` are the only files with a `main()`** — except test files.
* **No platform `#ifdef` in `src/game/`.** If the game needs something platform
  specific, it goes through the HAL, not through `#ifdef _WIN32`.

## Header hygiene

Headers in `src/compat/` are transitively included by nearly every translation
unit in the port. Keep them:

* self-contained (include what you use),
* guarded (`#pragma once` or include guards),
* free of heavy standard headers where a forward declaration will do,
* free of `#include <iostream>`, `<regex>`, `<random>`, `<thread>` — these
  bloat compile times and pull in code that does not exist on the target.

## Adding a source file

Place it and build. `file(GLOB_RECURSE ... CONFIGURE_DEPENDS)` picks it up.
Ninja handles this reliably; with MSBuild you may need to re-run configure.

## Adding a test

`tests/<suite>/test_<name>.cpp` with `main()` returning non-zero on failure.
See [BUILD.md](BUILD.md#adding-a-test).
