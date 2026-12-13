"""Prove the cleanup glob deletes the liveness record.

The symptom: the publish job writes artifacts/pico-publish-ran.txt, cats it
successfully, and 1.8 seconds later make_ci_report.py reports the file does not
exist.

The coordinator's diagnosis was that the report scans the downloaded bundle while
the file is written one directory up. That is true of the *search root*, but it
is not the cause: make_ci_report.py does `root.rglob('*publish-ran.txt')` on
`artifacts`, which WOULD match artifacts/pico-publish-ran.txt directly.

The actual cause is the cleanup glob. In the flatten step:

    rm -rf artifacts/pico-*  2>/dev/null || true

`artifacts/pico-publish-ran.txt` MATCHES `artifacts/pico-*`, so the file is
deleted before the report ever runs. Same class as the earlier `cp glob` bug:
an over-broad wildcard doing something the author did not intend.

This test reproduces it in real bash and asserts the fix (`pico-[0-9]*` /
explicit exclusions) preserves the file.
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path


def bash():
    for c in (r'P:\Program Files\Git\bin\bash.exe',
              r'C:\Program Files\Git\bin\bash.exe'):
        if Path(c).exists():
            return c
    return None


BASH = bash()

# What the workflow did before the fix.
BAD = """
set -uo pipefail
mkdir -p artifacts/pico-gcc
echo log > artifacts/pico-gcc/build.log
echo "needs.firmware.result=failure" > artifacts/pico-publish-ran.txt
rm -rf artifacts/pico-* 2>/dev/null || true
ls -1 artifacts/
"""

# The fix: exclude the liveness files explicitly.
GOOD = """
set -uo pipefail
mkdir -p artifacts/pico-gcc
echo log > artifacts/pico-gcc/build.log
echo "needs.firmware.result=failure" > artifacts/pico-publish-ran.txt
# Never let the cleanup glob eat the liveness record.
for d in artifacts/pico-*; do
  case "$d" in
    *-publish-ran.txt|*report.md|*status.json|*download-tree.txt) continue ;;
  esac
  [ -d "$d" ] && rm -rf "$d"
done
ls -1 artifacts/
"""


def run(body: str):
    with tempfile.TemporaryDirectory() as t:
        p = Path(t) / 'run.sh'
        p.write_text(body, encoding='utf-8')
        r = subprocess.run([BASH, str(p)], cwd=t,
                           capture_output=True, text=True)
        return r.stdout + r.stderr


def main():
    if not BASH:
        print("SKIP: no bash")
        return 0
    failures = 0

    bad = run(BAD)
    gone = 'pico-publish-ran.txt' not in bad
    print(f"{'PASS' if gone else 'FAIL'}  reproduces bug: "
          f"`rm -rf artifacts/pico-*` deletes the liveness record")
    if not gone:
        failures += 1
        print('   ' + bad.replace('\n', '\n   '))

    good = run(GOOD)
    kept = 'pico-publish-ran.txt' in good
    collected = 'pico-gcc' not in good
    print(f"{'PASS' if kept else 'FAIL'}  fix: liveness record survives cleanup")
    if not kept:
        failures += 1
        print('   ' + good.replace('\n', '\n   '))
    print(f"{'PASS' if collected else 'FAIL'}  fix: per-leg dirs still cleaned")
    if not collected:
        failures += 1

    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print("cleanup-glob bug reproduced and fixed")
    return 0


if __name__ == '__main__':
    sys.exit(main())
