#!/usr/bin/env python3
"""Catch C++ name-shadowing bugs that Java translation creates mechanically.

Why this exists
---------------
Translating Java to C++ by keeping Java names produces a specific, recurring
class of error that Java cannot have:

    float GameMath::speed(float speed, float acc) {
        return speed(speed, acc, elapsed);   // Java-legal, C++-illegal
    }

In Java the call is `GameMath.speed(...)`, always qualified, so a parameter
named `speed` is harmless. In C++ the parameter shadows the member function and
the call parses as "call a float", giving:

    error: 'speed' cannot be used as a function

Real failure this caught (GameMath.cpp:32). The same shape will recur wherever a
Java method's parameter shares the method's own name, which is common in this
codebase: `speed`, `scale`, `offset`, `rotate`, `set`, `add`, `get`.

What it checks
--------------
For every `T Class::method(...)` definition in src/game and src/compat, if a
parameter name equals the method name AND the body contains a call to that name,
report it. That is the exact pattern; anything looser produces noise and this
project has already learned what a noisy checker costs.

Deliberately NOT checked (would be noise):
  - a parameter shadowing a *different* method (legal, harmless, common)
  - a local variable shadowing a member function it never calls
  - qualified calls like `Class::method(...)`, which are already correct

Exit 0 clean, 1 on findings. Run in static-checks so a worker finds out in 2 s
rather than after a 4-minute CI round trip.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOTS = ["src/game", "src/compat", "src/hal"]

# `float GameMath::speed(float speed, float acc, float elapsed) {`
DEF_RE = re.compile(
    r"^\s*(?:[A-Za-z_][\w:<>,\s\*&]*?)\s+"      # return type
    r"([A-Za-z_]\w*)::([A-Za-z_]\w*)\s*"          # Class::method
    r"\(([^)]*)\)\s*\{?\s*$"
)
PARAM_RE = re.compile(r"([A-Za-z_]\w*)\s*(?:=[^,]*)?$")


def param_names(param_list: str) -> list[str]:
    """Best-effort parameter names from a Java-style parameter list.

    Handles `float speed`, `const Foo& f`, `int a, int b`, and default args.
    Returns [] for `void` / empty.
    """
    s = param_list.strip()
    if not s or s == "void":
        return []
    names: list[str] = []
    depth = 0
    cur = []
    for ch in s:
        if ch in "<([":
            depth += 1
        elif ch in ">)]":
            depth -= 1
        if ch == "," and depth == 0:
            names.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    names.append("".join(cur))

    out: list[str] = []
    for n in names:
        n = n.split("=")[0].strip()
        # drop trailing array brackets
        n = re.sub(r"\[\s*\]$", "", n).strip()
        if not n:
            continue
        m = re.search(r"([A-Za-z_]\w*)\s*$", n)
        if m:
            out.append(m.group(1))
    return out


def scan_file(path: Path) -> list[tuple[int, str, str]]:
    """Return (line_no, method, param) for each shadowing hazard found."""
    try:
        text = path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return []

    lines = text.splitlines()
    findings: list[tuple[int, str, str]] = []

    for i, line in enumerate(lines):
        if "//" in line:
            line = line[: line.index("//")]
        m = DEF_RE.match(line)
        if not m:
            continue
        cls, method, params = m.group(1), m.group(2), m.group(3)
        pnames = param_names(params)
        if method not in pnames:
            continue

        # Collect the body by brace matching from the definition line.
        body: list[str] = []
        depth = 0
        started = False
        j = i
        while j < len(lines):
            ln = lines[j]
            body.append(ln)
            depth += ln.count("{") - ln.count("}")
            if "{" in ln:
                started = True
            if started and depth <= 0:
                break
            j += 1
            if j > i + 200:          # guard against a malformed file
                break

        # Look for an *unqualified* call to the method name anywhere in the body
        # AFTER the definition line. `Class::method(` and `x.method(` are fine;
        # a bare `method(` where a parameter shadows it is the bug.
        rest = "\n".join(body[1:]) if len(body) > 1 else ""
        call_re = re.compile(r"(?<![\w:.>])" + re.escape(method) + r"\s*\(")
        if call_re.search(rest):
            findings.append((i + 1, method, method))

    return findings


def main() -> int:
    root = Path(__file__).resolve().parent.parent
    total = 0
    problems = 0
    for rel in ROOTS:
        base = root / rel
        if not base.exists():
            continue
        for path in sorted(base.rglob("*")):
            if path.suffix not in (".cpp", ".cc", ".h", ".hpp"):
                continue
            total += 1
            for line_no, method, param in scan_file(path):
                rel_path = path.relative_to(root).as_posix()
                print(
                    f"FAIL {rel_path}:{line_no}: parameter '{param}' shadows "
                    f"method '{method}', and the body calls it unqualified.\n"
                    f"      Java qualifies it as Class.{method}(...); in C++ the "
                    f"parameter wins.\n"
                    f"      Fix: rename the parameter (e.g. '{param}_') or "
                    f"qualify the call as {method}(...)->Class::{method}(...)."
                )
                problems += 1

    if problems:
        print(f"\n{problems} shadowing hazard(s) in {total} file(s)")
        return 1
    print(f"OK no parameter/method shadowing in {total} file(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
