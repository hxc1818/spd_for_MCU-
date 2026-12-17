#!/usr/bin/env python3
"""Catch multi-draw RNG expressions whose draw order C++ does not fix.

Why this exists
---------------
``Random`` (com.watabou.utils.Random) wraps one shared java.util.Random, a
48-bit LCG: every draw advances the same stream, so the *order* of draws is
part of the game state. Java evaluates operands and arguments left to right,
so ``Random.Int(a) + Random.Int(b) * w`` always draws a then b. C++ leaves the
evaluation order of ``+`` operands -- and of function arguments -- unspecified:
gcc may draw b first and clang a. Same source, different RNG stream, different
dungeon. That is the gcc-vs-clang painters golden divergence wave45 chased.

What it checks
--------------
Every full-expression in the scanned tree that contains two or more Random
draw calls with no sequencing construct between them::

    int x = Random::Int(3) + Random::Int(4);            # hazard
    speed.polar(Random::Float(pi), Random::Float(8));   # hazard
    if (Random::Int(3) == 0 && Random::Int(8) > n)      # ok: && sequences
    int v[] = {Random::Int(3), Random::Int(4)};         # ok: braced list
    x = c ? Random::Int(3) : Random::Int(4);            # ok: one branch only
    Random::Int(Random::Int(5));                        # ok: inner runs first

The draw entry points are the public methods of Random that consume numbers.
Inside Random's own implementation (``com/watabou/utils/Random.{h,cpp}``) the
member functions are called unqualified (``Float() + Float()``), so bare calls
count there too.

Deliberately conservative:
  * Only syntactic draw calls count. A helper that draws internally is one
    call site; its body is checked where it is written.
  * ``&&``, ``||``, ternary ``? :`` and a comma at statement level or in a
    braced initializer list are treated as sequencing. A sequencing operator
    buried inside one argument of a multi-argument call can still hide an
    unordered pair; catching the common shapes is what this checker is for.
  * Preprocessor directives and raw string literals are not modelled.

A line carrying ``// rng-order: ok`` suppresses a finding whose draws span it.

Exit 0 clean, 1 on findings. Run from anywhere; paths default to src/.
"""
from __future__ import annotations

import bisect
import re
import sys
from pathlib import Path

ROOTS = ["src"]
SOURCE_SUFFIXES = {".cpp", ".cc", ".h", ".hpp"}

# Every public Random method that consumes at least one number from the
# shared generator. NormalIntRange/InvNormalIntRange draw twice internally but
# in a fixed order of their own; as a call site each counts as one draw group.
DRAW_METHODS = (
    "Float", "NormalFloat",
    "Int", "IntRange", "NormalIntRange", "InvNormalIntRange",
    "Long",
    "chances", "index", "oneOf", "element", "shuffle",
)
DRAW_ALT = "|".join(DRAW_METHODS)

QUALIFIED_DRAW_RE = re.compile(r"\bRandom\s*::\s*(" + DRAW_ALT + r")\s*\(")
# Inside Random's own member functions the calls are unqualified. The
# lookbehind keeps `Random::Long(` (a definition) from matching twice.
BARE_DRAW_RE = re.compile(r"(?<![\w:.>])(" + DRAW_ALT + r")\s*\(")

CONTROL_KEYWORDS = {"if", "while", "for", "switch"}
SUPPRESS = "rng-order: ok"


# ---------------------------------------------------------------------------
# Lexing helpers
# ---------------------------------------------------------------------------

