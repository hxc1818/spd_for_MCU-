"""Prove check_unconstrained_ctor.py catches the bug clang found and gcc did not.

The real failure, from the first successful compile:

    template <class C> explicit ArrayList(const C& c)
        : v_(c.begin(), c.end()) {}

    ArrayList<T> x(nullptr);   // C = std::nullptr_t -> c.begin() fails
    // error: member reference base type 'const std::nullptr_t' is not a
    //        structure or union

gcc accepts this, clang rejects it. That asymmetry is the whole reason a static
check is worth having: a single-compiler build ships the bug.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHECKER = ROOT / 'tools' / 'check_unconstrained_ctor.py'

CASES = [
    ('the real bug: unconstrained range ctor', '''
#pragma once
template <class T>
class ArrayList {
public:
    template <class C>
    explicit ArrayList(const C& c) : v_(c.begin(), c.end()) {}
    T* v_;
};
''', 1, 'unconstrained constructor'),

    ('SFINAE fix is clean', '''
#pragma once
template <class T>
class ArrayList {
public:
    template <class C,
              class = decltype(std::declval<const C&>().begin()),
              class = decltype(std::declval<const C&>().end())>
    explicit ArrayList(const C& c) : v_(c.begin(), c.end()) {}
    T* v_;
};
''', 0, None),

    ('enable_if fix is clean', '''
#pragma once
template <class T>
class ArrayList {
public:
    template <class C>
    explicit ArrayList(const C& c,
        typename std::enable_if<std::is_same<C, T>::value>::type* = nullptr)
        : v_(c.begin(), c.end()) {}
    T* v_;
};
''', 0, None),

    ('template ctor that does NOT use begin() is fine', '''
#pragma once
template <class T>
class Bag {
public:
    template <class C>
    explicit Bag(const C& c) : n_(sizeof(c)) {}
    unsigned n_;
};
''', 0, None),

    ('same shape in HashMap is caught too', '''
#pragma once
template <class K, class V>
class HashMap {
public:
    template <class C>
    explicit HashMap(const C& c) : v_(c.begin(), c.end()) {}
    V* v_;
};
''', 1, 'unconstrained constructor'),
]


def run(tree: Path):
    src = CHECKER.read_text(encoding='utf-8')
    src = src.replace("ROOT = Path(__file__).resolve().parent.parent",
                      f"ROOT = Path(r'{tree}')")
    (tree / 'tools').mkdir(parents=True, exist_ok=True)
    t = tree / 'tools' / 'c.py'
    t.write_text(src, encoding='utf-8')
    r = subprocess.run([sys.executable, str(t)], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def main() -> int:
    failures = 0
    for name, body, want, needle in CASES:
        with tempfile.TemporaryDirectory() as t:
            tree = Path(t)
            (tree / 'src').mkdir()
            (tree / 'src' / 'x.h').write_text(body, encoding='utf-8')
            code, out = run(tree)
            ok = (code == want) and (needle is None or needle in out)
            print(f"{'PASS' if ok else 'FAIL'}  {name}")
            if not ok:
                failures += 1
                print(f"      exit={code} want={want}")
                print('      ' + out.strip().replace('\n', '\n      ')[:400])

    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print(f"all {len(CASES)} unconstrained-ctor cases behaved as expected")
    return 0


if __name__ == '__main__':
    sys.exit(main())
