"""Prove the artefact-flattening logic does not use `cp glob dest-file`.

The bug: `cp -f "$d"/*.log artifacts/pico/build.log` refuses with 2+ matches
("target is not a directory") and creates nothing with 0 matches, so a
pre-created empty log survives behind `|| true`. pico/build.log was 0 bytes on
every run because of it, making the entire pico channel blind.

This runs the *same* shell logic the workflow uses against fixtures with 0, 1
and 3 source logs, and asserts the result is the concatenation rather than empty.
The buggy pattern is kept as a control case, so the test proves it can fail.
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path


def shell():
    for cand in (r'P:\Program Files\Git\bin\bash.exe',
                 r'C:\Program Files\Git\bin\bash.exe'):
        if os.path.exists(cand):
            return cand
    return None


BASH = shell()

GOOD = """
set -uo pipefail
mkdir -p artifacts/pico
: > artifacts/pico/build.log
for d in artifacts/pico*; do
  [ -d "$d" ] || continue
  for f in "$d"/*.log; do
    [ -f "$f" ] || continue
    echo "--- $f ---" >> artifacts/pico/build.log
    cat "$f" >> artifacts/pico/build.log 2>/dev/null || true
  done
done
if [ ! -s artifacts/pico/build.log ]; then
  echo "no log content found in any artifact directory" >> artifacts/pico/build.log
fi
"""

BAD = """
set -uo pipefail
mkdir -p artifacts/pico
: > artifacts/pico/build.log
for d in artifacts/pico*; do
  [ -d "$d" ] || continue
  cp -f "$d"/*.log artifacts/pico/build.log 2>/dev/null || true
done
"""


def build(tmp: Path, n_logs: int):
    d = tmp / 'artifacts' / 'pico-abc'
    d.mkdir(parents=True)
    (d / 'commit.txt').write_text('deadbeef\n')
    for i in range(n_logs):
        (d / f'part{i}.log').write_text(f'line from log {i}\n')


def run(body: str, tmp: Path):
    script = tmp / 'run.sh'
    script.write_text(body, encoding='utf-8')
    r = subprocess.run([BASH, str(script)], cwd=str(tmp),
                       capture_output=True, text=True)
    out = tmp / 'artifacts' / 'pico' / 'build.log'
    return (out.read_text() if out.exists() else ''), r.returncode


def main():
    if not BASH:
        print("SKIP: no bash available")
        return 0

    failures = 0
    cases = []

    with tempfile.TemporaryDirectory() as t:
        tmp = Path(t)
        build(tmp, 3)
        content, rc = run(GOOD, tmp)
        ok = (rc == 0 and 'line from log 0' in content
              and 'line from log 1' in content and 'line from log 2' in content)
        cases.append(('concatenation captures all 3 logs', ok,
                      f'{len(content)} bytes'))

    with tempfile.TemporaryDirectory() as t:
        tmp = Path(t)
        build(tmp, 3)
        content, rc = run(BAD, tmp)
        ok = 'line from log' not in content
        cases.append(('cp-glob loses the logs (reproduces the bug)', ok,
                      f'{len(content)} bytes'))

    with tempfile.TemporaryDirectory() as t:
        tmp = Path(t)
        build(tmp, 0)
        content, rc = run(GOOD, tmp)
        ok = rc == 0 and content.strip() != ''
        cases.append(('zero logs leaves a breadcrumb, not an empty file', ok,
                      repr(content.strip()[:40])))

    with tempfile.TemporaryDirectory() as t:
        tmp = Path(t)
        build(tmp, 1)
        content, rc = run(GOOD, tmp)
        ok = rc == 0 and 'line from log 0' in content
        cases.append(('single log captured verbatim', ok, ''))

    for name, ok, detail in cases:
        print(f"{'PASS' if ok else 'FAIL'}  {name}" + (f"  ({detail})" if detail else ''))
        if not ok:
            failures += 1

    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print("all flatten cases behaved as expected")
    return 0


if __name__ == '__main__':
    sys.exit(main())
