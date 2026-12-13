"""Prove every checker fails cleanly when a Python dependency is missing.

The bug this guards, which cost ten CI rounds: `check_workflows.py` imported
PyYAML at module level. CI's `actions/setup-python` does not install it, so the
checker died with a raw traceback, `static-checks` failed, `build-and-test` was
never scheduled because it declared `needs: [static-checks]`, nothing compiled,
and every downstream diagnostic correctly reported on a build that never ran.

Two lessons, both testable:

  1. A checker must never fail for an ENVIRONMENTAL reason without saying so.
     A traceback says "the checker is broken"; the message must say "this
     environment is missing X", because those send you to different places.

  2. A checker must never be able to block compilation. This test asserts the
     workflow does not gate the build job on the static checks.

This test runs the checkers with an empty import path for yaml, simulating a
fresh environment without the dependency installed.
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Any checker that imports a third-party module must handle its absence.
GUARDED = ['check_workflows.py']

# Modules the checkers legitimately need beyond the stdlib.
THIRD_PARTY = ['yaml']


def run_without(script: Path, blocked: list[str]):
    """Run a script with the given modules made unimportable.

    Uses a real directory shadow: a package directory with the same name whose
    __init__ raises ImportError. That works on every Python version, unlike the
    removed `find_module` meta-path hook (which silently did nothing on 3.12 and
    made this test pass for the wrong reason).
    """
    with tempfile.TemporaryDirectory() as t:
        for mod in blocked:
            d = Path(t) / mod
            d.mkdir()
            (d / '__init__.py').write_text(
                f'raise ImportError("{mod} blocked for test")\n',
                encoding='utf-8')
        env = dict(os.environ)
        env['PYTHONPATH'] = t + (os.pathsep + env['PYTHONPATH']
                                 if env.get('PYTHONPATH') else '')
        r = subprocess.run([sys.executable, str(script)],
                           capture_output=True, text=True, env=env)
        return r.returncode, (r.stdout or '') + (r.stderr or '')


def main() -> int:
    failures = 0

    for name in GUARDED:
        script = ROOT / 'tools' / name
        if not script.exists():
            print(f"SKIP  {name} (absent)")
            continue
        code, out = run_without(script, THIRD_PARTY)
        # Must exit nonzero (it cannot do its job) ...
        fails = code != 0
        # ... but with a readable explanation, not a traceback.
        readable = ('needs PyYAML' in out or 'ENVIRONMENT problem' in out)
        no_traceback = 'Traceback (most recent call last)' not in out
        names_env = ('pip install' in out)
        ok = fails and readable and no_traceback and names_env
        print(f"{'PASS' if ok else 'FAIL'}  {name}: missing dependency -> "
              f"readable message, no traceback")
        if not ok:
            failures += 1
            print(f"      exit={code} readable={readable} "
                  f"no_traceback={no_traceback} names_env={names_env}")
            print('      ' + out.strip().replace('\n', '\n      ')[:500])

    # The build job must not be gated on the static checks.
    try:
        import yaml
    except ImportError:
        print("SKIP  workflow gating check (PyYAML unavailable here)")
    else:
        for wf in ('pc.yml', 'pico.yml'):
            path = ROOT / '.github' / 'workflows' / wf
            doc = yaml.safe_load(path.read_text(encoding='utf-8'))
            jobs = doc.get('jobs', {})
            build = jobs.get('build-and-test') or jobs.get('firmware') or {}
            needs = build.get('needs') or []
            ok = 'static-checks' not in needs
            print(f"{'PASS' if ok else 'FAIL'}  {wf}: build job is NOT gated on "
                  f"static-checks (needs={needs})")
            if not ok:
                failures += 1
                print("      A lint or environment failure here would block "
                      "compilation and hide every real error.")

    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print("dependency-failure handling verified")
    return 0


if __name__ == '__main__':
    sys.exit(main())
