"""Prove tools/check_includes.py catches the include bugs we actually shipped.

Fixtures reproduce the two real CI failures:
  * `#include "hal.h"` in tests/hal/hal_stub.cpp  (header is src/hal/hal.h)
  * `#include "../compat/java_random.h"` in src/game/.../Random.h
"""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHECKER = ROOT / 'tools' / 'check_includes.py'


def make_tree(tmp: Path):
    src = tmp / 'src'
    (src / 'hal').mkdir(parents=True)
    (src / 'hal' / 'hal.h').write_text('#pragma once\n')
    (src / 'compat').mkdir(parents=True)
    (src / 'compat' / 'java_random.h').write_text('#pragma once\n')
    (src / 'game' / 'watabou' / 'utils').mkdir(parents=True)
    (tmp / 'tests' / 'hal').mkdir(parents=True)
    return src


def run(tmp: Path):
    s = CHECKER.read_text(encoding='utf-8')
    s = s.replace("ROOT = Path(__file__).resolve().parent.parent",
                  f"ROOT = Path(r'{tmp}')")
    (tmp / '_c.py').write_text(s, encoding='utf-8')
    r = subprocess.run([sys.executable, str(tmp / '_c.py')],
                       capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


CASES = [
    # (name, file to write, contents, expected exit, expected substring)
    ('clean: hal/hal.h from src',
     'src/hal/impl.cpp', '#include "hal/hal.h"\n', 0, None),
    ('clean: compat/ from src/game depth',
     'src/game/watabou/utils/Random.cpp',
     '#include "compat/java_random.h"\n', 0, None),
    ('BUG: bare "hal.h" from tests/hal',
     'tests/hal/hal_stub.cpp', '#include "hal.h"\n', 1, 'does not resolve'),
    ('BUG: parent-relative "../compat"',
     'src/game/watabou/utils/Random.h',
     '#include "../compat/java_random.h"\n', 1, 'parent-relative'),
    ('clean: sibling header in own dir',
     'src/hal/impl.cpp', '#include "impl_local.h"\n', 0, None),
    ('sdk include allowed',
     'src/main_pico.cpp', '#include "pico/stdlib.h"\n', 0, None),
    ('angle brackets ignored',
     'src/x.cpp', '#include <vector>\n#include <cstdio>\n', 0, None),
]


def main():
    failures = 0
    for name, rel, content, want_exit, want_text in CASES:
        with tempfile.TemporaryDirectory() as t:
            tmp = Path(t) / 'repo'
            src = make_tree(tmp)
            if 'impl_local.h' in content:
                (src / 'hal' / 'impl_local.h').write_text('#pragma once\n')
            target = tmp / rel
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(content)
            code, out = run(tmp)
            ok = (code == want_exit) and (want_text is None or want_text in out)
            print(f"{'PASS' if ok else 'FAIL'}  {name}")
            if not ok:
                failures += 1
                print(f"      exit={code} want={want_exit}")
                print('      ' + out.strip().replace('\n', '\n      ')[:400])

    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print(f"all {len(CASES)} include cases behaved as expected")
    return 0


if __name__ == '__main__':
    sys.exit(main())
