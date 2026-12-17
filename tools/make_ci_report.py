#!/usr/bin/env python3
"""Build the CI report published to the `ci-artifacts` orphan branch.

Input : a directory tree of downloaded CI artifacts (they land in per-artifact
        subdirectories, so this walks everything) plus any *.log files.
Output: `report.md` on stdout, and a summary on stderr.

Design rules, all of them learned the hard way:
  * Never raise. A crash here would hide the real build failure, which is the
    only reason the report exists. Every failure becomes a line in the report.
  * Always produce a report, even with no artifacts at all.
  * Deduplicate compiler errors and group them by file, because a single bad
    header produces hundreds of identical-looking lines and the swarm reads
    this to fix code.
  * Strip runner paths and timestamps so the output is stable across runs and
    diffable between two commits.
  * Cap the report length; the full log is published beside it.

Usage
    python tools/make_ci_report.py <artifacts-dir> [--status-out FILE]
                                   [--max-errors N] [--max-lines N]
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys
from pathlib import Path

# --------------------------------------------------------------------------
# Log scrubbing
# --------------------------------------------------------------------------

# Runner absolute paths -> the repo-relative form, so the report is readable
# and diffable. Ordered longest-first so /home/runner/work/repo/repo wins over
# /home/runner/work.
PATH_SCRUBS = [
    (re.compile(r'/home/runner/work/[^/\s]+/[^/\s]+/'), ''),
    (re.compile(r'/home/runner/work/'), ''),
    (re.compile(r'/__w/[^/\s]+/[^/\s]+/'), ''),
    (re.compile(r'[A-Za-z]:\\\\?[^:\s]*?\\spd_mcu\\'), ''),
    (re.compile(r'^\./'), ''),
]

TIMESTAMP = re.compile(
    r'^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}(?:\.\d+)?Z\s*')
ANSI = re.compile(r'\x1b\[[0-9;]*[A-Za-z]')
# CMake/Ninja status chatter and progress, not information.
NOISE = re.compile(
    r'^(?:--\s|\[\d+/\d+\]|ninja: |Consolidate compiler generated|'
    r'Building CXX object|Building C object|Linking CXX|'
    r'-- (?:Detecting|Check for working|The CXX compiler))')

# gcc/clang:  path/file.cpp:12:34: error: message
# msvc:       path\file.cpp(12): error C2065: message
GCC_DIAG = re.compile(
    r'^(?P<file>[^:\s][^:]*?\.(?:cpp|c|cc|cxx|h|hpp))(?::(?P<line>\d+))?'
    r'(?::(?P<col>\d+))?:\s*(?P<sev>error|fatal error|warning):\s*(?P<msg>.*)$')
MSVC_DIAG = re.compile(
    r'^(?P<file>[^(\s][^(]*?)\((?P<line>\d+)\):\s*'
    r'(?P<sev>error|warning)\s+(?P<code>[A-Z]+\d+)?:?\s*(?P<msg>.*)$')
LINK_ERROR = re.compile(
    r'^(?P<msg>(?:undefined reference to|multiple definition of|'
    r'cannot find -l|ld: |/usr/bin/ld:|collect2:|undefined symbol).*)$')


# --------------------------------------------------------------- causes ----
# At ~1300 translation units, ten files failing because of ONE missing shim
# method is one decision, not ten. Grouping by file was right at 16 TUs; at 300
# the useful unit is the root cause.
#
# Normalising is the hard part and it is deliberately conservative: strip
# identifiers and literals *inside quotes/backticks* so that
#     no member named 'foo' in 'spd::String'
#     no member named 'bar' in 'spd::HashSet<int>'
# collapse to one cause, while keeping the compiler's own wording so a reader
# can still recognise it. Over-normalising would merge genuinely different
# errors, which is worse than under-normalising: a false merge hides a real
# problem behind another one.
QUOTED = re.compile(r"'[^']*'|`[^`]*`")
HEX = re.compile(r'\b0x[0-9a-fA-F]+\b')
TEMPLATE_ARGS = re.compile(r'<[^<>]*>')
# Location noise that differs per file but is not part of the cause.
IN_FILE_NOTE = re.compile(
    r'\s*(?:note:|In (?:function|instantiation of|file included from|member '
    r'function).*)$')


def cause_key(msg: str) -> str:
    """Normalise a diagnostic into a root-cause key.

    What is stripped, and why, in priority order:

      * quoted identifiers/types  -> `'foo'`/`'bar'` in "no member named X in Y"
        are the per-site detail; the cause is the missing-member shape.
      * template arguments        -> `HashSet<int>` vs `HashSet<Foo>` is the
        same missing method.
      * hex addresses             -> vary per instantiation.

    What is deliberately KEPT:

      * decimal numbers. They are often part of the *identity* of the problem:
        stripping them collapsed "unique problem number 0" ... "number 9" into
        ONE cause affecting 10 files, which is a false merge - the exact failure
        this grouping must not commit, because it hides nine real problems
        behind one. Decimal digits in a compiler message are usually a count, an
        arity or an index, not noise.

    A false merge is worse than a missed merge: it sends the reader to fix one
    thing and declares the rest solved. So normalisation stays conservative and
    the cost of under-merging is accepted.
    """
    s = msg
    s = IN_FILE_NOTE.sub('', s)
    s = QUOTED.sub("'X'", s)     # identifiers/types inside quotes
    s = HEX.sub('0xN', s)
    s = TEMPLATE_ARGS.sub('<...>', s)
    s = re.sub(r'\s+', ' ', s).strip()
    # Truncate to a stable prefix: the tail of a long message often carries
    # per-site detail.
    return s[:160]

# Paths inside a scrubbed-message that we want to keep repo-relative.
KEEP_EXT = ('.cpp', '.c', '.h', '.hpp', '.md', '.txt', '.json', '.yml', '.log',
            '.py', '.java', '.cmake')


def scrub(line: str) -> str:
    line = ANSI.sub('', line).rstrip()
    line = TIMESTAMP.sub('', line)
    for pattern, repl in PATH_SCRUBS:
        line = pattern.sub(repl, line)
    return line


def diag_of(line: str):
    """Return (severity, file, line_no, message) or None."""
    m = GCC_DIAG.match(line)
    if m:
        sev = 'error' if m.group('sev') in ('error', 'fatal error') else 'warning'
        return sev, m.group('file'), m.group('line'), m.group('msg').strip()
    m = MSVC_DIAG.match(line)
    if m:
        return m.group('sev'), m.group('file'), m.group('line'), m.group('msg').strip()
    m = LINK_ERROR.match(line)
    if m:
        return 'error', '(link)', None, m.group('msg').strip()
    return None


# --------------------------------------------------------------------------
# Discovery
# --------------------------------------------------------------------------

def walk_artifacts(root: Path):
    """Return (logs, payloads, all_files).

    `payloads` is the map of interesting build outputs only. `all_files` is
    every published file, which is what "was the artifact empty?" actually
    needs - reporting the payload map as `files` made an artifact that held
    only logs look empty, and that misreading cost a round of diagnosis.
    """
    logs: list[Path] = []
    payloads: dict[str, Path] = {}
    all_files: list[str] = []
    if not root.exists():
        return logs, payloads, all_files
    for dirpath, _dirnames, filenames in os.walk(root):
        for name in filenames:
            p = Path(dirpath) / name
            low = name.lower()
            try:
                all_files.append(p.relative_to(root).as_posix())
            except ValueError:
                all_files.append(str(p))
            if low.endswith(('.log', '.txt')) and 'size' not in low:
                logs.append(p)
            # spd_pc.exe is the Windows build of spd_pc: same payload, different
            # platform spelling. Without it the pc-windows artifact is invisible
            # to the Outcomes table.
            if low in ('spd_pc', 'spd_pc.exe',
                       'spd_pico.uf2', 'spd_pico.elf', 'spd_pico.bin'):
                payloads[low] = p
            elif low.endswith(('.uf2', '.elf')):
                payloads.setdefault(low, p)
    return sorted(logs), payloads, sorted(all_files)


def job_status_from_files(files: dict[str, Path], logs: list[Path]) -> dict:
    """Infer outcomes from artifacts, not from job conclusions.

    A `continue-on-error` job still reports `success` on the workflow level in
    some configurations, so presence of files is the honest signal.
    """
    def any_log_matching(*needles: str) -> bool:
        for p in logs:
            low = p.name.lower()
            if any(n in low for n in needles):
                return True
        return False

    return {
        'pc_binary': 'spd_pc' in files,
        'pc_windows_binary': 'spd_pc.exe' in files,
        'pc_ctest_log': any_log_matching('ctest'),
        'pico_uf2': 'spd_pico.uf2' in files,
        'pico_elf': 'spd_pico.elf' in files,
    }


def read_stage_records(root: Path) -> list[dict]:
    """Read out/pc/stages.env files written by the workflow at each stage.

    This is the ONLY trustworthy source for "did a compile actually happen".
    Inferring it from error counts is what produced six rounds of wrong
    diagnoses: "0 errors" is printed identically whether the compiler ran and
    succeeded or was never invoked at all.
    """
    records: list[dict] = []
    for p in sorted(root.rglob('stages.env')):
        rec: dict[str, str] = {}
        try:
            text = p.read_text(encoding='utf-8', errors='replace')
        except OSError:
            continue
        for line in text.splitlines():
            if '=' in line:
                k, v = line.split('=', 1)
                rec[k.strip()] = v.strip()
        rec['_path'] = str(p)
        records.append(rec)
    return records


def count_translation_units(root: Path) -> int | None:
    """How many .o files exist in the build tree?

    A direct count of compilation that happened, independent of logs. Returns
    None when no build tree was published (which is itself information).
    """
    objs = 0
    saw_tree = False
    for p in root.rglob('*'):
        if p.suffix == '.o' or p.suffix == '.obj':
            objs += 1
        elif p.name == 'CMakeCache.txt':
            saw_tree = True
    if objs:
        return objs
    return 0 if saw_tree else None


def find_liveness(root: Path) -> dict[str, str]:
    """Find the liveness records.

    A diagnostic that cannot see its own input must never assert the negative.
    The record is written to `artifacts/<wf>-publish-ran.txt` by the publish job
    itself, in that job's workspace. An earlier version searched only `root`
    (the same directory, so the file *was* reachable) but the cleanup glob
    deleted it first - and the report then confidently announced that no publish
    job had ever run, 1.8 seconds after printing the record to the log.

    So: search the report root, the current working directory, and the parent of
    the root. Report where it was found, so the reader can tell "found in the
    workspace" from "found in the bundle".
    """
    out: dict[str, str] = {}
    candidates: list[Path] = []
    for base in (root, Path.cwd(), Path.cwd() / 'artifacts', root.parent):
        try:
            if base.exists():
                candidates.extend(sorted(base.glob('*publish-ran.txt')))
                candidates.extend(sorted(base.glob('*/publish-ran.txt')))
        except OSError:
            continue
    seen: set[Path] = set()
    for p in candidates:
        rp = p.resolve()
        if rp in seen:
            continue
        seen.add(rp)
        name = 'pc' if p.name.startswith('pc') else 'pico'
        if name in out:
            continue       # first (most local) wins
        try:
            out[name] = p.read_text(encoding='utf-8', errors='replace')
        except OSError:
            out[name] = ''
    return out


# A commit SHA as written by the workflows into their logs, so a report can tell
# which commit the binaries came from.
SHA_LINE = re.compile(
    r'(?:commit|sha|revision|GITHUB_SHA)[:= ]+([0-9a-f]{7,40})\b', re.I)


def find_artifact_shas(logs: list[Path], root: Path | None = None,
                       current_run: str = '') -> list[str]:
    """Collect commit SHAs that came from THIS run's artifacts.

    Why run-tagging rather than just reading `commit.txt`:
    the report runs on the merged tree, which includes files preserved from
    earlier runs of the *other* workflow. A `commit.txt` from three runs ago
    would therefore populate `artifact_shas` as if it described this run - a
    field that is confidently wrong, which is worse than an absent one.

    Each workflow now writes two lines:
        <sha>
        run=<GITHUB_RUN_ID>
    A record whose `run=` does not match the current run is IGNORED, and the
    count of ignored records is reported so the omission is visible rather than
    silent. Single-line legacy files are still accepted (they cannot be dated,
    so they are treated as this run's - the conservative choice for a *missing*
    signal is to keep the existing behaviour).

    Returns the list of SHAs, newest-first by discovery order.
    """
    found: list[str] = []
    stale = 0
    if root is not None:
        for candidate in sorted(root.rglob('commit.txt')):
            try:
                text = candidate.read_text(encoding='utf-8', errors='replace')
            except OSError:
                continue
            lines = [ln.strip() for ln in text.splitlines() if ln.strip()]
            if not lines:
                continue
            sha = lines[0]
            if not re.fullmatch(r'[0-9a-f]{7,40}', sha):
                continue
            run_tag = ''
            for ln in lines[1:]:
                if ln.startswith('run='):
                    run_tag = ln[4:].strip()
            if run_tag and current_run and run_tag != current_run:
                stale += 1
                continue
            if sha not in found:
                found.append(sha)
    find_artifact_shas.stale_ignored = stale  # type: ignore[attr-defined]

    # Secondary source: a `commit: <sha>` line inside a build log, useful for
    # artifacts that predate commit.txt. Cannot be run-tagged, so it is only
    # consulted when commit.txt produced nothing - otherwise a preserved log
    # would reintroduce exactly the confidently-wrong value the tag prevents.
    if not found:
        for log in logs:
            try:
                if log.stat().st_size > 8 * 1024 * 1024:
                    continue        # do not scan a huge log for this
                text = log.read_text(encoding='utf-8', errors='replace')
            except OSError:
                continue
            for m in SHA_LINE.finditer(text):
                sha = m.group(1)
                if sha not in found:
                    found.append(sha)
                    break
            if found:
                break
    return found


def sha_matches(a: str, b: str) -> bool:
    """True when two SHAs agree, allowing one to be an abbreviation of the other."""
    if not a or not b:
        return False
    n = min(len(a), len(b), 40)
    return a[:n].lower() == b[:n].lower()


def read_first_sha(root: Path) -> str:
    """Look for a dedicated <dir>/commit.txt the workflows can drop."""
    for candidate in root.rglob('commit.txt'):
        try:
            return candidate.read_text(encoding='utf-8').strip()
        except OSError:
            continue
    return ''


# --------------------------------------------------------------------------
# Report
# --------------------------------------------------------------------------

def collect_errors(logs: list[Path], max_errors: int,
                   max_per_file: int = 12):
    """Deduplicate diagnostics, grouped by file.

    At M1 scale (~1300 translation units) a single bad header emits hundreds of
    errors, so three budget rules keep the report a triage tool rather than a
    log dump:

      * dedupe on (file, message) - the same error from 40 template
        instantiations is one problem;
      * cap per file, so one pathological file cannot consume the budget;
      * cap the TOTAL as well - 12 per file times 100 failing files is still
        1200 lines. The remaining count per file is still reported, so nothing
        is hidden, only summarised.

    Files are ordered worst-first: a fix in the top file usually unblocks
    several others.
    """
    seen: set[tuple] = set()
    by_file: dict[str, list[tuple[str, str, str]]] = {}
    totals: dict[str, int] = {}
    emitted = 0
    truncated = False

    for log in logs:
        try:
            text = log.read_text(encoding='utf-8', errors='replace')
        except OSError as exc:
            print(f"warning: cannot read {log}: {exc}", file=sys.stderr)
            continue
        for raw in text.splitlines():
            line = scrub(raw)
            if not line or NOISE.match(line):
                continue
            d = diag_of(line)
            if not d or d[0] != 'error':
                continue
            _sev, fname, lineno, msg = d
            key = (fname, msg[:200])
            if key in seen:
                continue
            seen.add(key)
            # Always count it, even if we cannot afford to print it: the count
            # is what tells the reader how much is hidden.
            totals[fname] = totals.get(fname, 0) + 1
            kept = by_file.setdefault(fname, [])
            if len(kept) >= max_per_file or emitted >= max_errors:
                truncated = True
                continue
            kept.append((lineno or '?', msg, log.name))
            emitted += 1

    order = sorted(by_file, key=lambda f: (-totals[f], f))
    return by_file, order, emitted, truncated, totals


def group_causes(by_file: dict[str, list[tuple[str, str, str]]],
                 totals: dict[str, int], min_files: int = 3):
    """Collapse the same normalised error across files into one root cause.

    Returns (causes, single_file_count) where each cause is
    (key, [files], sample_file, sample_line, sample_msg, occurrences).

    A cause is only listed when it affects >= `min_files` files; anything
    narrower stays in the by-file listing, which is the right unit for it.
    """
    cause_files: dict[str, list[str]] = {}
    cause_sample: dict[str, tuple[str, str, str]] = {}
    for fname in by_file:
        for lineno, msg, _src in by_file[fname]:
            key = cause_key(msg)
            lst = cause_files.setdefault(key, [])
            if fname not in lst:
                lst.append(fname)
            cause_sample.setdefault(key, (fname, lineno, msg))

    causes = []
    narrow = 0
    single_file_causes = 0
    for key, files in cause_files.items():
        if len(files) >= min_files:
            sample = cause_sample[key]
            occurrences = sum(totals.get(f, 0) for f in files)
            causes.append((key, sorted(files), sample[0], sample[1],
                           sample[2], occurrences))
        else:
            narrow += 1
            if len(files) == 1:
                single_file_causes += 1
    causes.sort(key=lambda c: (-len(c[1]), c[0]))
    return causes, narrow, single_file_causes


def build_report(root: Path, max_errors: int, max_lines: int,
                 max_per_file: int = 25) -> tuple[str, dict]:
    logs, files, all_files = walk_artifacts(root)
    inferred = job_status_from_files(files, logs)
    by_file, order, n_errors, truncated, totals = collect_errors(
        logs, max_errors)

    env = {k: os.environ.get(k, '') for k in
           ('GITHUB_SHA', 'GITHUB_REF_NAME', 'GITHUB_REPOSITORY',
            'GITHUB_RUN_ID', 'GITHUB_WORKFLOW', 'GITHUB_EVENT_NAME',
            'GITHUB_JOB')}

    # ---------------------------------------------------------------- SHA ----
    # A stale branch and a fresh one are otherwise indistinguishable, and that
    # has already caused a whole round of work to be done against the wrong
    # commit. Compare the SHA this report was generated from (the publishing
    # run) against every SHA we can find recorded inside the artifacts (the
    # builds that produced them). If they differ, shout at the top.
    publishing_sha = env['GITHUB_SHA']
    artifact_shas = find_artifact_shas(logs, root, env['GITHUB_RUN_ID'])
    stale_records = getattr(find_artifact_shas, 'stale_ignored', 0)
    stale = [s for s in artifact_shas if s and publishing_sha
             and not sha_matches(s, publishing_sha)]

    out: list[str] = []
    add = out.append

    if stale:
        add('> [!WARNING]')
        add(f'> **These artifacts were built from a different commit than this '
            f'report.**')
        add(f'> report SHA `{publishing_sha[:12]}` vs artifact SHA '
            f'`{", ".join(s[:12] for s in stale)}`.')
        add('> A build may have failed before it recorded its own SHA. Treat '
            'the results below as belonging to the artifact SHA, not the '
            'report SHA.')
        add('')

    # If nothing at all was downloaded, say only that - and say it BEFORE any
    # other block. An empty report is fine; an empty report carrying a "Did it
    # compile?" block and an Outcomes table reads as "the build was clean",
    # which is a lie by omission. This must come before the FIRST ERROR block:
    # placing it after still emitted those tables, because they are appended
    # unconditionally to `out` earlier in the function.
    stages = read_stage_records(root)
    tu_count = count_translation_units(root)
    attempted = any(r.get('cmake_invoked') == 'true' for r in stages)

    if not all_files:
        add('# Nothing to report')
        add('')
        add("This workflow's upstream job produced **no artifacts**, so nothing "
            'about the build is known.')
        add('')
        add('Read the job log for the reason. Do not read this file as '
            '"no errors" - no compilation is evidenced here at all.')
        add('')
        status = {
            'repo': env['GITHUB_REPOSITORY'],
            'sha': env['GITHUB_SHA'],
            'ref': env['GITHUB_REF_NAME'],
            'run_id': env['GITHUB_RUN_ID'],
            'nothing_to_report': True,
            'all_published_files': [],
            'payload_files': [],
            'build': {'attempted': bool(attempted), 'error_count': None,
                      'compiled_translation_units': tu_count, 'legs': []},
            'liveness': sorted(find_liveness(root)),
        }
        return '\n'.join(out), status

    # ------------------------------------------------------ FIRST ERROR ----
    # Deliberately before everything else, including the title. When hundreds of
    # files are failing, the single worst error is what gets read first, and a
    # summary at the top buries it.

    # The three facts that used to print identically. Stated in words, once,
    # at the top, because everything below is unreadable without it:
    #   "compiled N units, 0 errors" / "compiled N units, M errors" /
    #   "no compilation was attempted this run"
    add('## Did it compile?')
    add('')
    if attempted:
        units = f'{tu_count} units' if tu_count else 'an unrecorded number of units'
        if n_errors:
            add(f'**Compiled {units}, {n_errors} error(s).**')
        else:
            add(f'**Compiled {units}, 0 errors.**')
    elif stages:
        add('**No compilation was attempted this run.** `cmake` was never '
            'invoked, so any "0 errors" below means "nothing was built", not '
            '"the code is clean".')
    elif tu_count:
        add(f'**No stage record published, but {tu_count} object file(s) exist '
            f'in the artifacts**, so a build tree was produced. Stage results '
            f'are unknown; treat the error count as unverified.')
    else:
        add('**No compilation was attempted this run** - no stage record and no '
            'build tree were published. A "0 errors" figure here is meaningless.')
    add('')

    if stages:
        add('| leg | cmake invoked | configure | build | tests | ctest |')
        add('| --- | --- | --- | --- | --- | --- |')
        for r in stages:
            add(f"| `{r.get('leg', '?')}` | {r.get('cmake_invoked', '?')} | "
                f"{r.get('configure', '?')} | {r.get('build', '?')} | "
                f"{r.get('tests', '?')} | {r.get('ctest', '?')} |")
        add('')

    first = None
    for fname in order:
        items = by_file[fname]
        if items:
            first = (fname, items[0], totals.get(fname, len(items)))
            break
    if first:
        fname, (lineno, msg, _src), count_here = first
        add('## First error')
        add('')
        add('```')
        add(f'{fname}:{lineno}: {msg}')
        add('```')
        add('')
        add(f'This file has **{count_here}** distinct error(s). Full breakdown '
            f'below.')
        add('')
    elif n_errors == 0 and not order:
        add('## First error')
        add('')
        add('**No compiler errors in the published logs.**')
        add('')

    # (the "nothing downloaded" early-return is above, before the FIRST ERROR
    #  block; leaving a second copy here would never execute but would mislead)

    add('# spd_mcu CI report')
    add('')
    if env['GITHUB_REPOSITORY']:
        add(f"- repo: `{env['GITHUB_REPOSITORY']}`")
    if publishing_sha:
        add(f"- **report generated from commit: `{publishing_sha[:12]}`** "
            f"on `{env['GITHUB_REF_NAME']}`")
    if artifact_shas:
        for s in artifact_shas:
            mark = 'same' if sha_matches(s, publishing_sha) else '**DIFFERENT**'
            add(f"- artifact build commit: `{s[:12]}` ({mark}, this run)")
    elif stale_records:
        add(f'- artifact build commit: **unknown** - {stale_records} `commit.txt` '
            f'record(s) were ignored because they belong to a different run '
            f'(`run=` tag did not match `{env["GITHUB_RUN_ID"]}`). No artifact '
            f'from this run recorded its commit.')
    else:
        add('- artifact build commit: not recorded in any log')
    if env['GITHUB_RUN_ID']:
        add(f"- run: `{env['GITHUB_RUN_ID']}` (event: `{env['GITHUB_EVENT_NAME']}`)")
    add(f"- artifacts found: {len(files)} payload(s), {len(all_files)} file(s) "
        f"total, {len(logs)} log(s)")
    add('')

    # An artifact holding only logs is not an empty bundle; that case is handled
    # by the early return above. This block is now unreachable in practice and
    # exists only so the condition can never silently reappear.

    # ------------------------------------------------------ BUILD COST ----
    # Measured from Ninja's own .ninja_log when it was published alongside the
    # artifacts. Numbers only: the PCH / unity-build decision gets made on these
    # once they show a trend, not on a hunch.
    cost = root.rglob('build-cost.md')
    cost_text = ''
    for p in cost:
        try:
            cost_text = p.read_text(encoding='utf-8', errors='replace').strip()
        except OSError:
            continue
        break
    if cost_text:
        add(cost_text)
        add('')

    add('## Outcomes')
    add('')
    add('Inferred from published artifacts, not from job conclusions:')
    add('')
    add('| item | state |')
    add('| --- | --- |')
    for key, val in (
        ('`pc/spd_pc`', inferred['pc_binary']),
        ('`pc-windows/spd_pc.exe`', inferred['pc_windows_binary']),
        ('`pc/ctest.log`', inferred['pc_ctest_log']),
        ('`pico/spd_pico.uf2`', inferred['pico_uf2']),
        ('`pico/spd_pico.elf`', inferred['pico_elf']),
    ):
        add(f"| {key} | {'present' if val else '**missing**'} |")
    add('')
    add(f"Compiler errors: **{n_errors}**"
        + (f" (truncated at {max_errors})" if truncated else ""))
    add('')

    # ------------------------------------------------------------- liveness --
    # "publish never ran" and "publish ran and failed" look identical from the
    # branch alone. The liveness file distinguishes them, so report it.
    live = sorted(root.rglob('*publish-ran.txt'))
    add('## Publish-job liveness')
    add('')
    current_any = False
    if live:
        for p in live:
            try:
                rel = p.relative_to(root).as_posix()
            except ValueError:
                rel = p.name
            body = p.read_text(encoding='utf-8', errors='replace')
            # A preserved liveness file from an older run must not be read as
            # proof that THIS commit published. Say which one it is.
            m = re.search(r'^commit=([0-9a-f]+)$', body, re.M)
            live_sha = m.group(1) if m else ''
            current = sha_matches(live_sha, publishing_sha) if live_sha else False
            current_any = current_any or current
            if current:
                add(f"`{rel}` - **this commit's** publish job ran.")
            else:
                add(f"`{rel}` - from an **older run** "
                    f"(`{live_sha[:12] or 'unknown'}`), not this commit.")
            add('')
            add('```')
            for line in body.splitlines()[:20]:
                add(line)
            add('```')
            add('')
        if not current_any:
            add('> [!IMPORTANT]')
            add('> **None of the liveness records match this commit.** The '
                'artifacts above are therefore stale - published by earlier '
                'runs. Do not conclude anything about the current commit '
                'from them.')
            add('')
    else:
        add('No `*-publish-ran.txt` found. That means **no publish job has ever '
            'completed its first step** - so the contents below are all that '
            'previous runs left behind, and the current commit has not '
            'published anything. Do not treat the rows above as current.')
        add('')

    if order:
        causes, narrow, single_file = group_causes(by_file, totals)

        # Breadth vs depth is a decision, not a detail: many one-file causes
        # means a missing shim affecting everything (fix once, unblock many);
        # a few deep files means one or two broken translation units. At 1300
        # TUs the reader needs to know which before choosing where to spend the
        # next hour, so state it explicitly.
        add('## Shape of the failure')
        add('')
        if single_file > len(order) * 0.6 and len(order) > 3:
            add(f'**Breadth problem.** {single_file} of {len(order)} failing '
                f'files have their own distinct cause, each affecting only that '
                f'file. That pattern means a shared assumption is wrong (a '
                f'missing shim member, a renamed API) rather than N unrelated '
                f'bugs. Look for the common shape across the per-file listing.')
        elif causes and len(causes[0][1]) > len(order) * 0.5:
            add(f'**Depth problem, one dominant cause.** The top cause alone '
                f'affects {len(causes[0][1])} of {len(order)} failing files. '
                f'Fixing that one thing should clear most of the build.')
        else:
            add(f'{len(causes)} cause(s) affecting 3+ files, {single_file} '
                f'cause(s) affecting exactly one file, across {len(order)} '
                f'failing file(s). Mixed: fix the multi-file causes first.')
        add('')

        if causes:
            add('## Root causes (same normalised error in 3+ files)')
            add('')
            add(f'{len(causes)} distinct cause(s) across '
                f'{len(order)} failing file(s). Fixing one of these usually '
                f'unblocks several files at once.')
            add('')
            for i, (key, files, sfile, sline, smsg, occ) in enumerate(causes, 1):
                add(f'### {i}. affects {len(files)} files ({occ} occurrences)')
                add('')
                add('```')
                add(f'{sfile}:{sline}: {smsg}')
                add('```')
                add('')
                shown = ', '.join(f'`{f}`' for f in files[:8])
                if len(files) > 8:
                    shown += f', … +{len(files) - 8} more'
                add(f'Files: {shown}')
                add('')
            if narrow:
                add(f'_{narrow} cause(s) affect fewer than 3 files and appear '
                    f'only in the per-file listing below._')
                add('')
            add('---')
            add('')

        add(f'## Errors by file (worst first, up to {max_per_file} shown each)')
        add('')
        for fname in order:
            items = by_file[fname]
            total_here = totals.get(fname, len(items))
            more = total_here - len(items)
            add(f"### `{fname}` ({total_here})")
            add('')
            if items:
                add('```')
                for lineno, msg, src in items:
                    add(f"{fname}:{lineno}: {msg}")
                if more > 0:
                    add(f"...and {more} more in this file")
                add('```')
            else:
                add(f'_{total_here} error(s), not shown (error budget for this '
                    f'file exhausted). Full log in `pc/build.log`._')
            add('')
            if len(out) > max_lines - 5:
                add('_...report truncated, see the full build logs._')
                break
        if truncated:
            hidden = sum(totals.values()) - n_errors
            add(f'_Budget reached: {n_errors} error(s) shown, {hidden} further '
                f'distinct error(s) summarised only by count. See '
                f'`pc/build.log` for everything._')
            add('')
    elif n_errors == 0:
        add('## Errors by file')
        add('')
        add('No compiler errors found in the published logs.')
        add('')

    if logs:
        add('## Files published')
        add('')
        for rel in all_files[:80]:
            add(f"- `{rel}`")
        if len(all_files) > 80:
            add(f"- ...and {len(all_files) - 80} more")
        add('')

    add('## How to read this')
    add('')
    add('```bash')
    add('git fetch origin ci-artifacts')
    add('git show origin/ci-artifacts:report.md')
    add('```')
    add('')
    add('The branch is rewritten by every push (orphan, force-pushed). It is a')
    add('build output, not history - do not branch from it.')

    text = '\n'.join(out[:max_lines])
    if len(out) > max_lines:
        text += '\n\n_...report truncated, see the full build logs._\n'

    status = {
        'repo': env['GITHUB_REPOSITORY'],
        'sha': env['GITHUB_SHA'],
        'ref': env['GITHUB_REF_NAME'],
        'event': env['GITHUB_EVENT_NAME'],
        'run_id': env['GITHUB_RUN_ID'],
        'workflow': env['GITHUB_WORKFLOW'],
        'inferred': inferred,
        'error_count': n_errors,
        'errors_truncated': truncated,
        # Named for the question each answers. A field called `files` that meant
        # "recognised build outputs" was read as "what was published", and that
        # ambiguity produced six wrong hypotheses. Long names cost nothing.
        'all_published_files': all_files,
        'payload_files': sorted(files),
        'report_sha': publishing_sha,
        'artifact_shas': artifact_shas,
        'sha_mismatch': bool(stale),
        'stale_commit_records_ignored': stale_records,
        # Structured, so a consumer never has to infer "did it compile" from an
        # error count. `attempted` is explicit and is the field that would have
        # prevented six rounds of wrong diagnosis.
        'build': {
            'attempted': bool(attempted),
            'compiled_translation_units': tu_count,
            'error_count': n_errors,
            'legs': [
                {
                    'name': r.get('leg', '?'),
                    'cmake_invoked': r.get('cmake_invoked') == 'true',
                    'configure': r.get('configure', 'unknown'),
                    'build': r.get('build', 'unknown'),
                    'tests': r.get('tests', 'unknown'),
                    'ctest': r.get('ctest', 'unknown'),
                }
                for r in stages
            ],
        },
        'liveness': sorted(find_liveness(root)),
    }
    return text, status


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('artifacts', type=Path, help='downloaded artifacts directory')
    ap.add_argument('--status-out', type=Path, default=None,
                    help='also write status.json here')
    ap.add_argument('--max-errors', type=int, default=120,
                    help='total errors printed across all files')
    ap.add_argument('--max-per-file', type=int, default=12,
                    help='errors shown per file, so one bad header cannot hide '
                         'every other failing file')
    ap.add_argument('--max-lines', type=int, default=2000)
    args = ap.parse_args(argv[1:])

    try:
        text, status = build_report(args.artifacts, args.max_errors,
                                    args.max_lines, args.max_per_file)
    except Exception as exc:  # noqa: BLE001 - a crash must not hide the failure
        # Guarantee a report exists no matter what went wrong here.
        text = ('# spd_mcu CI report\n\n'
                f'The report generator failed: `{exc}`\n\n'
                'This is a bug in `tools/make_ci_report.py`, not necessarily in '
                'the build. Read the published logs directly.\n')
        status = {'report_error': str(exc)}

    sys.stdout.write(text if text.endswith('\n') else text + '\n')

    if args.status_out:
        try:
            args.status_out.write_text(
                json.dumps(status, indent=2, sort_keys=True) + '\n',
                encoding='utf-8')
        except OSError as exc:
            print(f"warning: cannot write status file: {exc}", file=sys.stderr)

    n = status.get('error_count', 0)
    print(f"report written: {n} unique error(s), "
          f"{len(status.get('files', []))} artifact file(s)", file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
