# spd_mcu

A C++17 port of **Shattered Pixel Dungeon 4.0.3** targeted at the
**Raspberry Pi RP2350** (480×320 RGB565 panel, touch + D-pad, SD card, I2S
audio), with a **SDL2 desktop build** used as the development and testing
platform.

> [!IMPORTANT]
> **Status: playable port.** The game tree is ported and the SDL2 desktop build
> runs it. The RP2350 firmware builds, but there is no real board behind it yet
> (pinout unassigned). See [docs/HANDOVER.md](docs/HANDOVER.md) for the current
> state.

## What works today

| Piece | State |
| --- | --- |
| CMake build, C++17, two targets | ✅ done |
| `spd_pc` (SDL2) target | ✅ builds and runs the game (`--selftest`, `--frames`) |
| `spd_pico` (RP2350) target | ✅ builds `spd_pico.uf2`; board pinout unassigned, no hardware bring-up |
| `ctest` wiring | ✅ 393 tests auto-discovered from `tests/*/test_*.cpp` |
| CI (`pc.yml`, `pico.yml`) | ✅ this is the build of record — no compiler is installed locally |
| `src/hal/hal.h` | ✅ PC SDL2 backend; RP2350 backend with an unverified pin map |
| `src/compat/` | ✅ Java-semantics shim layer |
| `src/noosa/`, `src/game/` | ✅ ported |

## Quick start

```bash
# Desktop build (needs SDL2)
sudo apt-get install libsdl2-dev cmake ninja-build     # Debian/Ubuntu
cmake --preset linux-gcc
cmake --build --preset linux-gcc --target spd_pc spd_tests
ctest --preset linux-gcc
./build/linux-gcc/bin/spd_pc --selftest

# RP2350 firmware (needs the ARM toolchain + pico-sdk)
export PICO_SDK_PATH=$PWD/third_party/pico-sdk
cmake --preset ci-pico && cmake --build --preset ci-pico
# -> spd_pico.uf2
```

Full details, including the configure-clean-without-SDK behaviour:
**[docs/BUILD.md](docs/BUILD.md)**.

## Repository layout

```
CMakeLists.txt          top-level build, includes cmake/*.cmake
CMakePresets.json       windows-msvc, windows-ninja, linux-gcc, ci-*
cmake/                  build modules + fallback anchor sources
  spd_options.cmake     options, C++17, warning helper (pre-project)
  spd_pico_import.cmake pico-sdk toolchain import (MUST run before project())
  spd_config.cmake      float guard + per-config flags (post-project)
  spd_core.cmake        spd_core static library (globbed sources), miniz/zlib
  spd_tests.cmake       ctest auto-registration, headless HAL stub
  spd_pc.cmake          SDL2 target with a stub fallback
  spd_pico.cmake        RP2350 target, config-only without the SDK
  anchor/               sources used only while the tree is a skeleton
src/
  main_pc.cpp           desktop entry point
  main_pico.cpp         firmware entry point
  hal/hal.h             THE platform contract (display/input/files/audio/time)
  hal/pc_sdl2/          SDL2 backend
  hal/rp2350/           RP2350 backend
  compat/               Java semantics: String, ArrayList, Math, Random, JSON, gzip
  noosa/                ported noosa framework (Game, Screen, Input, Graphics)
  game/                 ported Shattered content and logic
tests/<suite>/test_*.cpp  one executable per file, registered with ctest
assets/                 baked asset output (generated, not committed)
tools/                  Python asset bake pipeline
docs/                   build, layout, determinism, save-format notes
```

## Non-negotiable rules

1. **C++17, no exceptions, no RTTI on the target.** `spd_pico` compiles with
   `-fno-exceptions -fno-rtti`. CI also builds the PC target that way
   (`ci-linux-noexcept`) so the game code cannot silently depend on either.
2. **No `-ffast-math`, ever.** Float determinism is a correctness requirement:
   the simulation must produce identical results on x86-64 and Cortex-M33.
   `cmake/spd_options.cmake` hard-fails the configure step if the flag appears,
   and `pc.yml` greps for it. `-ffp-contract=off` keeps FMA out of the picture.
3. **No allocation in the render or input hot path.** The HAL is C-ABI-ish:
   plain structs, callbacks, no templates.
4. **Never modify the Java original** (`../shattered-pixel-dungeon`). It is the
   read-only reference and the correctness oracle.
5. **Bulk content is generated, not hand-translated.** Items, mobs and rooms
   are hundreds of near-identical classes. Port a small pilot set by hand,
   extract the pattern, then write a deterministic, `--check`-able converter
   and review its output. Details in [docs/PORTING.md](docs/PORTING.md).

## Licence

GPLv3+, inherited from Shattered Pixel Dungeon. See [LICENSE](LICENSE).
Shattered Pixel Dungeon is © Evan Debenham. This port is unaffiliated.
