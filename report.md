## Did it compile?

**No compilation was attempted this run** - no stage record and no build tree were published. A "0 errors" figure here is meaningless.

## First error

**No compiler errors in the published logs.**

# spd_mcu CI report

- repo: `hxc1818/spd_for_MCU-`
- **report generated from commit: `b2ae9d36e396`** on `main`
- artifact build commit: `b2ae9d36e396` (same, this run)
- run: `52009437919` (event: `push`)
- artifacts found: 2 payload(s), 32 file(s) total, 16 log(s)

## Build cost

- wall time: **367.8s** over 2259 build edges
- compilation: 1795 units, mean 2350 ms, parallelism x11.47
- link: 3.7s

Slowest 5 translation units:

| ms | unit |
| --- | --- |
| 13857 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.cpp.o` |
| 8724 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.cpp.o` |
| 8530 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.cpp.o` |
| 7131 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.cpp.o` |
| 6538 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.cpp.o` |

## Build cost

- wall time: **763.6s** over 2259 build edges
- compilation: 1795 units, mean 3824 ms, parallelism x8.99
- link: 11.9s

Slowest 5 translation units:

| ms | unit |
| --- | --- |
| 11063 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.cpp.o` |
| 8492 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.cpp.o` |
| 7135 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/items/wands/CursedWand.cpp.o` |
| 6361 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.cpp.o` |
| 5842 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.cpp.o` |

## Build cost

- wall time: **739.7s** over 2259 build edges
- compilation: 1795 units, mean 4238 ms, parallelism x10.28
- link: 4.2s

Slowest 5 translation units:

| ms | unit |
| --- | --- |
| 19922 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.cpp.o` |
| 15028 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.cpp.o` |
| 12633 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.cpp.o` |
| 12420 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.cpp.o` |
| 12375 | `CMakeFiles/spd_core.dir/src/game/com/shatteredpixel/shatteredpixeldungeon/levels/VaultLevel.cpp.o` |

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
started_at=2026-12-26T21:37:12Z
commit=b2ae9d36e396136ec2b615b95ef93efb8e16d617
event=push
run_id=52009437919
needs.build-and-test.result=success
needs.float-determinism-guard.result=success
needs.windows-build.result=success
needs.static-checks.result=
```

`pc-publish-ran.txt` - **this commit's** publish job ran.

```
workflow=pc
job=publish
started_at=2026-12-26T21:37:12Z
commit=b2ae9d36e396136ec2b615b95ef93efb8e16d617
event=push
run_id=52009437919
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
