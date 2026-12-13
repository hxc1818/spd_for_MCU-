#!/usr/bin/env python3
"""Measure build time and per-translation-unit cost from Ninja's own log.

Why parse `.ninja_log` instead of timing the command
    `time cmake --build` gives one number. The question we actually have is
    *which* translation units are expensive, because that decides whether a PCH,
    an explicit source list, or splitting a header is worth doing. Ninja already
    records start/end times per edge in `.ninja_log`, so this reads the real
    per-file cost with no instrumentation in the build.

`.ninja_log` format (v5), tab separated, one line per completed edge:
    start_ms <TAB> end_ms <TAB> mtime <TAB> output <TAB> command_hash
with a `# ninja log v5` header. Times are milliseconds since build start.

Usage
    python tools/build_stats.py build/ci-linux            # find .ninja_log
    python tools/build_stats.py path/to/.ninja_log --json

Output goes to stdout as markdown so it can be appended to report.md directly.
Never fails: a missing or malformed log prints "not available" and exits 0, so
a broken measurement can never hide a real build failure.
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

# Only these are compilation; linking is reported separately because it has a
# different fix (split the binary / drop dead code) than a slow TU.
COMPILE_SUFFIXES = ('.o', '.obj')
LINK_SUFFIXES = ('.elf', '.exe', '')


def find_log(target: Path) -> Path | None:
    if target.is_file():
        return target
    if target.is_dir():
        candidate = target / '.ninja_log'
        if candidate.exists():
            return candidate
        # build/ci-linux may contain the log one level down for multi-config
        for p in sorted(target.rglob('.ninja_log')):
            return p
    return None


def parse(log_path: Path) -> list[dict]:
    entries: list[dict] = []
    try:
        text = log_path.read_text(encoding='utf-8', errors='replace')
    except OSError:
        return entries

    for line in text.splitlines():
        if not line or line.startswith('#'):
            continue
        parts = line.split('\t')
        if len(parts) < 4:
            continue
        try:
            start = int(parts[0])
            end = int(parts[1])
        except ValueError:
            continue
        output = parts[3]
        entries.append({
            'start': start,
            'end': end,
            'duration_ms': max(0, end - start),
            'output': output,
        })
    return entries


def classify(output: str) -> str:
    """Classify a ninja edge output.

    Real CMake/Ninja output paths don't always carry a suffix: the executable is
    often `bin/spd_pc` with no extension, while object files end `.o`/`.obj`.
    Matching on suffix alone therefore reported link time as 0, so this checks
    for the object-suffix first and then treats *anything else that is not an
    archive* as a link/anchor step. Over-counting a link edge is harmless;
    under-counting hides the number the measurement exists to produce.
    """
    low = output.lower()
    if low.endswith(COMPILE_SUFFIXES):
        return 'compile'
    if low.endswith('.a') or low.endswith('.lib'):
        return 'archive'
    if low.endswith(('.elf', '.exe', '.uf2', '.bin')):
        return 'link'
    # No extension and not an object: usually the final executable,
    # e.g. `bin/spd_pc`.
    if '.' not in Path(low).name:
        return 'link'
    return 'other'


def summarise(entries: list[dict], top_n: int = 5) -> dict:
    if not entries:
        return {'available': False}

    compiles = [e for e in entries if classify(e['output']) == 'compile']
    links = [e for e in entries if classify(e['output']) == 'link']

    wall_start = min(e['start'] for e in entries)
    wall_end = max(e['end'] for e in entries)
    wall_ms = max(0, wall_end - wall_start)
    busy_ms = sum(e['duration_ms'] for e in entries)

    slowest = sorted(compiles, key=lambda e: -e['duration_ms'])[:top_n]

    return {
        'available': True,
        'edges': len(entries),
        'compiles': len(compiles),
        'wall_ms': wall_ms,
        'busy_ms': busy_ms,
        # >1 means real parallelism; a build that is 90% one slow TU shows ~1.
        'parallelism': round(busy_ms / wall_ms, 2) if wall_ms else 0.0,
        'mean_compile_ms': (round(busy_ms / len(compiles))
                            if compiles else 0),
        'slowest': [
            {'file': e['output'], 'ms': e['duration_ms']} for e in slowest
        ],
        'link_ms': max((e['duration_ms'] for e in links), default=0),
    }


def render_markdown(stats: dict, top_n: int = 5) -> str:
    out: list[str] = ['## Build cost', '']
    if not stats.get('available'):
        out.append('No `.ninja_log` found - build cost not measured this run.')
        out.append('')
        return '\n'.join(out)

    secs = stats['wall_ms'] / 1000.0
    out.append(f"- wall time: **{secs:.1f}s** over {stats['edges']} build edges")
    out.append(f"- compilation: {stats['compiles']} units, "
               f"mean {stats['mean_compile_ms']} ms, "
               f"parallelism x{stats['parallelism']}")
    if stats['link_ms']:
        out.append(f"- link: {stats['link_ms'] / 1000.0:.1f}s")
    out.append('')
    if stats['slowest']:
        out.append(f'Slowest {top_n} translation units:')
        out.append('')
        out.append('| ms | unit |')
        out.append('| --- | --- |')
        for s in stats['slowest']:
            out.append(f"| {s['ms']} | `{s['file']}` |")
        out.append('')
    return '\n'.join(out)


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('target', type=Path,
                    help='build dir (or .ninja_log path)')
    ap.add_argument('--json', action='store_true', help='emit JSON instead')
    ap.add_argument('--top', type=int, default=5)
    ap.add_argument('--out', type=Path, default=None,
                    help='also write the markdown here')
    args = ap.parse_args(argv[1:])

    try:
        log = find_log(args.target)
        if log is None:
            stats = {'available': False}
        else:
            stats = summarise(parse(log), args.top)
    except Exception as exc:  # noqa: BLE001 - measurement must never fail CI
        stats = {'available': False, 'error': str(exc)}

    if args.json:
        print(json.dumps(stats, indent=2))
    else:
        text = render_markdown(stats, args.top)
        print(text)
        if args.out:
            try:
                args.out.write_text(text + '\n', encoding='utf-8')
            except OSError as exc:
                print(f"warning: cannot write {args.out}: {exc}", file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
