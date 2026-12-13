"""Prove check_alias_collision.py catches the bug that broke the first compile.

Fixtures reproduce both stages of the real failure:
  * the original:  `using iterator = ...` + `Iterator iterator();`
  * the HALF-FIX:  `using iterator = ...` + `JavaIterator iterator();`
    which the coordinator tried first and which still fails, because the
    collision is on the function NAME, not on the return type.

The half-fix case is the important one: it is what makes this checker worth
having, since the "obvious" fix does not work and the error message is obscure.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHECKER = ROOT / 'tools' / 'check_alias_collision.py'

CASES = [
    ('original: Iterator iterator()', '''
#pragma once
template <class T>
class ArrayList {
public:
    using iterator = typename std::vector<T>::iterator;
    class Iterator { public: T& operator*(); };
    Iterator iterator();
};
''', 1, 'collides'),

    ('HALF-FIX: JavaIterator iterator() still collides', '''
#pragma once
template <class T>
class ArrayList {
public:
    using iterator = typename std::vector<T>::iterator;
    class JavaIterator { public: T& operator*(); };
    JavaIterator iterator();
};
''', 1, 'collides'),

    ('real fix: javaIterator() is clean', '''
#pragma once
template <class T>
class ArrayList {
public:
    using iterator = typename std::vector<T>::iterator;
    class JavaIterator { public: T& operator*(); };
    JavaIterator javaIterator();
};
''', 0, None),

    ('no alias, same name is fine', '''
#pragma once
template <class T>
class Bag {
public:
    T* iterator();
};
''', 0, None),

    ('alias and method in DIFFERENT classes is fine', '''
#pragma once
class A { public: using iterator = int; };
class B { public: int iterator(); };
''', 0, None),

    ('begin/end alias collision is caught too', '''
#pragma once
class C {
public:
    using begin = int;
    int begin();
};
''', 1, 'collides'),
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
    print(f"all {len(CASES)} alias-collision cases behaved as expected")
    return 0


if __name__ == '__main__':
    sys.exit(main())
