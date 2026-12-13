#!/usr/bin/env python3
"""Catch Python-style `#` comments in C/C++ sources.

Why this exists
---------------
`tests/smoke/test_smoke.cpp` began with:

    # Smoke test for the build skeleton.
    #
    # Lives here so that `ctest` is never empty: ...

Those are Python comments in a C++ file. The compiler reads `#Smoke` as a
preprocessing directive and says:

    error: invalid preprocessing directive #Smoke

It sat undetected for many rounds because `spd_tests` was never compiled: the
CI gate failed before reaching it. A file that has never been compiled is not a
file you can trust, and this is the cheapest possible guard against the
specific mistake of writing prose with the wrong comment marker.

What counts as valid after `#`
------------------------------
Preprocessor directives, and only those. Anything else is almost certainly a
comment written by someone thinking in Python, Ruby, shell or YAML - all of
which this project also uses, so the mistake is easy to make.

Exit 0 clean, 1 on findings.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOTS = ["src", "tests"]
EXTS = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl"}

# Directives that may follow `#`. Anything else is flagged.
DIRECTIVES = {
    "include", "define", "undef", "if", "ifdef", "ifndef", "elif", "else",
    "endif", "pragma", "error", "warning", "line", "import", "using",
    # `#` alone on a line is legal (a null directive).
    "",
}

DIRECTIVE_RE = re.compile(r"^\s*#\s*([A-Za-z_]*)")


def main() -> int:
    root = Path(__file__).resolve().parent.parent
    problems = 0
    files = 0

    for rel in ROOTS:
        base = root / rel
        if not base.exists():
            continue
        for path in sorted(base.rglob("*")):
            if path.suffix not in EXTS:
                continue
            files += 1
            try:
                text = path.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            for idx, raw in enumerate(text.splitlines(), 1):
                if not raw.lstrip().startswith("#"):
                    continue
                m = DIRECTIVE_RE.match(raw)
                if not m:
                    continue
                word = m.group(1)
                if word in DIRECTIVES:
                    continue
                relp = path.relative_to(root).as_posix()
                print(
                    f"FAIL {relp}:{idx}: '#' followed by {word!r} is not a "
                    f"preprocessor directive.\n"
                    f"      {raw.strip()}\n"
                    f"      This is almost certainly a Python/shell-style "
                    f"comment. Use '//' or '/* */'."
                )
                problems += 1

    if problems:
        print(f"\n{problems} invalid preprocessor directive(s) in {files} file(s)")
        return 1
    print(f"OK no Python-style '#' comments in {files} C/C++ file(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
