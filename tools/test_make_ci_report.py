"""Fixture test for tools/make_ci_report.py against a realistic failing build."""
import json
import os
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
            # new: the worst error leads, before the title
            ('first error block present', '## First error' in rep),
            ('first error is before the title',
             rep.index('## First error') < rep.index('# spd_mcu CI report')),
            ('first error names a real file',
             'src/compat/json.cpp:21:' in rep.split('## First error')[1]),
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

    # Empty artifacts: must produce NOTHING-but-an-explanation, not a full
    # report claiming 0 errors. An empty report that carries an Outcomes table
    # reads as "the build was clean", which is a lie by omission.
    with tempfile.TemporaryDirectory() as tmp:
        empty = Path(tmp) / 'nothing'
        empty.mkdir()
        r = subprocess.run([sys.executable, str(TOOL), str(empty)],
                           capture_output=True, text=True)
        ok = (r.returncode == 0
              and '# Nothing to report' in r.stdout
              and 'Outcomes' not in r.stdout
              and 'First error' not in r.stdout
              and 'Did it compile' not in r.stdout)
        print(f"{'PASS' if ok else 'FAIL'}  empty artifacts -> "
              f"'Nothing to report', no false tables")
        if not ok:
            failures += 1
            print(r.stdout[:600])

    # Nonexistent path: same treatment, must not raise.
    with tempfile.TemporaryDirectory() as tmp:
        missing = Path(tmp) / 'does-not-exist'
        r = subprocess.run([sys.executable, str(TOOL), str(missing)],
                           capture_output=True, text=True)
        ok = (r.returncode == 0
              and '# Nothing to report' in r.stdout)
        print(f"{'PASS' if ok else 'FAIL'}  missing dir -> 'Nothing to report'")
        if not ok:
            failures += 1

    # ---- SHA provenance -------------------------------------------------
    # A stale branch looks identical to a fresh one. If the SHA recorded in the
    # artifacts differs from the SHA the report is generated from, the report
    # must say so loudly at the top.
    def run_with_sha(log_text, env_sha):
        t = tempfile.mkdtemp()
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        (art / 'pc' / 'build.log').write_text(log_text)
        env = dict(os.environ)
        env['GITHUB_SHA'] = env_sha
        r = subprocess.run([sys.executable, str(TOOL), str(art)],
                           capture_output=True, text=True, env=env)
        return r.stdout, t

    import shutil as _sh
    # matching SHA: no warning
    out, t = run_with_sha("commit: aaaaaaaaaaaaaaaa\nconfigure ok\n",
                          'aaaaaaaaaaaaaaaa')
    ok = '[!WARNING]' not in out and 'same' in out
    print(f"{'PASS' if ok else 'FAIL'}  matching SHA -> no warning")
    if not ok:
        failures += 1
        print(out[:400])
    _sh.rmtree(t, ignore_errors=True)

    # differing SHA: warning at the very top
    out, t = run_with_sha("commit: bbbbbbbbbbbbbbbb\nconfigure ok\n",
                          'aaaaaaaaaaaaaaaa')
    ok = ('[!WARNING]' in out
          and 'DIFFERENT' in out
          and out.index('[!WARNING]') < out.index('# spd_mcu CI report'))
    print(f"{'PASS' if ok else 'FAIL'}  differing SHA -> banner above the title")
    if not ok:
        failures += 1
        print(out[:600])
    _sh.rmtree(t, ignore_errors=True)

    # abbreviated SHA must still count as a match
    out, t = run_with_sha("commit: aaaaaaaa\nconfigure ok\n",
                          'aaaaaaaaaaaaaaaa')
    ok = '[!WARNING]' not in out
    print(f"{'PASS' if ok else 'FAIL'}  abbreviated SHA matches")
    if not ok:
        failures += 1
    _sh.rmtree(t, ignore_errors=True)

    # ---- did-it-compile: the three facts that used to print identically ----
    # "compiled N units, 0 errors" / "compiled N units, M errors" /
    # "no compilation was attempted". Six rounds of wrong diagnoses came from
    # these being indistinguishable.
    def run_did_compile(stages: str | None, log: str | None):
        t = tempfile.mkdtemp()
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        if log is not None:
            (art / 'pc' / 'build.log').write_text(log)
        if stages is not None:
            (art / 'pc' / 'stages.env').write_text(stages)
        r = subprocess.run([sys.executable, str(TOOL), str(art)],
                           capture_output=True, text=True)
        return r.stdout, t

    STAGES_OK = ('leg=gcc-release\nconfigure=success\nbuild=success\n'
                 'tests=success\nctest=pass\ncmake_invoked=true\n')

    # case 1: compiled, no errors
    out, t = run_did_compile(STAGES_OK, 'pc job started\n')
    ok = ('Compiled' in out and '0 errors' in out
          and 'No compilation was attempted' not in out)
    print(f"{'PASS' if ok else 'FAIL'}  did-compile: clean build says "
          f"'compiled N units, 0 errors'")
    if not ok:
        failures += 1
        print(out[:600])
    _sh.rmtree(t, ignore_errors=True)

    # case 2: cmake never invoked -> must NOT say 0 errors are good news
    out, t = run_did_compile(
        'leg=gcc-release\nconfigure=pending\nbuild=pending\n'
        'tests=pending\nctest=pending\ncmake_invoked=false\n',
        'pc job started\n')
    ok = ('No compilation was attempted' in out
          and 'Compiled' not in out)
    print(f"{'PASS' if ok else 'FAIL'}  did-compile: never invoked says "
          f"'no compilation was attempted'")
    if not ok:
        failures += 1
        print(out[:600])
    _sh.rmtree(t, ignore_errors=True)

    # case 3: no stage record at all -> must not claim a clean build
    out, t = run_did_compile(None, '')
    ok = ('No compilation was attempted' in out
          or 'unverified' in out)
    print(f"{'PASS' if ok else 'FAIL'}  did-compile: missing record is not "
          f"treated as clean")
    if not ok:
        failures += 1
        print(out[:600])
    _sh.rmtree(t, ignore_errors=True)

    # case 4: compiled WITH errors
    out, t = run_did_compile(
        STAGES_OK,
        'src/x.cpp:1:1: error: something broke\n')
    ok = 'error(s)' in out and 'Compiled' in out
    print(f"{'PASS' if ok else 'FAIL'}  did-compile: failing build says "
          f"'compiled N units, M errors'")
    if not ok:
        failures += 1
        print(out[:600])
    _sh.rmtree(t, ignore_errors=True)

    # case 5: the stage table is rendered per leg
    out, t = run_did_compile(STAGES_OK, '')
    ok = '| leg | cmake invoked |' in out and 'gcc-release' in out
    print(f"{'PASS' if ok else 'FAIL'}  did-compile: per-leg stage table")
    if not ok:
        failures += 1
    _sh.rmtree(t, ignore_errors=True)

    # case 6: status.json must carry the structured build block
    with tempfile.TemporaryDirectory() as t:
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        (art / 'pc' / 'stages.env').write_text(STAGES_OK)
        (art / 'pc' / 'build.log').write_text('')
        st = Path(t) / 'status.json'
        subprocess.run([sys.executable, str(TOOL), str(art),
                        '--status-out', str(st)],
                       capture_output=True, text=True)
        try:
            doc = json.loads(st.read_text())
            b = doc.get('build', {})
            ok = (b.get('attempted') is True
                  and 'compiled_translation_units' in b
                  and isinstance(b.get('legs'), list)
                  and b['legs']
                  and b['legs'][0].get('name') == 'gcc-release'
                  and b['legs'][0].get('cmake_invoked') is True)
        except Exception as exc:  # noqa: BLE001
            ok = False
            print(f'      status.json invalid: {exc}')
        print(f"{'PASS' if ok else 'FAIL'}  did-compile: status.json has "
              f"structured build block with attempted=true")
        if not ok:
            failures += 1
            print(st.read_text()[:700])

    # case 7: attempted=false must be explicit
    with tempfile.TemporaryDirectory() as t:
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        (art / 'pc' / 'stages.env').write_text(
            'leg=gcc-release\nconfigure=pending\nbuild=pending\n'
            'cmake_invoked=false\n')
        (art / 'pc' / 'build.log').write_text('')
        st = Path(t) / 'status.json'
        subprocess.run([sys.executable, str(TOOL), str(art),
                        '--status-out', str(st)],
                       capture_output=True, text=True)
        doc = json.loads(st.read_text())
        ok = doc.get('build', {}).get('attempted') is False
        print(f"{'PASS' if ok else 'FAIL'}  did-compile: status.json reports "
              f"attempted=false when cmake never ran")
        if not ok:
            failures += 1

    # The scenario that matters at 1300 TUs: ONE missing shim method breaking
    # many files. It must collapse to a single cause, not N entries.
    with tempfile.TemporaryDirectory() as t:
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        lines = []
        # 12 files, each with the same underlying error (different member),
        # plus one genuinely distinct error in one file.
        for f in range(12):
            lines.append(
                f"src/game/M{f}.cpp:10:5: error: no member named 'method{f}' "
                f"in 'spd::String'")
        lines.append(
            "src/game/Only.cpp:7:1: error: 'speed' cannot be used as a function")
        (art / 'pc' / 'build.log').write_text('\n'.join(lines))
        r = subprocess.run([sys.executable, str(TOOL), str(art)],
                           capture_output=True, text=True)
        rep = r.stdout
        causes_block = rep.split('## Root causes')[1].split('---')[0] \
            if '## Root causes' in rep else ''
        checks = [
            ('causes: section present', '## Root causes' in rep),
            ('causes: 12-file cause collapses to ONE entry',
             causes_block.count('affects 12 files') == 1),
            ('causes: cause lists the affected files',
             'src/game/M0.cpp' in causes_block),
            ('causes: single-file cause excluded from the cause list',
             'speed' not in causes_block),
            ('causes: narrow-cause note present',
             'fewer than 3 files' in causes_block),
            ('causes: cause appears before per-file listing',
             rep.index('## Root causes')
             < rep.index('## Errors by file')),
            # a false merge would be worse than a miss: distinct wording must
            # stay distinct
            ('causes: distinct messages not merged',
             rep.count('### 1.') == 1),
            ('shape: breadth/depth stated', '## Shape of the failure' in rep),
        ]
        for name, ok in checks:
            print(f"{'PASS' if ok else 'FAIL'}  {name}")
            if not ok:
                failures += 1
                print(rep[:1200])

    # ---- shape: breadth (many 1-file causes) vs depth (one dominant cause) --
    with tempfile.TemporaryDirectory() as t:
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        lines = []
        for f in range(10):
            lines.append(
                f"src/game/B{f}.cpp:5:1: error: unique problem number {f} "
                f"here and nowhere else")
        (art / 'pc' / 'build.log').write_text('\n'.join(lines))
        r = subprocess.run([sys.executable, str(TOOL), str(art)],
                           capture_output=True, text=True)
        ok = 'Breadth problem' in r.stdout
        print(f"{'PASS' if ok else 'FAIL'}  shape: many 1-file causes -> breadth")
        if not ok:
            failures += 1
            print(r.stdout[:800])

    with tempfile.TemporaryDirectory() as t:
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        lines = []
        for f in range(9):
            lines.append(
                f"src/game/D{f}.cpp:5:1: error: no member named 'm{f}' "
                f"in 'spd::String'")
        lines.append("src/game/Other.cpp:1:1: error: a separate problem")
        (art / 'pc' / 'build.log').write_text('\n'.join(lines))
        r = subprocess.run([sys.executable, str(TOOL), str(art)],
                           capture_output=True, text=True)
        ok = 'Depth problem' in r.stdout
        print(f"{'PASS' if ok else 'FAIL'}  shape: one dominant cause -> depth")
        if not ok:
            failures += 1
            print(r.stdout[:800])

    # ---- false-merge regression -------------------------------------------
    # My first normaliser stripped decimal numbers, which collapsed
    #   "unique problem number 0" ... "unique problem number 9"
    # into ONE cause affecting 10 files. That is the worst failure this grouping
    # can have: it declares nine real problems solved. Numbers that are part of
    # the message's identity must survive normalisation.
    with tempfile.TemporaryDirectory() as t:
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        lines = [f"src/game/N{f}.cpp:1:1: error: arity mismatch with {f} "
                 f"arguments" for f in range(6)]
        (art / 'pc' / 'build.log').write_text('\n'.join(lines))
        r = subprocess.run([sys.executable, str(TOOL), str(art)],
                           capture_output=True, text=True)
        out = r.stdout
        ok = ('## Root causes' not in out
              and 'affects 6 files' not in out)
        print(f"{'PASS' if ok else 'FAIL'}  false-merge: distinct numbers do NOT "
              f"collapse into one cause")
        if not ok:
            failures += 1
            print(out[:900])

    # ---- run-tagged commit.txt: a stale record must not populate shas ----
    # The report runs on the MERGED tree, which includes files preserved from
    # earlier runs. Without the run= tag, an old commit.txt would make
    # artifact_shas confidently wrong - worse than absent.
    def run_with_commit(commit_text, run_id='9999', sha='aaaaaaaaaaaaaaaa'):
        t = tempfile.mkdtemp()
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        (art / 'pc' / 'commit.txt').write_text(commit_text)
        (art / 'pc' / 'build.log').write_text('')
        env = dict(os.environ)
        env['GITHUB_SHA'] = sha
        env['GITHUB_RUN_ID'] = run_id
        st = Path(t) / 'status.json'
        r = subprocess.run([sys.executable, str(TOOL), str(art),
                            '--status-out', str(st)],
                           capture_output=True, text=True, env=env)
        return r.stdout, json.loads(st.read_text()), t

    # current run: accepted
    out, doc, t = run_with_commit('bbbbbbbbbbbbbbbb\nrun=9999\n')
    ok = doc.get('artifact_shas') == ['bbbbbbbbbbbbbbbb']
    print(f"{'PASS' if ok else 'FAIL'}  commit tag: matching run= is accepted")
    if not ok:
        failures += 1
        print(json.dumps(doc.get('artifact_shas')))
    _sh.rmtree(t, ignore_errors=True)

    # stale run: ignored, and counted
    out, doc, t = run_with_commit('bbbbbbbbbbbbbbbb\nrun=1111\n')
    ok = (doc.get('artifact_shas') == []
          and doc.get('stale_commit_records_ignored') == 1
          and 'unknown' in out)
    print(f"{'PASS' if ok else 'FAIL'}  commit tag: stale run= is IGNORED and "
          f"reported as unknown")
    if not ok:
        failures += 1
        print(json.dumps({k: doc.get(k) for k in
                          ('artifact_shas', 'stale_commit_records_ignored')}))
    _sh.rmtree(t, ignore_errors=True)

    # legacy single-line file: still accepted (cannot be dated)
    out, doc, t = run_with_commit('bbbbbbbbbbbbbbbb\n')
    ok = doc.get('artifact_shas') == ['bbbbbbbbbbbbbbbb']
    print(f"{'PASS' if ok else 'FAIL'}  commit tag: legacy untagged file still "
          f"accepted")
    if not ok:
        failures += 1
    _sh.rmtree(t, ignore_errors=True)

    # ---- inventory: "empty artifact" must not be confused with "no payloads"
    # status.json once reported files: [] for an artifact that DID have content,
    # because it listed only recognised build outputs. That misreading cost a
    # round of diagnosis.
    with tempfile.TemporaryDirectory() as t:
        art = Path(t) / 'a'
        (art / 'pc-gcc-release').mkdir(parents=True)
        (art / 'pc-gcc-release' / 'stages.env').write_text(
            'leg=gcc-release\ncmake_invoked=true\n')
        (art / 'pc-gcc-release' / 'commit.txt').write_text('abc123\n')
        st = Path(t) / 'status.json'
        r = subprocess.run([sys.executable, str(TOOL), str(art),
                            '--status-out', str(st)],
                           capture_output=True, text=True)
        doc = json.loads(st.read_text())
        files = doc.get('all_published_files', [])
        ok = (len(files) >= 2
              and any('stages.env' in f for f in files)
              and any('commit.txt' in f for f in files))
        print(f"{'PASS' if ok else 'FAIL'}  inventory: all_published_files lists "
              f"ALL published files, not just payloads ({len(files)} found)")
        if not ok:
            failures += 1
            print(json.dumps(doc, indent=2)[:600])
        # and the report must not claim the bundle was empty
        ok2 = 'No files were published at all' not in r.stdout
        print(f"{'PASS' if ok2 else 'FAIL'}  inventory: non-empty bundle is not "
              f"reported as empty")
        if not ok2:
            failures += 1

    # ---- the third owned path: pc-windows --------------------------------
    # The Windows exe is `spd_pc.exe`, not `spd_pc`. Without recognising it the
    # report would only ever say "pc/spd_pc missing" and never mention the
    # artifact the Windows job actually publishes.
    with tempfile.TemporaryDirectory() as t:
        art = Path(t) / 'a'
        (art / 'pc-windows').mkdir(parents=True)
        (art / 'pc-windows' / 'spd_pc.exe').write_bytes(b'MZ')
        (art / 'pc-windows' / 'SDL2.dll').write_bytes(b'dll')
        (art / 'pc-windows' / 'SDL3.dll').write_bytes(b'dll')
        (art / 'pc-windows' / 'build.log').write_text('windows configure ok\n')
        st = Path(t) / 'status.json'
        r = subprocess.run([sys.executable, str(TOOL), str(art),
                            '--status-out', str(st)],
                           capture_output=True, text=True)
        doc = json.loads(st.read_text())
        checks = [
            ('windows: exe outcome present',
             '| `pc-windows/spd_pc.exe` | present |' in r.stdout),
            ('windows: exe inferred in status',
             doc.get('inferred', {}).get('pc_windows_binary') is True),
            ('windows: exe is a payload file',
             'spd_pc.exe' in doc.get('payload_files', [])),
            # sdl2-compat needs SDL3.dll too; every shipped file must be
            # inventoried so "empty artifact" cannot be confused with "only
            # the exe was downloaded".
            ('windows: SDL3.dll inventoried',
             'pc-windows/SDL3.dll' in doc.get('all_published_files', [])),
            ('windows: linux binary still reported missing',
             '| `pc/spd_pc` | **missing** |' in r.stdout),
        ]
        for name, ok in checks:
            print(f"{'PASS' if ok else 'FAIL'}  {name}")
            if not ok:
                failures += 1

    # truly empty bundle must be called out
    with tempfile.TemporaryDirectory() as t:
        art = Path(t) / 'a'
        art.mkdir(parents=True)
        r = subprocess.run([sys.executable, str(TOOL), str(art)],
                           capture_output=True, text=True)
        ok = ('# Nothing to report' in r.stdout
              and 'no artifacts' in r.stdout.lower())
        print(f"{'PASS' if ok else 'FAIL'}  inventory: genuinely empty bundle is "
              f"called out as 'nothing to report'")
        if not ok:
            failures += 1

    # 40 files x 30 errors each = 1200 distinct errors. With a per-file cap of
    # 12 and a total cap of 120, the report must stay triageable AND must still
    # report the true count per file, so nothing is silently hidden.
    with tempfile.TemporaryDirectory() as t:
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        lines = []
        for f in range(40):
            for e in range(30):
                lines.append(
                    f'src/game/File{f:02d}.cpp:{e + 1}:5: error: '
                    f'distinct problem {e} in file {f}')
        (art / 'pc' / 'build.log').write_text('\n'.join(lines))
        r = subprocess.run([sys.executable, str(TOOL), str(art)],
                           capture_output=True, text=True)
        rep = r.stdout
        shown = rep.count('distinct problem')
        checks = [
            ('budget: total shown is capped near 120', shown <= 130),
            ('budget: report stays short',
             len(rep.splitlines()) < 900),
            ('budget: true count per file preserved',
             '### `src/game/File00.cpp` (30)' in rep),
            ('budget: overflow is stated',
             'Budget reached' in rep or 'more in this file' in rep),
            ('budget: first error still leads', '## First error' in rep),
        ]
        for name, ok in checks:
            print(f"{'PASS' if ok else 'FAIL'}  {name} (shown={shown})")
            if not ok:
                failures += 1
                print(rep[:800])

    def run_with_liveness(live_text, env_sha):
        t = tempfile.mkdtemp()
        art = Path(t) / 'a'
        (art / 'pc').mkdir(parents=True)
        (art / 'pc' / 'build.log').write_text('configure ok\n')
        if live_text is not None:
            (art / 'pc-publish-ran.txt').write_text(live_text)
        env = dict(os.environ)
        env['GITHUB_SHA'] = env_sha
        r = subprocess.run([sys.executable, str(TOOL), str(art)],
                           capture_output=True, text=True, env=env)
        return r.stdout, t

    # no liveness file at all -> warn that nothing current has published
    out, t = run_with_liveness(None, 'aaaaaaaaaaaaaaaa')
    ok = 'ever *completed its first step*' in out or 'has ever' in out
    print(f"{'PASS' if ok else 'FAIL'}  no liveness file -> 'never ran' warning")
    if not ok:
        failures += 1
        print(out[:500])
    _sh.rmtree(t, ignore_errors=True)

    # current liveness -> reported as this commit
    out, t = run_with_liveness(
        'workflow=pc\ncommit=aaaaaaaaaaaaaaaa\n'
        'needs.build-and-test.result=success\n', 'aaaaaaaaaaaaaaaa')
    ok = "**this commit's** publish job ran" in out
    print(f"{'PASS' if ok else 'FAIL'}  current liveness -> this commit")
    if not ok:
        failures += 1
        print(out[:500])
    _sh.rmtree(t, ignore_errors=True)

    # stale liveness -> must NOT be presented as proof, and must warn
    out, t = run_with_liveness(
        'workflow=pc\ncommit=bbbbbbbbbbbbbbbb\n', 'aaaaaaaaaaaaaaaa')
    ok = ('older run' in out
          and 'None of the liveness records match this commit' in out)
    print(f"{'PASS' if ok else 'FAIL'}  stale liveness -> flagged as stale")
    if not ok:
        failures += 1
        print(out[:600])
    _sh.rmtree(t, ignore_errors=True)

    print()
    if failures:
        print(f"{failures} check(s) failed")
        return 1
    print("all report-generator checks passed")
    return 0


if __name__ == '__main__':
    sys.exit(main())
