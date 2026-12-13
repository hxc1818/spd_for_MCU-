"""Fixture test for tools/build_stats.py against a synthetic .ninja_log.

The log format is tab separated with a v5 header; a naive parser that splits on
whitespace gets the output path wrong and reports garbage. This pins both the
parsing and the derived numbers (wall time, parallelism, slowest-N ordering).
"""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOL = ROOT / 'tools' / 'build_stats.py'

# start end mtime output command_hash
LOG = """# ninja log v5
0\t100\t1700000000\tCMakeFiles/spd_core.dir/src/compat/java_string.cpp.o\tabc123
100\t5000\t1700000001\tCMakeFiles/spd_core.dir/src/game/Level.cpp.o\tdef456
150\t800\t1700000002\tCMakeFiles/spd_core.dir/src/game/Rect.cpp.o\tghi789
5000\t5600\t1700000003\tCMakeFiles/spd_core.dir/src/compat/json.cpp.o\tjkl012
5600\t5900\t1700000004\tbin/spd_pc\tmno345
5900\t6100\t1700000005\tlibspd_core.a\tpqr678
"""


def run(log_path: Path, *extra):
    r = subprocess.run([sys.executable, str(TOOL), str(log_path), *extra],
                       capture_output=True, text=True)
    return r.returncode, r.stdout, r.stderr


def main() -> int:
    failures = 0

    with tempfile.TemporaryDirectory() as t:
        p = Path(t) / '.ninja_log'
        p.write_text(LOG)

        code, out, err = run(p, '--json')
        if code != 0:
            print(f"FAIL exit={code} {err}")
            return 1
        stats = json.loads(out)

        checks = [
            ('parses 6 edges', stats['edges'] == 6),
            ('counts 4 compiles', stats['compiles'] == 4),
            ('wall time from first start to last end',
             stats['wall_ms'] == 6100),
            ('busy time is the sum of edges',
             stats['busy_ms'] == 100 + 4900 + 650 + 600 + 300 + 200),
            ('slowest TU is Level.cpp',
             stats['slowest'][0]['file'].endswith('Level.cpp.o')),
            ('slowest TU cost is 4900ms', stats['slowest'][0]['ms'] == 4900),
            ('link time captured', stats['link_ms'] == 300),
            ('parallelism is a ratio > 1',
             stats['parallelism'] > 1.0),
        ]
        for name, ok in checks:
            print(f"{'PASS' if ok else 'FAIL'}  {name}")
            if not ok:
                failures += 1
                print('      ' + json.dumps(stats, indent=6).replace('\n', '\n      '))

        # markdown must be valid and lead with the wall time
        code, out, err = run(p)
        md_ok = (code == 0
                 and '## Build cost' in out
                 and 'wall time' in out
                 and 'Level.cpp.o' in out
                 and '| ms | unit |' in out)
        print(f"{'PASS' if md_ok else 'FAIL'}  markdown output")
        if not md_ok:
            failures += 1
            print(out[:500])

    # absent log must not raise and must say so
    with tempfile.TemporaryDirectory() as t:
        code, out, err = run(Path(t) / 'nothing')
        ok = code == 0 and 'not measured' in out
        print(f"{'PASS' if ok else 'FAIL'}  missing log degrades gracefully")
        if not ok:
            failures += 1

    # a truncated/garbage log must not raise
    with tempfile.TemporaryDirectory() as t:
        p = Path(t) / '.ninja_log'
        p.write_text('# ninja log v5\ngarbage line\n1\t2\n\t\t\t\n')
        code, out, err = run(p, '--json')
        stats = json.loads(out)
        ok = code == 0 and (stats['available'] is False or stats['edges'] == 0)
        print(f"{'PASS' if ok else 'FAIL'}  garbage log tolerated")
        if not ok:
            failures += 1

    print()
    if failures:
        print(f"{failures} case(s) failed")
        return 1
    print("all build-stats cases behaved as expected")
    return 0


if __name__ == '__main__':
    sys.exit(main())
