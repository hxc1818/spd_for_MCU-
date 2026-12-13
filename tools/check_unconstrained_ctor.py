#!/usr/bin/env python3
"""Reject an unconstrained forwarding/range constructor in a container shim.

The bug this exists for, found by clang and NOT by gcc on the first real build:

    template <class C> explicit ArrayList(const C& c)
        : v_(c.begin(), c.end()) {}

    ArrayList<T> x(nullptr);   // deduces C = std::nullptr_t
    // error: member reference base type 'const std::nullptr_t' is not a
    //        structure or union

A bare `template <class C>` constructor participates in overload resolution for
*every* type, including `nullptr_t` and the container itself. It must be
constrained (a `std::enable_if` / requires clause) so it only matches things
that actually have begin()/end().

Why a checker rather than relying on the compiler: gcc accepts this and clang
rejects it, so a single-compiler build can ship it. The two-compiler matrix
catches it eventually, but a 2-second check catches it before the round trip —
and the same shape will recur in every container shim the port needs
(HashMap, HashSet, ArrayDeque, StringBuilder).

Detection, deliberately narrow to avoid noise: a `template <class C>` (single
type parameter, any name) immediately followed by a constructor of the enclosing
class, where the initialiser or body calls `.begin(` — with no enable_if /
requires / is_container constraint in between.

Usage: python tools/check_unconstrained_ctor.py [--verbose]
Exit 0 = clean, 1 = at least one unconstrained range constructor.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SEARCH_DIRS = [ROOT / 'src', ROOT / 'tests']
SKIP_PARTS = {'third_party', 'build', '.git', 'scratch'}

CLASS_OPEN = re.compile(r'\b(?:class|struct)\s+([A-Za-z_]\w*)[^;{]*\{')
TEMPLATE_SINGLE = re.compile(r'^\s*template\s*<\s*(?:class|typename)\s+\w+\s*>\s*$')
# A constraint that makes the template safe.
CONSTRAINT = re.compile(
    r'enable_if|is_same|is_convertible|is_constructible|requires\b|'
    r'decltype\s*\(|void_t|is_container|has_begin', re.I)
RANGE_USE = re.compile(r'\.\s*begin\s*\(')


def iter_sources():
    for base in SEARCH_DIRS:
        if not base.exists():
            continue
        for p in sorted(base.rglob('*')):
            if not p.is_file() or p.suffix not in ('.h', '.hpp', '.cpp', '.cc'):
                continue
            if SKIP_PARTS & set(p.parts):
                continue
            yield p


def strip_line(line: str) -> str:
    out: list[str] = []
    in_str = in_chr = False
    i = 0
    while i < len(line):
        ch = line[i]
        if in_str or in_chr:
            if ch == '\\':
                i += 2
                continue
            if in_str and ch == '"':
                in_str = False
            elif in_chr and ch == "'":
                in_chr = False
            i += 1
            continue
        if ch == '/' and i + 1 < len(line) and line[i + 1] == '/':
            break
        if ch == '"':
            in_str = True
            i += 1
            continue
        if ch == "'":
            in_chr = True
            i += 1
            continue
        out.append(ch)
        i += 1
    return ''.join(out)


def scan_file(path: Path, verbose: bool) -> list[str]:
    problems: list[str] = []
    try:
        lines = path.read_text(encoding='utf-8', errors='replace').splitlines()
    except OSError:
        return problems

    rel = path.relative_to(ROOT).as_posix()
    depth = 0
    stack: list[str] = []
    pending_template = None      # (lineno) of an unconstrained single-param template

    for lineno, raw in enumerate(lines, 1):
        line = strip_line(raw)
        opens, closes = line.count('{'), line.count('}')

        m = CLASS_OPEN.search(line)
        if m and opens != closes:
            stack.append(m.group(1))
            depth += opens - closes
            continue

        if not stack:
            depth += opens - closes
            continue

        cls = stack[-1]

        if TEMPLATE_SINGLE.match(line):
            pending_template = lineno
            depth += opens - closes
            continue

        # A constructor line: ClassName( ... ) possibly with an initialiser list.
        ctor = re.match(rf'^\s*(?:explicit\s+|inline\s+)*{re.escape(cls)}\s*\(',
                        line)
        if pending_template and ctor:
            # Look ahead over this line and the next few for a range use, and
            # for any constraint that would make it safe.
            window = '\n'.join(lines[lineno - 1:lineno + 4])
            window_code = '\n'.join(strip_line(x) for x in
                                    lines[lineno - 1:lineno + 4])
            if RANGE_USE.search(window_code) and not CONSTRAINT.search(window):
                problems.append(
                    f"{rel}:{lineno}: unconstrained constructor "
                    f"'{cls}(const C&)' uses .begin() but has no "
                    f"enable_if/requires constraint (template declared at line "
                    f"{pending_template}). It will also match "
                    f"'{cls}<T> x(nullptr)', deducing C = std::nullptr_t. "
                    f"Constrain it on begin()/end() existing.")
            elif verbose:
                print(f"  ok {rel}:{lineno} constrained ctor in {cls}")
            pending_template = None

        # Any other declaration ends the template's reach.
        if pending_template and not ctor and line.strip() and \
                not line.strip().startswith(('//', '*', '/*')):
            if 'template' not in line:
                pending_template = None

        depth += opens - closes
        while stack and depth <= 0:
            stack.pop()
            if not stack:
                depth = 0

    return problems


def main(argv: list[str]) -> int:
    verbose = '--verbose' in argv
    problems: list[str] = []
    scanned = 0
    for path in iter_sources():
        scanned += 1
        problems.extend(scan_file(path, verbose))

    if problems:
        print("UNCONSTRAINED RANGE CONSTRUCTORS:", file=sys.stderr)
        for p in problems:
            print(f"  - {p}", file=sys.stderr)
        return 1

    print(f"OK no unconstrained range constructors in {scanned} file(s)")
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
