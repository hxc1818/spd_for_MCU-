"""Prove test_checkers_bite.py distinguishes "not caught" from "not applied".

The failure this guards: a mutation whose pattern no longer matches silently
does nothing, the unmutated tree is tested, the checker correctly passes, and
the harness reports NOT DETECTED for a checker that is perfectly fine.

The coordinator hit exactly this with a `\\n` pattern against a CRLF file, and
nearly rewrote a good checker because of it.

Test: inject a no-op mutation into the harness's checker list and assert the
harness reports SKIP (harness problem), not NOT DETECTED (checker problem).
"""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HARNESS = ROOT / 'tools' / 'test_checkers_bite.py'


def run_harness(patched_source: str):
    """Run a patched harness inside a copy of the real repo.

    The harness resolves ROOT from its own __file__, and snapshots ROOT into a
    scratch repo per case - so it must live at <repo>/tools/ to see the real
    files. Skipping this made every pair report 'SKIP (absent)' because there
    was no repo beside it, which is itself a small version of the bug under
    test: a harness that cannot find its inputs looks like it is reasoning about
    nothing.
    """
    import shutil
    with tempfile.TemporaryDirectory() as t:
        repo = Path(t) / 'repo'
        repo.mkdir()
        for name in ('cmake', 'tools', '.github', 'src', 'docs', 'tests',
                     'assets'):
            s = ROOT / name
            if s.exists():
                shutil.copytree(s, repo / name, dirs_exist_ok=True)
        for f in ('CMakeLists.txt', 'CMakePresets.json', 'README.md',
                  '.gitignore'):
            if (ROOT / f).exists():
                shutil.copy2(ROOT / f, repo / f)
        shutil.rmtree(repo / 'tools' / '__pycache__', ignore_errors=True)
        target = repo / 'tools' / 'test_checkers_bite.py'
        target.write_text(patched_source, encoding='utf-8')
        r = subprocess.run([sys.executable, str(target)],
                           capture_output=True, text=True, cwd=str(repo))
        return r.returncode, r.stdout + r.stderr


NOOP_MUTATION = '''
def mut_does_nothing(repo):
    """Deliberately does not touch the tree."""
    return
'''

NOOP_CHECK = """\
    ('check_cmake.py', mut_does_nothing, 'no-op mutation'),
"""


def main() -> int:
    src = HARNESS.read_text(encoding='utf-8')
    failures = 0

    # Inject a no-op mutation as the ONLY check, so the output is unambiguous.
    patched = src.replace('def mut_preset_schema(repo: Path) -> None:',
                          NOOP_MUTATION
                          + '\ndef mut_preset_schema(repo: Path) -> None:')
    # Replace BOTH the error pairs and the warning pairs, so the only thing the
    # harness can report is the no-op. Leaving WARN_CHECKS populated made this
    # test fail for an unrelated reason (its mutation no longer applied), which
    # would have been reported as a harness bug that was not there.
    patched = re.sub(r'CHECKS = \[.*?\n\]',
                     'CHECKS = [\n' + NOOP_CHECK + ']',
                     patched, count=1, flags=re.S)
    patched = re.sub(r'WARN_CHECKS = \[.*?\n\]',
                     'WARN_CHECKS = []',
                     patched, count=1, flags=re.S)

    code, out = run_harness(patched)
    print('--- harness output with a no-op mutation ---')
    for line in out.strip().splitlines():
        print('   ', line)
    print()

    checks = [
        ('harness reports SKIP for a no-op mutation', 'SKIP (harness:' in out),
        ('harness does NOT report NOT DETECTED',
         'NOT DETECTED' not in out),
        ('harness exits 0 (a harness skip is not a checker failure)',
         code == 0),
    ]
    for name, ok in checks:
        print(f"{'PASS' if ok else 'FAIL'}  {name}")
        if not ok:
            failures += 1

    # And the real harness must still report all pairs correctly.
    r = subprocess.run([sys.executable, str(HARNESS)],
                       capture_output=True, text=True, cwd=str(ROOT))
    real_ok = (r.returncode == 0
               and 'NOT DETECTED' not in r.stdout
               and 'behave correctly' in r.stdout)
    print(f"{'PASS' if real_ok else 'FAIL'}  real harness still green")
    if not real_ok:
        failures += 1
        print(r.stdout[:600])

    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print('harness distinction verified')
    return 0


if __name__ == '__main__':
    sys.exit(main())
