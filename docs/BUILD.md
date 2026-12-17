# Building

There is **no C++ toolchain installed on the development machine** this
skeleton was authored on. CI (`.github/workflows/pc.yml`, `pico.yml`) is the
build of record. Everything below is the exact command line CI runs.

## Requirements

| Purpose | Need |
| --- | --- |
| `spd_pc` | CMake ≥ 3.20, a C++17 compiler, SDL2 2.0.12+ |
| `spd_pico` | ARM GNU toolchain (`arm-none-eabi-gcc`), pico-sdk 2.x, Ninja |
| tests | nothing beyond the `spd_pc` requirements |

SDL2 is **never vendored and never fetched**. vcpkg is not used.

```
Debian/Ubuntu : sudo apt-get install build-essential cmake ninja-build libsdl2-dev
macOS         : brew install cmake ninja sdl2
Windows       : install SDL2 development libraries, then pass -DSDL2_DIR=<path>/lib/cmake/SDL2
```

## Desktop build

```bash
cmake --preset linux-gcc                     # Debug, ASan+UBSan, SDL2 required
cmake --build --preset linux-gcc --target spd_pc
cmake --build --preset linux-gcc --target spd_tests
ctest --preset linux-gcc                     # or: ctest --test-dir build/linux-gcc
./build/linux-gcc/bin/spd_pc --selftest
```

Without presets (equivalent):

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSPD_PC_REQUIRE_SDL2=ON
cmake --build build --target spd_pc
```

`spd_pc` accepts `--version` and `--selftest`. Both work even before the game
layer exists, which is what makes CI meaningful this early.

## RP2350 firmware

```bash
git submodule add https://github.com/raspberrypi/pico-sdk third_party/pico-sdk   # once
export PICO_SDK_PATH=$PWD/third_party/pico-sdk
cmake --preset ci-pico
cmake --build --preset ci-pico
ls build/ci-pico/*.uf2
```

`PICO_SDK_PATH` is resolved in this order: the CMake variable, the environment
variable, then `third_party/pico-sdk`.

`PICO_PLATFORM` defaults to `rp2350-arm-s`. The family name `rp2350` is also
accepted and is expanded to `rp2350-arm-s` (the SDK's
`PICO_DEFAULT_RP2350_PLATFORM`) *before* the SDK import, because the platform
CMake file is `<sdk>/src/<platform>.cmake` and there is no `src/rp2350.cmake`.
A `PICO_PLATFORM_CMAKE_FILE` cached for a different platform is dropped and
recomputed, so switching platforms never leaves a stale path behind.

### spd_pico configures cleanly without the SDK

This is a hard requirement, not a nicety: a developer without the ARM toolchain
must still be able to configure, build and test the PC side. When the SDK is not
found, `spd_pico` becomes a *config-only* custom target that prints what is
missing instead of failing configure:

```
$ cmake --preset linux-gcc
--  spd_pico: PICO_SDK_PATH unset - target is config-only
--  spd_pico      : config-only (PICO_SDK_PATH unset)
```

`cmake --build . --target spd_pico` then prints the same explanation and exits
0. If `PICO_SDK_PATH` *is* set but points at something that is not a pico-sdk
checkout, configure fails loudly — a wrong path is a real error, a missing path
is not.

## Build modes

| Mode | PC | RP2350 |
| --- | --- | --- |
| `Debug` | `-O0 -g`, asserts on, ASan + UBSan (`SPD_SANITIZE=ON`) | `-Og -g`, asserts on |
| `Release` | `-O2` | **`-Os`** (size first), `-ffunction-sections -fdata-sections --gc-sections` |

`-Ofast` and `-ffast-math` are rejected in every mode. See
[DETERMINISM.md](DETERMINISM.md).

## Options

| Variable | Default | Meaning |
| --- | --- | --- |
| `SPD_PC` | `ON` | build `spd_pc` |
| `SPD_PICO` | `ON` | build `spd_pico` (config-only without the SDK) |
| `SPD_TESTS` | `ON` | build tests, `enable_testing()` |
| `SPD_SANITIZE` | `ON` | ASan+UBSan on PC Debug |
| `SPD_NO_EXCEPTIONS` | `OFF` | compile `spd_core` with `-fno-exceptions -fno-rtti` on the host |
| `SPD_PC_REQUIRE_SDL2` | `OFF` | turn a missing SDL2 into a configure error (CI sets this) |
| `SPD_WERROR` | `OFF` | `-Werror` / `/WX` |
| `SPD_NO_SDL2MAIN` | unset | do not link `SDL2::SDL2main` |
| `SPD_PICO_PLATFORM` | `rp2350-arm-s` | pico-sdk platform; `rp2350` is expanded to `rp2350-arm-s` |

## Missing SDL2

Configure stays green and `spd_pc` becomes a stub that prints install
instructions:

```
$ cmake -S . -B build && cmake --build build --target spd_pc
--  spd_pc: SDL2 NOT found - building stub entry point
```

Pass `-DSPD_PC_REQUIRE_SDL2=ON` to make that a hard error instead.

## Adding a test

Drop a file at `tests/<suite>/test_<name>.cpp` with a `main()` that returns
non-zero on failure. It is picked up automatically (`CONFIGURE_DEPENDS`), built
into `build/.../bin/tests/`, and registered with ctest under the name `<suite>`
(or `<suite>.<name>` if the suite has several test files). Non-`test_*.cpp`
files in a suite directory are compiled into the shared `spd_hal_stub` /
helper libraries, not into a test executable.

One opt-in exception: a test named `test_pico_host_*.cpp` links the REAL
RP2350 backend (`src/hal/rp2350/*.cpp`, built for the host with its no-SDK
fallbacks) instead of `spd_hal_stub`. Both implement every `hal.h` symbol, so a
test links exactly one of them. Use it for pico-specific behaviour (RAM
filesystem, mixer, input queue) that the stub cannot show; the backend's
hardware paths still need the pico CI build or a board.

Tests are `EXCLUDE_FROM_ALL` behind the `spd_tests` aggregate target, so a
half-finished suite never breaks `cmake --build . --target spd_pc`.

## Adding a source file

Put it under the right `src/` subdirectory and it is picked up by the glob —
**with one caveat**: `CONFIGURE_DEPENDS` is a build-tool feature, and MSBuild
(Ninja is fine) honours it less well. If your new file does not appear after a
build, re-run configure. Do not edit `cmake/spd_core.cmake` to add sources.
