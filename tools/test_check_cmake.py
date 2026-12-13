"""Fixtures for tools/check_cmake.py's paren scanner.

The bug this guards: stripping `#` comments BEFORE quoted strings truncates any
CMake string containing `#`, e.g.

    REGEX "^[ \\t]*#define[ \\t]+PICO_FLASH_SIZE_BYTES")

which dropped the closing paren and produced a phantom "unbalanced parentheses"
failure on correct CMake.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHECKER = ROOT / 'tools' / 'check_cmake.py'


def run(cmakes: dict[str, str]):
    """Run the checker against a minimal fake repo containing the given cmake."""
    import shutil
    with tempfile.TemporaryDirectory() as t:
        tmp = Path(t) / 'repo'
        (tmp / 'cmake').mkdir(parents=True)
        # Minimal real files the checker requires.
        (tmp / 'CMakeLists.txt').write_text(
            'cmake_minimum_required(VERSION 3.20)\n'
            'include(spd_options)\n'
            'include(spd_pico_import)\n'
            'project(x)\n'
            'include(spd_config)\n')
        for name, body in cmakes.items():
            (tmp / 'cmake' / name).write_text(body)
        # Satisfy the skeleton checks.
        (tmp / 'tools').mkdir()
        (tmp / 'src').mkdir()
        (tmp / 'src' / 'main_pc.cpp').write_text('')
        (tmp / 'src' / 'main_pico.cpp').write_text('')
        (tmp / 'src' / 'hal').mkdir(parents=True)
        (tmp / 'src' / 'hal' / 'hal.h').write_text('')
        (tmp / 'tests' / 'smoke').mkdir(parents=True)
        (tmp / 'tests' / 'smoke' / 'test_smoke.cpp').write_text('')
        (tmp / 'docs').mkdir()
        for d in ('BUILD.md', 'DETERMINISM.md', 'LAYOUT.md'):
            (tmp / 'docs' / d).write_text('')
        (tmp / 'tools' / 'README.md').write_text('')
        (tmp / 'assets').mkdir()
        (tmp / 'assets' / '.gitkeep').write_text('')
        for f in ('README.md', '.gitkeep', '.gitignore'):
            (tmp / f).write_text('')
        (tmp / 'CMakePresets.json').write_text('{"configurePresets": []}')
        (tmp / 'cmake' / 'spd_pico_import.cmake').write_text('')
        (tmp / 'cmake' / 'spd_pico.cmake').write_text(
            'target_compile_options(spd_core PUBLIC -fno-exceptions)\n')
        (tmp / 'cmake' / 'spd_options.cmake').write_text(
            'function(spd_assert_float_determinism)\nendfunction()\n')
        (tmp / 'cmake' / 'spd_config.cmake').write_text(
            'spd_assert_float_determinism()\n')
        (tmp / 'cmake' / 'spd_tests.cmake').write_text(
            'list(FILTER x EXCLUDE REGEX "test_")\n')
        (tmp / 'cmake' / 'anchor').mkdir()
        (tmp / 'cmake' / 'anchor' / 'hal_stub.cpp').write_text(
            '/* c */\n#include "hal/hal.h"\n')

        src = CHECKER.read_text(encoding='utf-8')
        src = src.replace(
            "ROOT = Path(__file__).resolve().parent.parent",
            f"ROOT = Path(r'{tmp}')")
        (tmp / '_c.py').write_text(src, encoding='utf-8')
        r = subprocess.run([sys.executable, str(tmp / '_c.py')],
                           capture_output=True, text=True)
        return r.returncode, r.stdout + r.stderr


CASES = [
    ('hash inside a quoted string is not a comment',
     {'z_hash.cmake':
      'file(STRINGS x _l REGEX "^[ \\t]*#define[ \\t]+PICO_FLASH_SIZE_BYTES")\n'},
     0, None),
    ('double-hash in a string',
     {'z_dhash.cmake': 'message(STATUS "a ## b (c)")\n'}, 0, None),
    ('real unbalanced paren IS caught',
     {'z_bad.cmake': 'if(TRUE\n  message(STATUS "x")\nendif()\n'},
     1, 'unbalanced parentheses'),
    ('escaped quote inside a string',
     {'z_esc.cmake': 'message(STATUS "he said \\"hi (#)\\" ok")\n'}, 0, None),
]


def main():
    failures = 0
    for name, cmakes, want, want_text in CASES:
        code, out = run(cmakes)
        ok = (code == want) and (want_text is None or want_text in out)
        print(f"{'PASS' if ok else 'FAIL'}  {name}")
        if not ok:
            failures += 1
            print(f"      exit={code} want={want}")
            print('      ' + out.strip().replace('\n', '\n      ')[:500])
    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print(f"all {len(CASES)} paren-scanner cases behaved as expected")
    return 0


if __name__ == '__main__':
    sys.exit(main())
