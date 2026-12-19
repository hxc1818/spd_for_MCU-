## Did it compile?

**No compilation was attempted this run** - no stage record and no build tree were published. A "0 errors" figure here is meaningless.

## First error

**No compiler errors in the published logs.**

# spd_mcu CI report

- repo: `hxc1818/spd_for_MCU-`
- **report generated from commit: `f2d93cdfef66`** on `feat/sw-w58`
- artifact build commit: `f2d93cdfef66` (same, this run)
- run: `50503642633` (event: `workflow_dispatch`)
- artifacts found: 2 payload(s), 32 file(s) total, 16 log(s)

## Build cost

- wall time: **510.8s** over 2137 build edges
- compilation: 1731 units, mean 3132 ms, parallelism x10.61
- link: 4.2s

Slowest 5 translation units:

| ms | unit |
| --- | --- |
| 14310 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.cpp.o` |
| 13926 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.cpp.o` |
| 11096 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.cpp.o` |
| 9397 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.cpp.o` |
| 9193 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.cpp.o` |

## Build cost

- wall time: **637.4s** over 2137 build edges
- compilation: 1731 units, mean 3617 ms, parallelism x9.82
- link: 10.3s

Slowest 5 translation units:

| ms | unit |
| --- | --- |
| 11343 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.cpp.o` |
| 8958 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.cpp.o` |
| 7998 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.cpp.o` |
| 7309 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.cpp.o` |
| 6016 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.cpp.o` |

## Build cost

- wall time: **458.7s** over 2137 build edges
- compilation: 1731 units, mean 2619 ms, parallelism x9.88
- link: 2.8s

Slowest 5 translation units:

| ms | unit |
| --- | --- |
| 12050 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.cpp.o` |
| 8596 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.cpp.o` |
| 8376 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.cpp.o` |
| 7553 | `CMakeFiles/spd_test_items_test_artifacts_d.dir/tests/items/test_artifacts_d.cpp.o` |
| 7520 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.cpp.o` |

## Outcomes

Inferred from published artifacts, not from job conclusions:

| item | state |
| --- | --- |
| `pc/spd_pc` | present |
| `pc-windows/spd_pc.exe` | present |
| `pc/ctest.log` | present |
| `pico/spd_pico.uf2` | **missing** |
| `pico/spd_pico.elf` | **missing** |

Compiler errors: **0**

## Publish-job liveness

`pc/publish-ran.txt` - **this commit's** publish job ran.

```
workflow=pc
job=publish
started_at=2026-12-19T15:36:11Z
commit=f2d93cdfef66a55194df00dcb2b578a35a3c7a68
event=workflow_dispatch
run_id=50503642633
needs.build-and-test.result=success
needs.float-determinism-guard.result=success
needs.windows-build.result=success
needs.static-checks.result=
```

`pc-publish-ran.txt` - **this commit's** publish job ran.

```
workflow=pc
job=publish
started_at=2026-12-19T15:36:11Z
commit=f2d93cdfef66a55194df00dcb2b578a35a3c7a68
event=workflow_dispatch
run_id=50503642633
needs.build-and-test.result=success
needs.float-determinism-guard.result=success
needs.windows-build.result=success
needs.static-checks.result=
```

## Errors by file

No compiler errors found in the published logs.

## Files published

- `download-tree.txt`
- `pc-publish-ran.txt`
- `pc-windows/README.txt`
- `pc-windows/SDL2.dll`
- `pc-windows/SDL3.dll`
- `pc-windows/build.log`
- `pc-windows/commit.txt`
- `pc-windows/ldd.txt`
- `pc-windows/libgcc_s_seh-1.dll`
- `pc-windows/libiconv-2.dll`
- `pc-windows/libstdc++-6.dll`
- `pc-windows/libwinpthread-1.dll`
- `pc-windows/spd_pc.exe`
- `pc/build-cost.md`
- `pc/build.log`
- `pc/ctest.log`
- `pc/logs/clang-release/build-cost-clang-release.md`
- `pc/logs/clang-release/build-cost.md`
- `pc/logs/clang-release/build.log`
- `pc/logs/clang-release/ctest.log`
- `pc/logs/gcc-debug-noexcept/build-cost-gcc-debug-noexcept.md`
- `pc/logs/gcc-debug-noexcept/build-cost.md`
- `pc/logs/gcc-debug-noexcept/build.log`
- `pc/logs/gcc-debug-noexcept/ctest.log`
- `pc/logs/gcc-release/build-cost-gcc-release.md`
- `pc/logs/gcc-release/build-cost.md`
- `pc/logs/gcc-release/build.log`
- `pc/logs/gcc-release/ctest.log`
- `pc/publish-ran.txt`
- `pc/spd_pc`
- `report.md`
- `upstream.txt`

## How to read this

```bash
git fetch origin ci-artifacts
git show origin/ci-artifacts:report.md
```

The branch is rewritten by every push (orphan, force-pushed). It is a
build output, not history - do not branch from it.
