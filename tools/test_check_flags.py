"""Prove tools/check_flags.py catches a forbidden flag and ignores prose.

Builds synthetic compile_commands.json fixtures and asserts the checker's exit
code, so the guard is tested rather than trusted.
"""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHECKER = ROOT / 'tools' / 'check_flags.py'

BASE = 'cc -std=c++17 -fno-fast-math -ffp-contract=off -O2 -c {f} -o {f}.o'

CASES = [
    # (name, commands, expected_exit)
    ('clean', [BASE.format(f='a.cpp'), BASE.format(f='b.cpp')], 0),
    ('fast-math', ['cc -O2 -ffast-math -ffp-contract=off -c a.cpp'] + [BASE.format(f='b.cpp')], 1),
    ('ofast', ['cc -Ofast -ffp-contract=off -c a.cpp'], 1),
    ('finite-only', ['cc -O2 -ffinite-math-only -ffp-contract=off -c a.cpp'], 1),
    ('fp-fast-msvc', ['cl /O2 /fp:fast /c a.cpp'], 1),
    # prose must not trip it: the flag word appears but not as a token
    ('prose-ok', ['cc -O2 -ffp-contract=off -DMSG="never use -Ofast" -c a.cpp'], 0),
    # missing -ffp-contract=off must be reported
    ('no-contract', ['cc -O2 -c a.cpp'], 1),
    # third_party and pico-sdk are exempt from the -ffp-contract requirement
    ('third-party', ['cc -O2 -c third_party/miniz/miniz.c'], 0),
    ('pico-sdk-cpp', ['cc -O2 -c build/ci-pico/pico-sdk/src/foo.cpp'], 0),
    # Assembly has no FP expressions to contract, but forbidden flags still apply.
    ('assembly-ok', ['cc -O2 -c build/ci-pico/pico-sdk/src/boot_stage2.S'], 0),
    ('assembly-bad', ['cc -O2 -ffast-math -c build/ci-pico/pico-sdk/src/boot_stage2.S'], 1),
]


def run(entries):
    with tempfile.TemporaryDirectory() as tmp:
        p = Path(tmp) / 'compile_commands.json'
        p.write_text(json.dumps([
            {'directory': '/x', 'file': e['file'], 'command': e['command']}
            for e in entries
        ]))
        r = subprocess.run([sys.executable, str(CHECKER), str(p)],
                           capture_output=True, text=True)
        return r.returncode, r.stdout + r.stderr


def main():
    failures = 0
    for name, cmds, want in CASES:
        entries = [{'file': f'f{i}.cpp', 'command': c} for i, c in enumerate(cmds)]
        # Use the real filename from the command so third_party/ is detected.
        for e, c in zip(entries, cmds):
            for tok in c.split():
                if tok.endswith(('.cpp', '.c', '.cc', '.cxx', '.S', '.s', '.asm')):
                    e['file'] = tok
                    break
        got, out = run(entries)
        ok = (got == want)
        print(f"{'PASS' if ok else 'FAIL'}  {name:<14} exit={got} want={want}")
        if not ok:
            failures += 1
            print('    ' + out.strip().replace('\n', '\n    '))
    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print(f"all {len(CASES)} cases behaved as expected")
    return 0


if __name__ == '__main__':
    sys.exit(main())
