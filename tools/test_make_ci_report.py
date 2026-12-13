"""Fixture test for tools/make_ci_report.py against a realistic failing build."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOL = ROOT / 'tools' / 'make_ci_report.py'

BUILD_LOG = """\
-- The CXX compiler identification is GNU 13.2.0
-- Detecting CXX compiler ABI info
-- Detecting CXX compiler ABI info - done
[1/24] Building CXX object CMakeFiles/spd_core.dir/src/compat/json.cpp.o
/home/runner/work/spd_mcu/spd_mcu/src/compat/json.cpp:21:14: error: invalid initialization of reference of type 'spd::json::Member&' from 'spd::json::Value*'
/home/runner/work/spd_mcu/spd_mcu/src/compat/json.cpp:85:33: error: request for member 'key' in 'members_[k]', which is of pointer type 'Value* const'
/home/runner/work/spd_mcu/spd_mcu/src/compat/json.cpp:92:18: error: request for member 'val' in 'members_[idx]', which is of pointer type 'Value*'
/home/runner/work/spd_mcu/spd_mcu/src/compat/json.cpp:85:33: error: request for member 'key' in 'members_[k]', which is of pointer type 'Value* const'
[2/24] Building CXX object CMakeFiles/spd_core.dir/src/compat/json.cpp.o
2026-12-13T03:11:22.1234567Z /home/runner/work/spd_mcu/spd_mcu/src/compat/compat.cpp:136:22: error: cannot convert 'const char*' to '__va_list_tag*'
/home/runner/work/spd_mcu/spd_mcu/third_party/miniz/miniz.h:115:10: fatal error: miniz_export.h: No such file or directory
[3/24] Linking CXX executable bin/spd_pc
/usr/bin/ld: CMakeFiles/spd_pc.dir/src/main_pc.cpp.o: undefined reference to `hal_display_init'
collect2: error: ld returned 1 exit status
"""

CTEST_LOG = """\
Test project /home/runner/work/spd_mcu/spd_mcu/build/ci-linux
    Start 1: smoke
1/2 Test #1: smoke ............................   Passed    0.01 sec
    Start 2: compat
2/2 Test #2: compat ...........................***Failed    0.03 sec
Assertion failed: s.length() == 9
"""


def main():
    failures = 0

    with tempfile.TemporaryDirectory() as tmp:
        art = Path(tmp) / 'artifacts'
        (art / 'pc-logs-gcc-release').mkdir(parents=True)
        (art / 'pc-logs-gcc-release' / 'build.log').write_text(BUILD_LOG)
        (art / 'pc-logs-gcc-release' / 'ctest.log').write_text(CTEST_LOG)
        (art / 'pico-uf2').mkdir(parents=True)
        (art / 'pico-uf2' / 'spd_pico.uf2').write_bytes(b'\x00' * 64)
        (art / 'pico-uf2' / 'size.txt').write_text('text 1234 data 56 bss 78\n')
        status = Path(tmp) / 'status.json'

        r = subprocess.run(
            [sys.executable, str(TOOL), str(art), '--status-out', str(status)],
            capture_output=True, text=True)
        if r.returncode != 0:
            failures += 1
            print(f"FAIL exit={r.returncode}\n{r.stderr}")

        rep = r.stdout

        checks = [
            ('header', '# spd_mcu CI report' in rep),
            ('json.cpp grouped', '### `src/compat/json.cpp` (3)' in rep),
            ('compat.cpp found', '### `src/compat/compat.cpp` (1)' in rep),
            ('miniz found', 'miniz.h' in rep and 'miniz_export.h' in rep),
            ('link error found', '(link)' in rep),
            ('path scrubbed', '/home/runner' not in rep),
            ('timestamp scrubbed', '2026-12-13T03:11' not in rep),
            ('ninja noise removed', '[1/24]' not in rep),
            ('noise dash removed', '-- Detecting' not in rep),
            ('dedup applied', rep.count("request for member 'key'") == 1),
            ('uf2 detected', '| `pico/spd_pico.uf2` | present |' in rep),
            ('pc binary missing', '| `pc/spd_pc` | **missing** |' in rep),
            ('inline errors shown', 'json.cpp:21:' in rep),
        ]
        for name, ok in checks:
            print(f"{'PASS' if ok else 'FAIL'}  {name}")
            if not ok:
                failures += 1

        # status.json must be valid and survive an all-failed run
        try:
            st = json.loads(status.read_text())
            print(f"PASS  status.json valid ({st['error_count']} errors)")
            if st['error_count'] < 4:
                failures += 1
                print("FAIL  status.json error_count too low")
        except Exception as exc:
            failures += 1
            print(f"FAIL  status.json invalid: {exc}")

    # Empty artifacts: must still produce a report and exit 0.
    with tempfile.TemporaryDirectory() as tmp:
        empty = Path(tmp) / 'nothing'
        empty.mkdir()
        r = subprocess.run([sys.executable, str(TOOL), str(empty)],
                           capture_output=True, text=True)
        ok = r.returncode == 0 and '# spd_mcu CI report' in r.stdout
        print(f"{'PASS' if ok else 'FAIL'}  empty artifacts still reports")
        if not ok:
            failures += 1

    # Nonexistent path: must not raise.
    with tempfile.TemporaryDirectory() as tmp:
        missing = Path(tmp) / 'does-not-exist'
        r = subprocess.run([sys.executable, str(TOOL), str(missing)],
                           capture_output=True, text=True)
        ok = r.returncode == 0 and '# spd_mcu CI report' in r.stdout
        print(f"{'PASS' if ok else 'FAIL'}  missing dir tolerated")
        if not ok:
            failures += 1

    print()
    if failures:
        print(f"{failures} check(s) failed")
        return 1
    print("all report-generator checks passed")
    return 0


if __name__ == '__main__':
    sys.exit(main())
