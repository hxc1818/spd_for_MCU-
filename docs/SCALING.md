# Scaling to M1

Measured against the read-only reference tree, not estimated:

```
total .java files            : 1324
  under shatteredpixeldungeon: 1245
  under com/watabou          :   79
total .java lines            : 235647
  game package lines         : 224223
```

Translated 1:1 (the standing rule from board post #43), that is roughly **1300
translation units**. At M0 the build has 8 `.cpp` files; the interesting numbers
are 300, 1000 and 1300, because that is where build-system behaviour changes
character rather than just getting slower.

`python tools/check_scale.py` prints the current numbers and warns past the
threshold. It is cheap enough to run in CI and is not a gate.

## What breaks first, and what already handles it

| at ~1300 TUs | status | mitigation |
| --- | --- | --- |
| `CONFIGURE_DEPENDS` re-stats every globbed dir on every build | **addressed** | `-DSPD_EXPLICIT_SOURCES=ON` + `cmake/spd_sources.cmake` (`tools/gen_source_list.py`) |
| CI cost | **none** — CI configures once per run, then builds | nothing needed |
| One compiler error can emit hundreds of deduped lines | **addressed** | report caps at 25 per file and orders files worst-first |
| One `test_*.cpp` per executable | fine at ~dozens; note at >100 | merge suites if it grows |
| Link time for one 1300-file static library | fine — one archive, incremental link | nothing needed |
| Parallelism | Ninja default | `CMAKE_BUILD_PARALLEL_LEVEL` if CI runners are 2-core |

## The glob decision, stated plainly

`spd_core` globs `src/{compat,noosa,game}/**.{cpp,c}` with `CONFIGURE_DEPENDS`.
That is deliberate: several workers add files concurrently and none of them
should have to edit a build file, and one conflicting edit to `CMakeLists.txt`
would block the whole swarm.

The cost is local, not CI. `CONFIGURE_DEPENDS` makes the build tool re-stat the
globbed directories on every invocation; with ~1300 files across three subtrees
that becomes noticeable in an edit-build loop. So there is an escape hatch that
changes nothing else:

```bash
python tools/gen_source_list.py          # writes cmake/spd_sources.cmake
cmake --preset linux-gcc -DSPD_EXPLICIT_SOURCES=ON
```

Both modes produce the same target. The option is off by default so that adding
a file keeps working with no ceremony — which is what matters while 20 workers
are landing code. Switch it on when the tree stops changing constantly.

`tools/check_scale.py` exists so this decision is revisited on evidence rather
than on somebody's impression that "the build feels slow".

## Not solved here

* **Header dependencies.** ~1300 `#include`s of `compat/*.h` recompile
  transitively. The include-hygiene rules in [LAYOUT.md](LAYOUT.md) (no
  `<iostream>`, forward declarations where possible) are the only defence, and
  they matter more from here on. A precompiled header for `src/compat/compat.h`
  is the next lever if build times become a real problem; it is not worth the
  complexity while the tree is still growing.
* **`unity` builds.** They would make CI faster and diagnostics much worse.
  Not acceptable here: CI *is* the compiler, and the error output is the
  product.
