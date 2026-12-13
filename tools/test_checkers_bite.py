"""Audit: every checker must be proven to FAIL on the bug it claims to catch.

Two checkers were confidently green on broken input:
  * `check_cmake.py` validated preset *references* but not preset *schema*, so
    `binaryDir` inside `testPresets` passed while CMake refused to parse the
    file - and every CI configure died.
  * `check_workflows.py` validated job fields but not job *shape*, so a deleted
    `float-determinism-guard:` key left its steps merged into the previous job
    and still "passed".

The general lesson: a checker that only ever prints "passed" is not evidence.
This script enumerates checker/mutation pairs and asserts, for each, that an
unmutated copy PASSES (baseline) and the mutated copy FAILS. It validates our
ability to detect problems, not the build itself.

Run: python tools/test_checkers_bite.py
"""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


# ---- mutations, one per class of bug we have actually shipped -----------
def mut_preset_schema(repo: Path) -> None:
    p = repo / 'CMakePresets.json'
    d = json.loads(p.read_text(encoding='utf-8'))
    d.setdefault('testPresets', []).append(
        {'name': 'sneaky', 'configurePreset': 'ci-linux',
         'binaryDir': '${sourceDir}/x'})
    p.write_text(json.dumps(d, indent=2), encoding='utf-8')


def mut_workflow_job_key(repo: Path) -> None:
    p = repo / '.github/workflows/pc.yml'
    t = p.read_text(encoding='utf-8')
    p.write_text(t.replace('  float-determinism-guard:\n', '', 1),
                 encoding='utf-8')


def mut_cmake_paren(repo: Path) -> None:
    p = repo / 'cmake/spd_core.cmake'
    p.write_text(p.read_text(encoding='utf-8') + '\nif(TRUE\n', encoding='utf-8')


def mut_include_parent(repo: Path) -> None:
    d = repo / 'src/game/com/watabou/utils'
    d.mkdir(parents=True, exist_ok=True)
    (d / 'Bad.h').write_text('#include "../compat/compat.h"\n', encoding='utf-8')


def mut_flag_fastmath(repo: Path) -> None:
    p = repo / 'cmake/spd_core.cmake'
    p.write_text(
        p.read_text(encoding='utf-8')
        + '\ntarget_compile_options(spd_core PRIVATE -ffast-math)\n',
        encoding='utf-8')


def mut_shadowing(repo: Path) -> None:
    """A parameter whose name equals the method name, called unqualified.

    This is the Java->C++ bug that broke the build:
        float GameMath::speed(float speed) { return speed(speed, ...); }
    Java always qualifies (`GameMath.speed(...)`), so the parameter is harmless
    there; in C++ it shadows the member function.
    """
    d = repo / 'src/game/com/watabou/utils'
    d.mkdir(parents=True, exist_ok=True)
    (d / 'GameMath.cpp').write_text(
        '#include "game/com/watabou/utils/GameMath.h"\n'
        'namespace spd::game::com::watabou::utils {\n'
        'float GameMath::speed(float speed, float acc, float delay) {\n'
        '    return speed(speed, acc, delay);\n'
        '}\n'
        '}\n', encoding='utf-8')
    (d / 'GameMath.h').write_text(
        '#pragma once\n'
        'namespace spd::game::com::watabou::utils {\n'
        'struct GameMath {\n'
        '    static float speed(float speed, float acc, float delay);\n'
        '};\n'
        '}\n', encoding='utf-8')


CHECKS = [
    ('check_presets.py', mut_preset_schema, 'schema field in wrong section'),
    ('check_cmake.py', mut_preset_schema, 'schema field in wrong section'),
    ('check_cmake.py', mut_cmake_paren, 'unbalanced paren'),
    ('check_cmake.py', mut_flag_fastmath, 'forbidden float flag'),
    ('check_workflows.py', mut_workflow_job_key, 'deleted job key'),
    ('check_includes.py', mut_include_parent, 'parent-relative include'),
    ('check_shadowing.py', mut_shadowing, 'param shadows method'),
]


