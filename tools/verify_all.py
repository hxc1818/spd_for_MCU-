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
            'check_alias_collision', 'check_no_rtti', 'check_unconstrained_ctor', 'check_hash_comments',
            'check_workflows', 'check_rng_order']

TESTS = ['test_missing_deps', 'test_liveness_cleanup', 'test_harness_noop',
         'test_checkers_bite', 'test_check_flags', 'test_build_stats',
         'test_flatten_artifacts', 'test_check_presets', 'test_check_cmake',
         'test_check_workflows', 'test_check_includes',
         'test_check_alias_collision', 'test_check_unconstrained_ctor',
         'test_check_rng_order',
         'test_make_ci_report', 'test_bake_messages', 'test_bake_rgb565',
         'test_gen_items',
         'test_gen_rooms']


def first_reason(out: str) -> str:
    """Pick the most informative line from a checker's output.

    Reporting only the LAST line produced `^` (from a YAML traceback) as the
    entire explanation for a failure, which is worse than saying nothing: the
    reader learns that something failed and nothing about what. Prefer a line
    that names a problem, then any line that is not traceback noise.
    """
    lines = [ln.strip() for ln in out.splitlines() if ln.strip()]
    if not lines:
        return ''
    # 1. An explicit finding.
    for ln in lines:
        if ln.startswith(('-', '  -', 'PROBLEMS', 'FAIL', 'ERROR', 'VIOLATION')):
            return ln.lstrip('- ').strip()
    # 2. A known exception type.
    for ln in lines:
        if any(k in ln for k in ('Error:', 'error:', 'FAILED', 'not found',
                                 'needs ', 'missing', 'collides', 'Traceback')):
            return ln
    # 3. Anything that is not bare punctuation.
    for ln in lines:
        if ln not in ('^', '~', '|') and not set(ln) <= set('^~| '):
            return ln
    return lines[-1]


def run_one(p: Path) -> tuple[int, str]:
    r = subprocess.run([sys.executable, str(p)], capture_output=True,
                       text=True, cwd=str(ROOT))
    return r.returncode, (r.stdout or '') + (r.stderr or '')


def main() -> int:
    rows = []
    failures = 0

    for name in CHECKERS + TESTS:
        p = TOOLS / f'{name}.py'
        if not p.exists():
            rows.append((name, 'MISSING', 'file does not exist'))
            failures += 1
            continue
        code, out = run_one(p)
        rows.append((name, 'PASS' if code == 0 else 'FAIL',
                     first_reason(out) if code else first_reason(out)))
        if code != 0:
            failures += 1

    sh = TOOLS / 'test_publish_ci_artifacts.sh'
    if sh.exists() and bash():
        r = subprocess.run([bash(), str(sh)], capture_output=True, text=True,
                           cwd=str(ROOT))
        rows.append(('test_publish_ci_artifacts',
                     'PASS' if r.returncode == 0 else 'FAIL',
                     first_reason((r.stdout or '') + (r.stderr or ''))))
        if r.returncode != 0:
            failures += 1
    else:
        rows.append(('test_publish_ci_artifacts', 'SKIP', 'no bash'))

    # ------------------------------------------------------------------
    # FRESHNESS. This exists because of a real discrepancy: the coordinator
    # saw `5 of 19 FAILED` while I reported `all 19 passed`. Both were true at
    # different moments - I had broken pc.yml between the two runs - but the
    # tool gave him no way to tell a stale verdict from a current one, and it
    # printed a bare `^` (from a YAML traceback) as the reason for a failure.
    #
    # Two guarantees now: every failure states a real reason, and the header
    # says WHAT was tested - so a verdict can be matched to a tree state.
    # ------------------------------------------------------------------
    try:
        head = subprocess.run(['git', 'rev-parse', '--short', 'HEAD'],
                              capture_output=True, text=True, cwd=str(ROOT))
        head = head.stdout.strip() or 'unknown'
        dirty = subprocess.run(['git', 'status', '--porcelain'],
                               capture_output=True, text=True, cwd=str(ROOT))
        dirty_n = len([ln for ln in dirty.stdout.splitlines() if ln.strip()])
    except OSError:
        head, dirty_n = 'unknown', -1

    width = max(len(r[0]) for r in rows)
    lines = [f'verified tree: HEAD {head}, {dirty_n} modified file(s)', '']
    for name, status, tail in rows:
        lines.append(f'{name:<{width}}  {status:<5}  {tail[:90]}')

    total = len(rows)
    lines.append('')
    if failures:
        lines.append(f'{failures} of {total} FAILED')
        lines.append('A FAIL above means the working tree is not in a releasable '
                     'state; re-run after fixing and compare the HEAD line.')
    else:
        lines.append(f'all {total} groups passed')

    text = '\n'.join(lines)
    print(text)
    # Also write a file: this script's stdout is not reliably captured by every
    # harness, and a verdict nobody can read is not a verdict.
    try:
        (ROOT / 'build' / 'verify_all.txt').parent.mkdir(exist_ok=True)
        (ROOT / 'build' / 'verify_all.txt').write_text(text + '\n',
                                                       encoding='utf-8')
    except OSError:
        pass
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
