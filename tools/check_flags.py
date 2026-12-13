#!/usr/bin/env python3
"""Assert that no non-deterministic float flag reaches the compiler.

This is a SEMANTIC check, not a grep over source. It reads the compile commands
CMake actually generated and rejects any command line that contains a
non-deterministic float flag, so it sees flags injected by a toolchain file, an
INTERFACE property or a cache variable - none of which a source grep can catch.
It also cannot false-positive on prose, which two earlier CI runs did.

Token parsing, not regex-over-the-line
    A flag inside a preprocessor define is prose, not a flag:
        cc -O2 -DMSG="never use -Ofast" -c a.cpp
    and a flag at the end of a command may be followed by `)` or a quote:
        cmake -DCMAKE_CXX_FLAGS=-ffast-math
    Both defeat a single regex, in opposite directions. So the command is
    tokenised with shlex and each token is classified:
      * starts with -D / /D  -> a define, skip it entirely
      * the token IS a forbidden flag, or starts with one followed by `=`
        -> a real violation
    This was found by tools/test_checkers_bite.py, which caught the previous
    pattern silently missing `target_compile_options(x PRIVATE -ffast-math)`.

Usage
    cmake --preset ci-linux -DSPD_PC=OFF
    python tools/check_flags.py build/ci-linux/compile_commands.json
    python tools/check_flags.py --ninja build/ci-linux      # flags.make fallback

Exit code 0 = clean, 1 = a forbidden flag is actually passed to the compiler.
"""

from __future__ import annotations

import json
import re
import shlex
import sys
from pathlib import Path

FORBIDDEN = {
    '-ffast-math', '-Ofast', '-ffinite-math-only',
    '-funsafe-math-optimizations', '-fassociative-math', '-freciprocal-math',
    '-fno-signed-zeros', '-mfast-fp', '/fp:fast',
}

# Flags we require to be present, to prove the determinism settings survived.
REQUIRED = ('-ffp-contract=off',)


def tokenise(command: str) -> list[str]:
    """Split a command line into words, tolerating unbalanced quotes."""
    try:
        return shlex.split(command)
    except ValueError:
        # Unbalanced quote (common in hand-written CI lines): fall back to a
        # whitespace split. Missing a violation is worse than over-reporting.
        return command.split()


def violation_in(tokens: list[str]) -> str | None:
    """Return the offending flag, or None."""
    for tok in tokens:
        # A preprocessor define is a string; flags inside it are prose.
        if tok.startswith(('-D', '/D', '-U', '/U')):
            continue
        # Strip surrounding quotes left by the shell.
        bare = tok.strip('\'"')
        if bare in FORBIDDEN:
            return bare
        # -Ofast=... / -ffast-math=... style
        head = bare.split('=', 1)[0]
        if head in FORBIDDEN:
            return head
    return None


def requires_contract_flag(file: str) -> bool:
    """Whether -ffp-contract=off is meaningful for this source file.

    Assembly has no floating-point expressions to contract, and vendored SDK
    sources are not built with our determinism contract. Forbidden flags are
    still checked for every command; this only gates the REQUIRED flag.
    """
    normalised = file.replace('\\', '/')
    if 'third_party/' in normalised or 'pico-sdk/' in normalised:
        return False
    return Path(normalised).suffix.lower() not in {'.s', '.asm'}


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
        cmd = entry.get('command') or ' '.join(entry.get('arguments', []))
        if not cmd:
            continue
        checked += 1
        f = entry.get('file', '?')
        bad = violation_in(tokenise(cmd))
        if bad:
            hits.append((f, bad))
        elif '-ffp-contract=off' not in cmd and requires_contract_flag(f):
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
        for line in text.splitlines():
            bad = violation_in(tokenise(line))
            if bad:
                hits.append((f, bad))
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
