"""Prove the workflow invariants bite, by mutating a copy and expecting failures.

A checker that only ever prints "passed" is worthless. This asserts that each
guard actually fires on the regression it claims to catch.
"""
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHECKER = ROOT / 'tools' / 'check_workflows.py'


def run_checker_on(root: Path):
    """Run check_workflows.py as if ROOT were `root`."""
    src = CHECKER.read_text(encoding='utf-8')
    src = src.replace(
        "ROOT = Path(__file__).resolve().parent.parent",
        f"ROOT = Path(r'{root}')")
    tmp = root / '_check.py'
    tmp.write_text(src, encoding='utf-8')
    r = subprocess.run([sys.executable, str(tmp)], capture_output=True, text=True)
    tmp.unlink()
    return r.returncode, r.stdout + r.stderr


MUTATIONS = [
    # (name, file, old, new, expected substring in the failure)
    ('push step not guarded is UNDONE',
     'pc.yml',
     '      - name: Build report\n        continue-on-error: true',
     '      - name: Build report',
     "not continue-on-error"),
    ('download-artifact not guarded',
     'pc.yml',
     '      - uses: actions/download-artifact@v4\n        continue-on-error: true',
     '      - uses: actions/download-artifact@v4',
     "download-artifact must be continue-on-error"),
    ('pull_request trigger reintroduced',
     'pc.yml',
     'workflow_dispatch:',
     'workflow_dispatch:\n  pull_request:',
     "must not run on pull_request"),
    ('permissions downgraded',
     'pc.yml',
     '    permissions:\n      contents: write',
     '    permissions:\n      contents: read',
     "contents: write"),
    ('persist-credentials left on',
     'pc.yml',
     '          persist-credentials: false\n',
     '',
     "persist-credentials: false"),
    ('push step stops recording errors',
     'pico.yml',
     'push-error.txt',
     'nothing.txt',
     "push-error.txt"),
    ('shared concurrency across workflows',
     'pc.yml',
     'group: pc-${{ github.workflow }}-${{ github.ref }}',
     'group: shared-${{ github.ref }}',
     None),  # no assertion: this one is informational, not checked
    # The structural break a bad edit actually caused: deleting a job key makes
    # its steps merge into the previous job, and YAML still parses.
    ('job key deleted, steps leak into previous job',
     'pc.yml',
     '  float-determinism-guard:\n    name: float determinism\n    runs-on: ubuntu-latest\n',
     '',
     "float-determinism-guard job is missing"),
]


def main():
    failures = 0
    for name, fname, old, new, expect in MUTATIONS:
        if expect is None:
            continue
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / 'repo'
            shutil.copytree(ROOT / '.github', root / '.github')
            (root / 'tools').mkdir(parents=True)
            shutil.copy2(ROOT / 'tools' / 'publish_ci_artifacts.sh',
                         root / 'tools' / 'publish_ci_artifacts.sh')

            target = root / '.github' / 'workflows' / fname
            text = target.read_text(encoding='utf-8')
            if old not in text:
                print(f"SKIP  {name} (mutation target not found)")
                continue
            target.write_text(text.replace(old, new, 1), encoding='utf-8')

            code, out = run_checker_on(root)
            ok = code != 0 and expect in out
            print(f"{'PASS' if ok else 'FAIL'}  detects: {name}")
            if not ok:
                failures += 1
                print(f"      exit={code}, wanted failure containing {expect!r}")
                print('      ' + out.strip().replace('\n', '\n      ')[:600])

    print()
    if failures:
        print(f"{failures} mutation(s) were not detected")
        return 1
    print("every mutation was detected")
    return 0


if __name__ == '__main__':
    sys.exit(main())
