#!/usr/bin/env python3
"""Catch shell dead code in CI workflow `run:` blocks.

Why this exists
---------------
A real regression: the artifact-collection step had

    exit 0
    BIN="build/.../spd_pc"
    if [ -x "$BIN" ]; then cp -f "$BIN" out/pc/spd_pc; fi

so the binary was never copied, `pc/spd_pc` was never published, and every run
looked like a failed build. The workflow was syntactically valid, all the
existing checkers passed, and the symptom was indistinguishable from a compile
failure - which sent the investigation in the wrong direction for several
rounds.

The rule
--------
Within a single `run:` block, an unconditional `exit 0` (or `exit 1`) at the
start of a line makes every following non-comment command unreachable, unless
the exit is inside a conditional/subshell/function scope that closes before the
remaining commands.

Deliberately conservative: it only flags commands that are at the same brace /
indent scope as the exit, and it ignores lines inside `if`/`for`/`while`/
`case` bodies and function definitions by tracking brace and keyword depth.
False positives are worse than a missed case here, because a noisy checker gets
disabled.

Exit 0 clean, 1 on findings.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

WORKFLOWS = [".github/workflows/pc.yml", ".github/workflows/pico.yml"]

EXIT_RE = re.compile(r"^exit\s+(?P<code>\d+)\s*$")
# A single line can both open and close a block: `if [ x ]; then y; fi`.
# So count openers and closers separately per line rather than treating a line
# as "opening" or "closing".
OPENER_RE = re.compile(r"\b(if|for|while|until|case)\b|\bdo\b|\{")
CLOSER_RE = re.compile(r"\bfi\b|\bdone\b|\besac\b|\}")

SKIP_RE = re.compile(r"^\s*(#|$)")


def extract_run_blocks(yml_text: str):
    """Yield (start_line_no, list_of_body_lines) for each `run: |` block.

    Indentation-based, which is how YAML block scalars work. Good enough for
    these workflow files; this is a linter, not a YAML parser.
    """
    lines = yml_text.splitlines()
    i = 0
    while i < len(lines):
        line = lines[i]
        m = re.match(r"^(\s*)run:\s*[|>]\s*$", line)
        if not m:
            i += 1
            continue
        base_indent = len(m.group(1))
        body = []
        start = i + 1
        j = i + 1
        while j < len(lines):
            nxt = lines[j]
            if nxt.strip() == "":
                body.append(nxt)
                j += 1
                continue
            indent = len(nxt) - len(nxt.lstrip())
            if indent <= base_indent:
                break
            body.append(nxt)
            j += 1
        yield start, body
        i = j


def find_dead_code(body: list[str], start_line: int) -> list[tuple[int, int, str]]:
    """Return (line_no, exit_code, first_dead_command) findings."""
    findings: list[tuple[int, int, str]] = []
    depth = 0
    exit_at = None   # (line index, code) when depth==0
    for k, raw in enumerate(body):
        if SKIP_RE.match(raw):
            continue
        stripped = raw.strip()

        # A top-level `exit N` makes everything after it in this step dead.
        if exit_at is None and depth == 0:
            m = EXIT_RE.match(stripped)
            if m:
                exit_at = (k, int(m.group("code")))
                continue

        # Count openers/closers on the same line independently, so a one-line
        # `if ...; then ...; fi` nets to zero. Matching `fi` only at line start
        # was the bug that made this checker blind to the real regression.
        opens = len(OPENER_RE.findall(stripped))
        closes = len(CLOSER_RE.findall(stripped))
        depth = max(0, depth + opens - closes)

        if exit_at is not None and k > exit_at[0] and depth == 0:
            findings.append((start_line + k, exit_at[1], stripped))
            break

    return findings


def main() -> int:
    root = Path(__file__).resolve().parent.parent
    problems = 0
    checked = 0

    for rel in WORKFLOWS:
        path = root / rel
        if not path.exists():
            continue
        text = path.read_text(encoding="utf-8")
        for start, body in extract_run_blocks(text):
            checked += 1
            for line_no, code, cmd in find_dead_code(body, start):
                print(
                    f"FAIL {rel}:{line_no}: unreachable command after "
                    f"`exit {code}` at the same scope.\n"
                    f"      exit {code} short-circuits the rest of this step, so "
                    f"this command never runs:\n"
                    f"        {cmd}\n"
                    f"      This is how pc/spd_pc stopped being published: the "
                    f"copy came after an `exit 0`."
                )
                problems += 1

    if problems:
        print(f"\n{problems} dead-code hazard(s) across {checked} run block(s)")
        return 1
    print(f"OK no dead code after unconditional exit in {checked} run block(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
