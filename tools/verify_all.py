"""Run the whole verification suite and report a single pass/fail table."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / 'tools'


def bash():
    for c in (r'P:\Program Files\Git\bin\bash.exe',
              r'C:\Program Files\Git\bin\bash.exe'):
        if Path(c).exists():
            return c
    return None


CHECKERS = ['check_presets', 'check_cmake', 'check_includes', 'check_shadowing',
            'check_alias_collision', 'check_no_rtti', 'check_unconstrained_ctor',
            'check_workflows']

TESTS = ['test_missing_deps', 'test_liveness_cleanup', 'test_harness_noop',
         'test_checkers_bite', 'test_check_flags', 'test_build_stats',
         'test_flatten_artifacts', 'test_check_presets', 'test_check_cmake',
         'test_check_workflows', 'test_check_includes',
         'test_check_alias_collision', 'test_check_unconstrained_ctor',
         'test_make_ci_report']


def main() -> int:
    rows = []
    failures = 0

    for name in CHECKERS:
        p = TOOLS / f'{name}.py'
        if not p.exists():
            rows.append((name, 'MISSING', ''))
            failures += 1
            continue
        r = subprocess.run([sys.executable, str(p)], capture_output=True,
                           text=True, cwd=str(ROOT))
        tail = (r.stdout or r.stderr).strip().splitlines()
        rows.append((name, 'PASS' if r.returncode == 0 else 'FAIL',
                     tail[-1] if tail else ''))
        if r.returncode != 0:
            failures += 1

    for name in TESTS:
        p = TOOLS / f'{name}.py'
        if not p.exists():
            rows.append((name, 'MISSING', ''))
            failures += 1
            continue
        r = subprocess.run([sys.executable, str(p)], capture_output=True,
                           text=True, cwd=str(ROOT))
        tail = (r.stdout or r.stderr).strip().splitlines()
        rows.append((name, 'PASS' if r.returncode == 0 else 'FAIL',
                     tail[-1] if tail else ''))
        if r.returncode != 0:
            failures += 1

    sh = TOOLS / 'test_publish_ci_artifacts.sh'
    if sh.exists() and bash():
        r = subprocess.run([bash(), str(sh)], capture_output=True, text=True,
                           cwd=str(ROOT))
        tail = (r.stdout or r.stderr).strip().splitlines()
        rows.append(('test_publish_ci_artifacts', 'PASS' if r.returncode == 0
                     else 'FAIL', tail[-1] if tail else ''))
        if r.returncode != 0:
            failures += 1
    else:
        rows.append(('test_publish_ci_artifacts', 'SKIP', 'no bash'))

    width = max(len(r[0]) for r in rows)
    for name, status, tail in rows:
        print(f'{name:<{width}}  {status:<5}  {tail[:90]}')

    print()
    total = len(rows)
    if failures:
        print(f'{failures} of {total} FAILED')
        return 1
    print(f'all {total} groups passed')
    return 0


if __name__ == '__main__':
    sys.exit(main())
