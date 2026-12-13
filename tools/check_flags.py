#!/usr/bin/env python3
"""Assert that no non-deterministic float flag reaches the compiler.

This is a SEMANTIC check, not a grep over source. It reads the compile commands
CMake actually generated and rejects any command line that contains a
non-deterministic float flag, so it sees flags injected by a toolchain file, an
INTERFACE property or a cache variable - none of which a source grep can catch.
It also cannot false-positive on prose, which two earlier CI runs did.

Usage
    cmake --preset ci-linux -DSPD_PC=OFF
    python tools/check_flags.py build/ci-linux/compile_commands.json
    python tools/check_flags.py --ninja build/ci-linux      # flags.make fallback

Exit code 0 = clean, 1 = a forbidden flag is actually passed to the compiler.
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

# Matched against a whole command line, as a flag token.
FORBIDDEN = re.compile(
    r'(?:^|\s)(-ffast-math|-Ofast|-ffinite-math-only'
    r'|-funsafe-math-optimizations|-fassociative-math|-freciprocal-math'
    r'|-fno-signed-zeros|-mfast-fp|/fp:fast)(?=\s|$)'
)

# Flags we require to be present, to prove the determinism settings survived.
REQUIRED = ('-ffp-contract=off',)


def check_compile_commands(path: Path) -> int:
    try:
        entries = json.loads(path.read_text(encoding='utf-8'))
    except json.JSONDecodeError as exc:
        print(f"error: {path} is not valid JSON: {exc}", file=sys.stderr)
        return 1

    hits: list[tuple[str, str]] = []
    checked = 0
    missing_contract: list[str] = []

    for entry in entries:
        # `command` is present when the generator used the simple format;
        # `arguments` when it used the list format. Handle both.
        cmd = entry.get('command') or ' '.join(entry.get('arguments', []))
        if not cmd:
            continue
        checked += 1
        f = entry.get('file', '?')
        m = FORBIDDEN.search(cmd)
        if m:
            hits.append((f, m.group(1)))
        elif '-ffp-contract=off' not in cmd and 'third_party/' not in f:
            missing_contract.append(f)

    if checked == 0:
        print(f"error: no compile commands found in {path}", file=sys.stderr)
        return 1

    if hits:
        print("::error::non-deterministic float flag reaches the compiler:",
              file=sys.stderr)
        for f, flag in hits:
            print(f"  {flag}  <-  {f}", file=sys.stderr)
        return 1

    if missing_contract:
        print("::error::-ffp-contract=off missing from these compile commands "
              "(FMA contraction differs per CPU):", file=sys.stderr)
        for f in missing_contract[:20]:
            print(f"  {f}", file=sys.stderr)
        return 1

    print(f"compile commands clean: {checked} commands, no forbidden float flags, "
          f"all have {'/'.join(REQUIRED)}")
    return 0


def check_flags_make(build_dir: Path) -> int:
    """Fallback for generators that do not emit compile_commands.json."""
    files = sorted(build_dir.glob('CMakeFiles/**/flags.make'))
    if not files:
        print(f"error: no flags.make under {build_dir}", file=sys.stderr)
        return 1
    hits: list[tuple[Path, str]] = []
    for f in files:
        text = f.read_text(encoding='utf-8', errors='replace')
        for m in FORBIDDEN.finditer(text):
            hits.append((f, m.group(1)))
    if hits:
        print("::error::non-deterministic float flag reaches the compiler:",
              file=sys.stderr)
        for f, flag in hits:
            print(f"  {flag}  <-  {f}", file=sys.stderr)
        return 1
    print(f"flags.make clean: {len(files)} files, no forbidden float flags")
    return 0


def main(argv: list[str]) -> int:
    if len(argv) == 2:
        return check_compile_commands(Path(argv[1]))
    if len(argv) == 3 and argv[1] == '--ninja':
        return check_flags_make(Path(argv[2]))
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
