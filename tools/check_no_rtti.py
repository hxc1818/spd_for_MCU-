#!/usr/bin/env python3
"""Forbid RTTI and exception constructs in a build that disables both.

Why this exists
---------------
Every target compiles with `-fno-exceptions -fno-rtti`. That is not a
preference: RP2350 has no unwinder worth the flash, and RTTI pulls in type_info
vtables for every polymorphic class.

The problem is that these constructs are the *natural* thing to reach for when
porting Java, and they fail differently on different targets:

    typeid(T).name()      // Java: T.class.getSimpleName(), eagerly written
    dynamic_cast<T*>(p)   // Java: (T)p, eagerly written
    throw SomeException() // Java: throw, eagerly written
    try { ... } catch     // Java: try/catch, eagerly written

If the flag is missing from one target (a new preset, a new CMake target, an
IDE's own compile_commands), the code compiles there and fails on the real
target — or worse, compiles everywhere and bloats the firmware. `-fno-rtti`
specifically turns `typeid`/`dynamic_cast` into a *compile* error only where the
flag is actually present, so "it built locally" is not evidence.

A worker already caught themselves writing `typeid(T).name()` into a diagnostic
message. That is the shape: it appears in error paths where you want a type
name, so it is easy to add and rarely exercised.

What it checks
--------------
  * `typeid` anywhere in src/ or tests/
  * `dynamic_cast` anywhere
  * `throw ` as a statement (not `throwJavaException`, not a comment)
  * `try {` / `catch (` blocks

Allowances:
  - comments and string literals are stripped first, so prose about RTTI is fine
    (this project has a lot of it, deliberately)
  - `throwJavaException` and similar project helpers are matched before `throw`
  - the pattern `noexcept` is not a throw

Exit 0 clean, 1 on findings.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOTS = ["src", "tests"]
EXTS = {".cpp", ".cc", ".h", ".hpp", ".c", ".cxx"}

# Matched against comment-stripped text.
FORBIDDEN = [
    (re.compile(r"\btypeid\b"), "typeid (RTTI is disabled with -fno-rtti)"),
    (re.compile(r"\bdynamic_cast\s*<"), "dynamic_cast (RTTI is disabled)"),
    (re.compile(r"(?<![\w.>])throw\s+(?!JavaException)\w"), "throw (exceptions are disabled)"),
    (re.compile(r"(?<![\w.>])throw\s*;"), "rethrow (exceptions are disabled)"),
    (re.compile(r"\btry\s*\{"), "try block (exceptions are disabled)"),
    (re.compile(r"\bcatch\s*\("), "catch clause (exceptions are disabled)"),
]

ALLOW_COMMENT = "spd-lint:allow-rtti"


def strip_code(line: str) -> str:
    """Remove // comments and string/char literal contents, keeping positions.

    Deliberately simple: this is a linter over files we control, and the goal is
    to not report prose. It does not need to handle every C++ corner.
    """
    out = []
    i = 0
    in_str = None
    while i < len(line):
        c = line[i]
        if in_str is not None:
            if c == "\\":
                i += 2
                out.append("  ")
                continue
            if c == in_str:
                in_str = None
            out.append(" ")
            i += 1
            continue
        if c in "\"'":
            in_str = c
            out.append(" ")
            i += 1
            continue
        if c == "/" and i + 1 < len(line) and line[i + 1] == "/":
            break
        out.append(c)
        i += 1
    return "".join(out)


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
                if ALLOW_COMMENT in raw:
                    continue
                code = strip_code(raw)
                if not code.strip():
                    continue
                for pattern, why in FORBIDDEN:
                    if pattern.search(code):
                        relp = path.relative_to(root).as_posix()
                        print(
                            f"FAIL {relp}:{idx}: {why}\n"
                            f"      {raw.strip()}\n"
                            f"      Port the Java construct differently: "
                            f"a registry/tag for type identity, explicit error "
                            f"codes instead of exceptions."
                        )
                        problems += 1
                        break

    if problems:
        print(f"\n{problems} RTTI/exception construct(s) in {files} file(s)")
        return 1
    print(f"OK no typeid/dynamic_cast/throw/try in {files} file(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