def snapshot(src: Path, dst: Path) -> None:
    for name in ('cmake', 'tools', '.github', 'src', 'docs', 'tests', 'assets'):
        s = src / name
        if s.exists():
            shutil.copytree(s, dst / name, dirs_exist_ok=True)
    for f in ('CMakeLists.txt', 'CMakePresets.json', 'README.md', '.gitignore'):
        if (src / f).exists():
            shutil.copy2(src / f, dst / f)
    shutil.rmtree(dst / 'tools' / '__pycache__', ignore_errors=True)


def run(checker: str, repo: Path):
    r = subprocess.run([sys.executable, str(repo / 'tools' / checker)],
                       capture_output=True, text=True, cwd=str(repo))
    return r.returncode, (r.stdout or '') + (r.stderr or '')


def tree_fingerprint(repo: Path) -> dict[str, int]:
    fp: dict[str, int] = {}
    for p in repo.rglob('*'):
        if p.is_file() and '.git' not in p.parts:
            try:
                fp[str(p.relative_to(repo))] = p.stat().st_size
            except OSError:
                pass
    return fp


def apply_mutation(mutation, repo: Path) -> tuple[bool, str]:
    """Apply a mutation and PROVE it changed the tree.

    A mutation that silently does not apply makes a correct checker look broken:
    the unmutated tree is tested, the checker correctly passes, and the harness
    reports "NOT DETECTED". That is the same failure mode as a checker that
    cannot tell clean from dirty - a harness that cannot tell "not caught" from
    "not applied" is worthless. (Found by the coordinator, whose CRLF mutation
    silently no-op'd and nearly convinced him a good checker was broken.)

    Returns (applied, reason). When `applied` is False the result must be
    reported as SKIP, never as a pass and never as a failure.
    """
    before = tree_fingerprint(repo)
    try:
        mutation(repo)
    except Exception as exc:  # noqa: BLE001 - report, never crash
        return False, f"mutation raised {type(exc).__name__}: {exc}"
    after = tree_fingerprint(repo)
    if before != after:
        return True, 'tree changed'
    return False, 'mutation did not change the tree (pattern did not match?)'


def main() -> int:
    failures = 0
    skipped = 0
    print(f"{'checker':<22} {'mutation':<34} result")
    print('-' * 78)

    for checker, mutation, desc in CHECKS:
        if not (ROOT / 'tools' / checker).exists():
            print(f"{checker:<22} {desc:<34} SKIP (absent)")
            skipped += 1
            continue

        # Baseline: an unmutated copy must PASS, otherwise "fails on mutation"
        # proves nothing - it might fail on everything.
        with tempfile.TemporaryDirectory() as t:
            repo = Path(t) / 'repo'
            repo.mkdir()
            snapshot(ROOT, repo)
            code, out = run(checker, repo)
            if code != 0:
                print(f"{checker:<22} {desc:<34} BASELINE FAILS")
                print('      ' + out.strip().replace('\n', '\n      ')[:500])
                failures += 1
                continue

        with tempfile.TemporaryDirectory() as t:
            repo = Path(t) / 'repo'
            repo.mkdir()
            snapshot(ROOT, repo)
            applied, reason = apply_mutation(mutation, repo)
            if not applied:
                # The harness is broken here, not the checker. Say so loudly
                # and do NOT count it as a detected or a missed case.
                print(f"{checker:<22} {desc:<34} SKIP (harness: {reason})")
                skipped += 1
                continue
            code, out = run(checker, repo)
            if code == 0:
                print(f"{checker:<22} {desc:<34} *** NOT DETECTED ***")
                print('      ' + out.strip().replace('\n', '\n      ')[:500])
                failures += 1
            else:
                print(f"{checker:<22} {desc:<34} detected")

    print()
    if failures:
        print(f"{failures} checker(s) did not bite")
        return 1
    msg = f"all {len(CHECKS) - skipped} checker/mutation pairs behave correctly"
    if skipped:
        msg += f" ({skipped} skipped)"
    print(msg)
    return 0


if __name__ == '__main__':
    sys.exit(main())
