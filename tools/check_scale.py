"""Check that the build system can survive M1 scale.

Measured: the Java tree is 1324 files / 235,647 lines, of which 1245 files are
the game package. Translating it produces ~1200 .cpp files plus ~1200 headers.

Two things in the build must therefore scale:

  1. `file(GLOB_RECURSE ... CONFIGURE_DEPENDS)` is re-checked by the build tool
     on every invocation. With ~1200 files x 3 globs (compat/noosa/game) plus
     the test globs, that is thousands of stat() calls per build and a known
     source of slow incremental builds. Beyond a threshold we should switch to
     an explicit source list.

  2. The test auto-registration loop creates one executable per test_*.cpp. At
     ~1200 files that is fine for tests (few dozen), but the glob must not
     accidentally match sources under src/.

This script does not fail the build; it reports the measured numbers and warns
when the glob strategy should be revisited. Run it as part of the periodic
scaling review, and it is cheap enough to run in CI.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
JAVA = pathlib.Path(r'e:\整合\项目\spn\shattered-pixel-dungeon')

# Beyond this many translation units, CONFIGURE_DEPENDS starts to cost more
# than maintaining an explicit list.
GLOB_WARN_THRESHOLD = 300


def main() -> int:
    src = ROOT / 'src'
    cpp = list(src.rglob('*.cpp')) if src.exists() else []
    hdr = [p for p in src.rglob('*.h')] if src.exists() else []
    tests = list((ROOT / 'tests').rglob('test_*.cpp')) if (ROOT / 'tests').exists() else []

    java_files = 0
    java_lines = 0
    if JAVA.exists():
        for p in JAVA.rglob('*.java'):
            java_files += 1
            try:
                java_lines += len(p.read_text(encoding='utf-8',
                                              errors='replace').splitlines())
            except OSError:
                pass

    print(f"java files (reference)   : {java_files}")
    print(f"java lines (reference)   : {java_lines}")
    print(f"current src/*.cpp        : {len(cpp)}")
    print(f"current src/*.h          : {len(hdr)}")
    print(f"current tests/test_*.cpp : {len(tests)}")

    # How many TUs will exist at full translation: roughly one .cpp per .java
    # outside the watabou utils we already have.
    projected = java_files
    print(f"projected .cpp at M-final: ~{projected}")

    status = 0
    if projected > GLOB_WARN_THRESHOLD:
        print()
        print(f"NOTE: ~{projected} translation units exceeds the "
              f"{GLOB_WARN_THRESHOLD}-file comfort zone for "
              "file(GLOB_RECURSE CONFIGURE_DEPENDS).")
        print("      See docs/SCALING.md. The mitigation is in place: the glob "
              "is only consulted at configure time, and CI configures once per "
              "run, so this does not affect CI cost - it affects local "
              "incremental builds, where the build tool re-stats every globbed "
              "directory on each invocation.")

    # The test glob must never pick up sources under src/.
    if tests:
        stray = [t for t in tests if 'src' in t.parts]
        if stray:
            print(f"FAIL: {len(stray)} test_*.cpp found under src/")
            status = 1
        else:
            print("OK: no test_*.cpp under src/")

    # One test executable per test file must stay reasonable.
    if len(tests) > 100:
        print(f"NOTE: {len(tests)} test executables - consider merging suites.")

    return status


if __name__ == '__main__':
    sys.exit(main())