def mask_non_code(text: str) -> str:
    """Blank comments and string/char literal contents, preserving offsets.

    Same length as the input, newlines kept, so offsets in the masked text map
    straight back to the original for line numbers.
    """
    out = list(text)
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n and text[i + 1] == "/":
            j = text.find("\n", i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = " "
            i = j
        elif c == "/" and i + 1 < n and text[i + 1] == "*":
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        elif c in "\"'":
            quote = c
            j = i + 1
            while j < n:
                if text[j] == "\\":
                    j += 2
                    continue
                if text[j] == quote:
                    j += 1
                    break
                j += 1
            for k in range(i + 1, max(i + 1, j - 1)):
                if out[k] != "\n":
                    out[k] = " "
            i = j
        else:
            i += 1
    return "".join(out)


def statements(masked: str):
    """Yield (start, end) spans of full-expression-sized units.

    Boundaries are where C++ guarantees a full-expression ends:
      * a `;` at statement level or directly inside a brace block,
      * a `;` inside an if/while/for/switch header (each is its own unit),
      * the `)` that closes such a header (the controlled statement starts
        a new unit),
      * a block `{` / `}` (a function body, lambda body, class body ...).
    A braced initializer list inside parentheses is *not* a block and stays
    part of its enclosing expression.
    """
    stack: list[tuple[str, int, bool]] = []  # (kind, offset, is_control_header)
    words = ["", ""]
    start = 0
    i, n = 0, len(masked)

    def top_is_block() -> bool:
        return not stack or stack[-1][0] == "{"

    while i < n:
        c = masked[i]
        if c.isalpha() or c == "_":
            j = i
            while j < n and (masked[j].isalnum() or masked[j] == "_"):
                j += 1
            words = [words[1], masked[i:j]]
            i = j
            continue
        if c == "(":
            is_control = words[1] in CONTROL_KEYWORDS or (
                words[1] == "constexpr" and words[0] == "if")
            stack.append(("(", i, is_control))
        elif c == "[":
            stack.append(("[", i, False))
        elif c == "{":
            boundary = top_is_block()
            stack.append(("{", i, boundary))
            if boundary:
                if masked[start:i].strip():
                    yield start, i
                start = i + 1
        elif c in ")]":
            if stack:
                kind, _off, is_control = stack.pop()
                if c == ")" and kind == "(" and is_control:
                    yield start, i + 1
                    start = i + 1
        elif c == "}":
            if stack:
                _kind, _off, boundary = stack.pop()
                if boundary:
                    if masked[start:i].strip():
                        yield start, i
                    start = i + 1
        elif c == ";":
            top = stack[-1] if stack else None
            if top is None or top[0] == "{" or (top[0] == "(" and top[2]):
                yield start, i + 1
                start = i + 1
        i += 1
    if start < n:
        yield start, n


def matching_paren(s: str, open_idx: int) -> int:
    depth = 0
    for k in range(open_idx, len(s)):
        if s[k] == "(":
            depth += 1
        elif s[k] == ")":
            depth -= 1
            if depth == 0:
                return k
    return len(s) - 1


class Draw:
    __slots__ = ("start", "open", "close", "method")

    def __init__(self, start: int, open_idx: int, close: int, method: str):
        self.start = start
        self.open = open_idx
        self.close = close
        self.method = method

    def __repr__(self) -> str:  # pragma: no cover - debugging aid
        return f"Draw({self.method}@{self.start})"


def draw_spans(stmt: str, bare: bool) -> list[Draw]:
    draws: list[Draw] = []

    def collect(regex: re.Pattern[str]) -> None:
        for m in regex.finditer(stmt):
            start = m.start(1)
            open_idx = m.end() - 1
            if any(d.start == start and d.open == open_idx for d in draws):
                continue  # the same call, already collected as qualified
            draws.append(Draw(start, open_idx,
                              matching_paren(stmt, open_idx), m.group(1)))

    collect(QUALIFIED_DRAW_RE)
    if bare:
        collect(BARE_DRAW_RE)
    draws.sort(key=lambda d: d.start)
    return draws


def stacks_at(stmt: str, positions: list[int]) -> dict[int, tuple[tuple[str, int], ...]]:
    """Bracket stack (before the char) at each requested offset.

    Frames carry their opening offset, so two sibling argument lists are
    different contexts even though both are `(`.
    """
    wanted = sorted(positions)
    stacks: dict[int, tuple[tuple[str, int], ...]] = {}
    stack: list[tuple[str, int]] = []
    wi = 0
    for i, ch in enumerate(stmt):
        while wi < len(wanted) and wanted[wi] == i:
            stacks[wanted[wi]] = tuple(stack)
            wi += 1
        if ch in "([{":
            stack.append((ch, i))
        elif ch in ")]}":
            if stack:
                stack.pop()
    for p in wanted[wi:]:
        stacks[p] = tuple(stack)
    return stacks


def sequencing_tokens(stmt: str) -> list[tuple[int, tuple[tuple[str, int], ...]]]:
    """Positions of `&&`, `||`, ternary `?`/`:` and commas, with their context."""
    out: list[tuple[int, tuple[tuple[str, int], ...]]] = []
    stack: list[tuple[str, int]] = []
    ternaries: dict[tuple[tuple[str, int], ...], int] = {}
    i, n = 0, len(stmt)
    while i < n:
        ch = stmt[i]
        ctx = tuple(stack)
        if ch == "&" and i + 1 < n and stmt[i + 1] == "&":
            out.append((i, ctx))
        elif ch == "|" and i + 1 < n and stmt[i + 1] == "|":
            out.append((i, ctx))
        elif ch == "?":
            ternaries[ctx] = ternaries.get(ctx, 0) + 1
            out.append((i, ctx))
        elif ch == ":" and not (
                (i > 0 and stmt[i - 1] == ":")
                or (i + 1 < n and stmt[i + 1] == ":")):
            if ternaries.get(ctx, 0) > 0:
                ternaries[ctx] -= 1
                out.append((i, ctx))
        elif ch == ",":
            out.append((i, ctx))
        if ch in "([{":
            stack.append((ch, i))
        elif ch in ")]}":
            if stack:
                stack.pop()
        i += 1
    return out


def common_prefix(a: tuple, b: tuple) -> tuple:
    out = []
    for x, y in zip(a, b):
        if x != y:
            break
        out.append(x)
    return tuple(out)


def sequenced_between(stmt: str, a: Draw, b: Draw,
                      stacks: dict[int, tuple[tuple[str, int], ...]],
                      tokens: list[tuple[int, tuple[tuple[str, int], ...]]]) -> bool:
    """True when C++ guarantees a's draw happens before b's (Java's order)."""
    common = common_prefix(stacks[a.start], stacks[b.start])
    for pos, ctx in tokens:
        if not (a.close < pos < b.start) or ctx != common:
            continue
        if stmt[pos] == "," and common and common[-1][0] != "{":
            continue  # an argument separator, not the comma operator
        return True
    return False


# ---------------------------------------------------------------------------
# File scan
# ---------------------------------------------------------------------------

def is_random_impl(path: Path) -> bool:
    return path.name in ("Random.h", "Random.cpp") and path.parent.name == "utils"


def scan_text(text: str, bare: bool):
    """Yield (offset, a, b) for each statement with an unordered draw pair."""
    masked = mask_non_code(text)
    for start, end in statements(masked):
        stmt = masked[start:end]
        draws = draw_spans(stmt, bare)
        if len(draws) < 2:
            continue
        stacks = stacks_at(stmt, [d.start for d in draws])
        tokens = sequencing_tokens(stmt)
        for i in range(len(draws)):
            for j in range(i + 1, len(draws)):
                a, b = draws[i], draws[j]
                if a.open < b.start < a.close:
                    continue  # b is an argument of a: b runs first
                if not sequenced_between(stmt, a, b, stacks, tokens):
                    yield start + a.start, a, b


def scan_file(path: Path):
    try:
        text = path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return []
    lines = text.splitlines(keepends=True)
    starts = [0]
    for ln in lines:
        starts.append(starts[-1] + len(ln))

    def line_of(offset: int) -> int:
        return bisect.bisect_right(starts, offset)

    findings = []
    seen: set[int] = set()
    for offset, a, b in scan_text(text, is_random_impl(path)):
        line = line_of(offset)
        if line in seen:
            continue
        span = lines[line - 1: line_of(offset + b.start - a.start)]
        if any(SUPPRESS in ln for ln in span):
            continue
        seen.add(line)
        findings.append((line, a.method, b.method))
    return findings


def main(argv: list[str]) -> int:
    root = Path(__file__).resolve().parent.parent
    targets = [Path(p) for p in argv[1:]] or [root / r for r in ROOTS]

    files: list[Path] = []
    for target in targets:
        if not target.exists():
            print(f"ERROR {target}: no such file or directory")
            return 2
        if target.is_file():
            files.append(target)
        else:
            files.extend(sorted(p for p in target.rglob("*")
                                if p.suffix in SOURCE_SUFFIXES))

    problems = 0
    for path in files:
        for line, first, second in scan_file(path):
            try:
                display = path.resolve().relative_to(root).as_posix()
            except ValueError:
                display = path.as_posix()
            print(
                f"FAIL {display}:{line}: two Random draws in one unsequenced "
                f"expression ({first} then {second}).\n"
                f"      Java evaluates left to right; C++ leaves the order of "
                f"operands and arguments unspecified,\n"
                f"      so gcc and clang can consume the draws in different "
                f"orders and diverge the RNG stream.\n"
                f"      Fix: hoist each draw into its own named local in "
                f"Java's order, then combine:\n"
                f"          const auto draw1 = Random::{first}(...);\n"
                f"          const auto draw2 = Random::{second}(...);"
            )
            problems += 1

    if problems:
        print(f"\n{problems} RNG-order hazard(s) in {len(files)} file(s)")
        return 1
    print(f"OK no unsequenced multi-draw RNG expressions in {len(files)} file(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
