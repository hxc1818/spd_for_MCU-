"""Prove the schema blind spot, then prove it is closed.

The bug that broke every pc CI run: `linux-gcc-explicit` was added to
`testPresets` with `binaryDir` and `cacheVariables`. Those are configure-preset
only fields. CMake refuses to parse the ENTIRE presets file when any entry is
invalid, so `cmake --preset ci-linux` died before compiling anything - and the
only symptom was "no binary".

`tools/check_cmake.py` was green on that input, because it only validated
*referential integrity* (`configurePreset` and `inherits` resolve) and never
*field conformance*. This test pins both halves:

  part 1 - the broken input must be REJECTED (by check_presets.py, and by
           check_cmake.py after the fix);
  part 2 - a valid file must still PASS, so this cannot be gamed by rejecting
           everything.
"""
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHECKERS = [ROOT / 'tools' / 'check_presets.py',
            ROOT / 'tools' / 'check_cmake.py']

BROKEN = {
    "version": 3,
    "configurePresets": [
        {"name": "base", "hidden": True,
         "binaryDir": "${sourceDir}/build/${presetName}"},
        {"name": "linux-gcc", "inherits": "base", "generator": "Ninja",
         "cacheVariables": {"CMAKE_BUILD_TYPE": "Debug"}},
    ],
    "buildPresets": [
        {"name": "linux-gcc", "configurePreset": "linux-gcc"},
    ],
    "testPresets": [
        {"name": "linux-gcc", "configurePreset": "linux-gcc"},
        # ---- the regression: configure-only fields in a test preset ----
        {"name": "linux-gcc-explicit", "configurePreset": "linux-gcc",
         "binaryDir": "${sourceDir}/build/x",
         "cacheVariables": {"SPD_EXPLICIT_SOURCES": "ON"}},
    ],
}

VALID = {
    "version": 3,
    "configurePresets": [
        {"name": "base", "hidden": True,
         "binaryDir": "${sourceDir}/build/${presetName}"},
        {"name": "linux-gcc", "inherits": "base", "generator": "Ninja",
         "cacheVariables": {"CMAKE_BUILD_TYPE": "Debug"}},
        {"name": "linux-gcc-explicit", "inherits": "linux-gcc",
         "binaryDir": "${sourceDir}/build/x",
         "cacheVariables": {"SPD_EXPLICIT_SOURCES": "ON"}},
    ],
    "buildPresets": [
        {"name": "linux-gcc", "configurePreset": "linux-gcc"},
        {"name": "linux-gcc-explicit", "configurePreset": "linux-gcc-explicit"},
    ],
    "testPresets": [
        {"name": "linux-gcc", "configurePreset": "linux-gcc"},
    ],
}


def make_tree(tmp: Path, presets: dict) -> Path:
    """Minimal repo satisfying check_cmake.py's other obligations."""
    repo = tmp / 'repo'
    (repo / 'cmake').mkdir(parents=True)
    (repo / 'src' / 'hal').mkdir(parents=True)
    (repo / 'tests' / 'smoke').mkdir(parents=True)
    (repo / 'docs').mkdir()
    (repo / 'tools').mkdir()
    (repo / 'assets').mkdir()
    (repo / 'cmake' / 'anchor').mkdir()

    (repo / 'CMakeLists.txt').write_text(
        'cmake_minimum_required(VERSION 3.20)\n'
        'include(spd_options)\n'
        'include(spd_pico_import)\n'
        'project(x)\n'
        'include(spd_config)\n')
    for name in ('spd_options.cmake', 'spd_pico_import.cmake'):
        (repo / 'cmake' / name).write_text('')
    (repo / 'cmake' / 'spd_pico.cmake').write_text(
        'target_compile_options(spd_core PUBLIC -fno-exceptions)\n')
    (repo / 'cmake' / 'spd_options.cmake').write_text(
        'function(spd_assert_float_determinism)\nendfunction()\n')
    (repo / 'cmake' / 'spd_config.cmake').write_text(
        'spd_assert_float_determinism()\n')
    (repo / 'cmake' / 'spd_tests.cmake').write_text(
        'list(FILTER x EXCLUDE REGEX "test_")\n')
    (repo / 'cmake' / 'anchor' / 'hal_stub.cpp').write_text(
        '#include "hal/hal.h"\n')
    for rel in ('src/main_pc.cpp', 'src/main_pico.cpp', 'src/hal/hal.h',
                'tests/smoke/test_smoke.cpp', 'README.md', '.gitignore',
                'docs/BUILD.md', 'docs/DETERMINISM.md', 'docs/LAYOUT.md',
                'tools/README.md'):
        (repo / rel).write_text('')
    (repo / 'assets' / '.gitkeep').write_text('')
    (repo / 'CMakePresets.json').write_text(json.dumps(presets, indent=2))
    return repo


def run_checker(checker: Path, repo: Path):
    """Run a checker as if ROOT were this repo (they compute ROOT from __file__)."""
    target_dir = repo / 'tools'
    target = target_dir / checker.name
    shutil.copy2(checker, target)
    r = subprocess.run([sys.executable, str(target)],
                       capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def main() -> int:
    failures = 0

    for checker in CHECKERS:
        if not checker.exists():
            print(f"SKIP  {checker.name} (absent)")
            continue

        # part 1: the regression must be rejected
        with tempfile.TemporaryDirectory() as t:
            repo = make_tree(Path(t), BROKEN)
            code, out = run_checker(checker, repo)
            ok = code != 0
            print(f"{'PASS' if ok else 'FAIL'}  {checker.name} rejects "
                  f"binaryDir in testPresets")
            if not ok:
                failures += 1
                print('      checker said:')
                print('      ' + out.strip().replace('\n', '\n      ')[:600])

        # part 2: valid input must pass (no "reject everything" cheat)
        with tempfile.TemporaryDirectory() as t:
            repo = make_tree(Path(t), VALID)
            code, out = run_checker(checker, repo)
            ok = code == 0
            print(f"{'PASS' if ok else 'FAIL'}  {checker.name} accepts a valid "
                  f"presets file")
            if not ok:
                failures += 1
                print('      checker said:')
                print('      ' + out.strip().replace('\n', '\n      ')[:600])

    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print("all preset-schema cases behaved as expected")
    return 0


if __name__ == '__main__':
    sys.exit(main())
