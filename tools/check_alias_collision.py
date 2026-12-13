#!/usr/bin/env python3
"""Reject a member function whose name collides with a type alias in its class.

The bug this exists for, which broke the first real compile:

    class ArrayList {
        using iterator = typename std::vector<T>::iterator;   // line 32
        ...
        JavaIterator iterator();                              // line 137
    };
    error: 'ArrayList<T>::JavaIterator ArrayList<T>::iterator()' conflicts
           with a previous declaration

C++ forbids a member function sharing a name with a type alias in the same
class scope. Renaming the *return type* does not help — the function name itself
is the conflict. The coordinator fixed this twice: the first fix renamed the
nested class `Iterator` -> `JavaIterator` and the error persisted, because the
collision was on the function name `iterator()`, not on the class.

The risk names are exactly the ones a Java port keeps: `iterator`, `begin`,
`end`, `value_type`, `size_type`. A Java collection shim declares an iterator
alias for range-for support and then wants a Java-style `iterator()` method;
those two requirements collide by construction.

Scope of the check: a line-scan of each class body, tracking `using NAME =`
declarations and member function declarations, then reporting an intersection.
Deliberately conservative — it reports a name collision only within one class
body, and ignores `using namespace` and free functions, so it does not fire on
the many legitimate `using` declarations outside a class.

Usage: python tools/check_alias_collision.py [--verbose]
Exit 0 = clean, 1 = at least one collision.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SEARCH_DIRS = [ROOT / 'src', ROOT / 'tests']
SKIP_PARTS = {'third_party', 'build', '.git', 'scratch'}

# using NAME = ...          (type alias, the conflict source)
USING_ALIAS = re.compile(r'^\s*using\s+([A-Za-z_]\w*)\s*=')
# typedef ... NAME;         (older form, same conflict)
TYPEDEF_ALIAS = re.compile(r'^\s*typedef\b.*?\b([A-Za-z_]\w*)\s*;\s*$')
# A member function declaration/definition: optional specifiers, then a
# type-ish return, then NAME(
FUNC_DECL = re.compile(
    r'^\s*(?:(?:static|inline|virtual|explicit|constexpr|friend)\s+)*'
    r'(?:[A-Za-z_][\w:<>,\s\*&]*?[\s\*&])'
    r'([A-Za-z_]\w*)\s*\([^;{]*\)\s*(?:const\s*)?(?:noexcept\s*)?'
    r'(?:override\s*)?(?:final\s*)?[;{]')

CLASS_OPEN = re.compile(r'\b(?:class|struct)\s+([A-Za-z_]\w*)[^;{]*\{')
# Things that open a scope we should not treat as a class body.
NOT_CLASS = re.compile(r'\b(?:enum|namespace)\b')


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
    """Remove comments and string literals from one line."""
    out: list[str] = []
    in_str = False
    in_chr = False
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

    # Stack of class frames: (name, depth_at_open, aliases{name: line},
    #                         funcs{name: line})
    stack: list[dict] = []
    depth = 0

    for lineno, raw in enumerate(lines, 1):
        line = strip_line(raw)

        # A class whose body opens AND closes on one line (a nested class
        # declared inline, e.g. `class JavaIterator { ... };`) must not push a
        # frame: it has no following lines to attribute. Missing this made the
        # scanner attribute the NEXT line's function to the nested class instead
        # of the outer one, so it reported nothing on the exact bug it exists
        # for. Both the fixture and this trace caught it.
        opens = line.count('{')
        closes = line.count('}')
        self_contained = opens > 0 and opens == closes

        m = CLASS_OPEN.search(line)
        if m and not NOT_CLASS.search(line) and not self_contained:
            stack.append({'name': m.group(1), 'depth': depth,
                          'aliases': {}, 'funcs': {}})
            depth += opens - closes
            continue

        if m and self_contained:
            # Inline nested class: record nothing, consume no depth.
            depth += opens - closes
            continue

        if stack:
            frame = stack[-1]
            am = USING_ALIAS.match(line) or TYPEDEF_ALIAS.match(line)
            if am:
                frame['aliases'].setdefault(am.group(1), lineno)
            else:
                fm = FUNC_DECL.match(line)
                if fm:
                    name = fm.group(1)
                    # Skip control-flow keywords that the regex can catch.
                    if name not in ('if', 'for', 'while', 'switch', 'return',
                                    'sizeof', 'decltype', 'static_assert'):
                        frame['funcs'].setdefault(name, lineno)

        depth += opens - closes

        # Pop finished class frames.
        while stack and depth <= stack[-1]['depth']:
            frame = stack.pop()
            both = set(frame['aliases']) & set(frame['funcs'])
            for name in sorted(both):
                problems.append(
                    f"{rel}:{frame['funcs'][name]}: member function "
                    f"'{name}' collides with `using {name} =` declared at line "
                    f"{frame['aliases'][name]} in class '{frame['name']}'. "
                    f"C++ forbids a member function sharing a name with a type "
                    f"alias; renaming the return type does not help. Rename the "
                    f"function (e.g. java{name[0].upper()}{name[1:]}()).")
            if verbose:
                print(f"  class {frame['name']} @{rel}: "
                      f"{len(frame['aliases'])} alias, "
                      f"{len(frame['funcs'])} member fn")

    # Unterminated frames (header ends inside a class) still get checked.
    while stack:
        frame = stack.pop()
        both = set(frame['aliases']) & set(frame['funcs'])
        for name in sorted(both):
            problems.append(
                f"{rel}:{frame['funcs'][name]}: member function '{name}' "
                f"collides with `using {name} =` at line "
                f"{frame['aliases'][name]} in class '{frame['name']}'.")
    return problems


def main(argv: list[str]) -> int:
    verbose = '--verbose' in argv
    problems: list[str] = []
    scanned = 0
    for path in iter_sources():
        scanned += 1
        problems.extend(scan_file(path, verbose))

    if problems:
        print("ALIAS/MEMBER COLLISIONS:", file=sys.stderr)
        for p in problems:
            print(f"  - {p}", file=sys.stderr)
        return 1

    print(f"OK no member-function/type-alias collisions in {scanned} file(s)")
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
