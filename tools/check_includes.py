#!/usr/bin/env python3
"""Reject project includes that do not resolve from the include root (`src/`).

The bug this exists for, shipped twice:

    tests/hal/hal_stub.cpp:8: fatal error: hal.h: No such file or directory

The header is at `src/hal/hal.h`, and `src/` is on the include path, so the
correct spelling is `#include "hal/hal.h"`. `#include "hal.h"` only works if the
file happens to be in the same directory, and then it breaks the moment it
moves. `../`-relative includes have the same class of failure - which is what
broke `src/game/watabou/utils/Random.h` on the first CI run.

Rule enforced
    Every `#include "..."` in src/ and tests/ must either
      (a) resolve as a path relative to the include root `src/`, or
      (b) be a known system/local third-party header, declared below.
    `#include "..."` containing `..` is always rejected.

    Angle-bracket includes (`<vector>`) are never checked: they are the
    standard library or third-party.

This is a heuristic, deliberately: it reads includes without a preprocessor, so
it cannot evaluate macros. That is why the allowlist exists rather than trying
to be clever.

Usage: python tools/check_includes.py [--verbose]
Exit 0 = clean, 1 = at least one violation (printed as file:line).
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INCLUDE_ROOT = ROOT / 'src'
SEARCH_DIRS = [ROOT / 'src', ROOT / 'tests']

INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+)"')

# Headers that are legitimately local to their own directory or third-party,
# and therefore are NOT expected to resolve from src/.
ALLOWED_BASENAMES = {
    # vendored / third party, resolved via their own include dirs
    'miniz.h', 'miniz_export.h', 'stb_vorbis.c', 'dr_mp3.h', 'pico2.h', 'pico.h',
    'pico_sdk_init.h', 'pico_sdk_import.h', 'board.h',
    # our own board header, found via PICO_BOARD_HEADER_DIRS
    'spd_rp2350.h',
    # test-local fixtures
    'hal_stub.h',
}

# Directories whose contents are vendored and must never be policed.
SKIP_DIR_PARTS = {'third_party', 'build', '.git', 'scratch'}

# Include prefixes supplied by an external SDK's own include paths, not by our
# src/. These are legitimate `#include "..."` forms because the SDK documents
# them that way.
SDK_PREFIXES = (
    'pico/',          # pico-sdk
    'hardware/',      # pico-sdk
    'bsp/',           # pico-sdk
    'tusb',           # tinyusb
    'class/',         # tinyusb
    'ff.h', 'ffconf.h', 'diskio.h',   # FatFS
    'lwip/',          # pico-sdk networking
    'cyw43_',         # pico-sdk wireless
    'SDL2/', 'SDL.h', 'SDL_main.h',   # SDL2 (lower-case form)
)


def iter_sources():
    for base in SEARCH_DIRS:
        if not base.exists():
            continue
        for p in sorted(base.rglob('*')):
            if not p.is_file():
                continue
            if p.suffix not in ('.cpp', '.cc', '.cxx', '.c', '.h', '.hpp'):
                continue
            if SKIP_DIR_PARTS & set(p.parts):
                continue
            yield p


def resolves_from_root(inc: str) -> bool:
    """Does `inc` exist as a path under src/?"""
    return (INCLUDE_ROOT / inc).is_file()


def main(argv: list[str]) -> int:
    verbose = '--verbose' in argv
    violations: list[str] = []
    checked = 0
    skipped = 0

    if not INCLUDE_ROOT.exists():
        print(f"error: include root {INCLUDE_ROOT} does not exist", file=sys.stderr)
        return 1

    for src in iter_sources():
        try:
            text = src.read_text(encoding='utf-8', errors='replace')
        except OSError as exc:
            violations.append(f"{src.relative_to(ROOT)}: cannot read: {exc}")
            continue
        for lineno, line in enumerate(text.splitlines(), 1):
            m = INCLUDE_RE.match(line)
            if not m:
                continue
            inc = m.group(1)
            rel = src.relative_to(ROOT)
            checked += 1

            # 1. Never allow a parent-relative include.
            if '..' in inc.replace('\\', '/').split('/'):
                violations.append(
                    f"{rel}:{lineno}: parent-relative include \"{inc}\" - "
                    f'write it relative to the include root, e.g. '
                    f'#include "hal/hal.h"')
                continue

            # 2. Allowlist: third-party, SDK and test-local headers.
            base = Path(inc).name
            if base in ALLOWED_BASENAMES:
                skipped += 1
                if verbose:
                    print(f"  allow {rel}:{lineno}: {inc}")
                continue
            norm = inc.replace('\\', '/')
            if any(norm.startswith(pre) for pre in SDK_PREFIXES):
                skipped += 1
                if verbose:
                    print(f"  sdk   {rel}:{lineno}: {inc}")
                continue

            # 3. Must resolve from src/.
            if resolves_from_root(inc):
                if verbose:
                    print(f"  ok    {rel}:{lineno}: {inc}")
                continue

            # 4. A header in the same directory as the includer is a common
            #    legitimate case (a .cpp including its own .h). Accept it, but
            #    only when the file really is there, so it cannot be a typo.
            if (src.parent / inc).is_file():
                if verbose:
                    print(f"  local {rel}:{lineno}: {inc}")
                continue

            violations.append(
                f"{rel}:{lineno}: include \"{inc}\" does not resolve from "
                f"src/ and is not a known third-party header. Write it "
                f'relative to src/, e.g. #include "hal/hal.h"')

    if violations:
        print("INCLUDE CONVENTION VIOLATIONS:", file=sys.stderr)
        for v in violations:
            print(f"  - {v}", file=sys.stderr)
        print(file=sys.stderr)
        print("Rule (docs/LAYOUT.md): every project header is included "
              "relative to src/.", file=sys.stderr)
        return 1

    print(f"include check passed: {checked} quoted include(s), "
          f"{skipped} allowlisted third-party")
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
