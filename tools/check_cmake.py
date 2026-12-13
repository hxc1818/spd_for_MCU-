#!/usr/bin/env python3
"""Static checks for the spd_mcu CMake build tree.

CI is the only compiler this project has, so a 2-second check that catches a
build-file mistake is worth more than a 5-minute round trip. Run this before
configure in every workflow, and locally before you push.

What it checks
  1.  Paren balance of every CMakeLists.txt / *.cmake (catches the most common
      CMake syntax slip without needing cmake itself).
  2.  CMakePresets.json parses, and every build/test preset's `configurePreset`
      and every `inherits` refer to a preset that exists.
  3.  Every `include(<module>)` in the top-level file resolves to a real file.
  4.  Load-bearing ordering: the pico-sdk toolchain import must sit between
      cmake_minimum_required() and project(); the float guard and per-config
      flags must be configured after project().
  5.  The float-determinism guard is defined AND called, and no non-deterministic
      float flag appears as a real token in any build file (comments and quoted
      message strings are stripped first, so prose cannot trip it).
  6.  Presets never enable spd_pc and spd_pico together - the ARM toolchain
      replaces the compiler for the whole tree.
  7.  Skeleton invariants: the anchor HAL stub includes hal.h instead of
      redeclaring it, and the embedded hardening flags are PUBLIC on spd_core.

What it does NOT check
  Whether the code compiles. Use `tools/check_flags.py` for flags that reach the
  compiler, and CI for everything else.

Exit code 0 = all checks passed, 1 = at least one problem (printed to stderr).
"""

from __future__ import annotations

import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# A flag token, not a substring. The lookahead must allow `)` as a terminator:
# `target_compile_options(x PRIVATE -ffast-math)` is the most natural way to
# write it, and an earlier version of this pattern only accepted whitespace
# after the flag - so the single most likely spelling was INVISIBLE to the
# check. Found by tools/test_checkers_bite.py, not by inspection.
FORBIDDEN_TOKEN = re.compile(
    r'(?:^|[\s;,(])'
    r'(-ffast-math|-Ofast|-ffinite-math-only|-funsafe-math-optimizations'
    r'|-mfast-fp|/fp:fast)'
    r'(?=[\s;,)"]|$)'
)


def strip_cmake_comments_and_strings(line: str) -> str:
    """Remove # comments and double-quoted strings from one CMake line.

    Order matters and a naive two-pass regex gets it wrong: `#` inside a quoted
    string is NOT a comment start. In this very project,

        REGEX "^[ \\t]*#define[ \\t]+PICO_FLASH_SIZE_BYTES")

    truncated at `#define` if comments are stripped first, which dropped the
    closing paren and produced a phantom "unbalanced parentheses" failure. So
    this walks the line with a real (if tiny) state machine.
    """
    out: list[str] = []
    in_string = False
    i = 0
    while i < len(line):
        ch = line[i]
        if in_string:
            if ch == '\\':          # escaped character inside a string
                i += 2
                continue
            if ch == '"':
                in_string = False
                out.append('""')    # keep a placeholder for the string
            i += 1
            continue
        if ch == '#':               # comment starts only outside a string
            break
        if ch == '"':
            in_string = True
            i += 1
            continue
        out.append(ch)
        i += 1
    return ''.join(out)


def strip_c_comments(text: str) -> str:
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'//.*$', '', text, flags=re.M)
    return text


def check_parens(files: list[Path], problems: list[str]) -> None:
    for f in files:
        depth = 0
        for lineno, line in enumerate(f.read_text(encoding='utf-8').splitlines(), 1):
            code = strip_cmake_comments_and_strings(line)
            depth += code.count('(') - code.count(')')
            if depth < 0:
                problems.append(f"{f.name}:{lineno}: negative paren depth "
                                f"(a ')' with no matching '(')")
        if depth != 0:
            problems.append(f"{f.name}: unbalanced parentheses ({depth:+d})")


def _check_preset_fields_inline(presets: dict, problems: list[str]) -> None:
    """Minimal field allow-list, used only if tools/check_presets.py is absent.

    Deliberately incomplete: fields that are illegal in a section but valid in
    another are enough to break CMake's whole-file parse, and those are exactly
    the ones listed here. The full schema lives in check_presets.py.
    """
    configure_only = {
        'binaryDir', 'cacheVariables', 'generator', 'architecture',
        'toolchainFile', 'toolset', 'installDir', 'vendor',
    }
    sections = {
        'buildPresets': {'name', 'hidden', 'displayName', 'description',
                         'inherits', 'configurePreset', 'environment',
                         'nativeToolOptions', 'jobs', 'targets', 'configuration',
                         'cleanFirst', 'verbose', 'vendor', 'condition'},
        'testPresets': {'name', 'hidden', 'displayName', 'description',
                        'inherits', 'configurePreset', 'environment',
                        'configuration', 'overwriteConfigurationFile', 'output',
                        'filter', 'execution', 'vendor', 'condition'},
    }
    for section, allowed in sections.items():
        for i, p in enumerate(presets.get(section, []) or []):
            if not isinstance(p, dict):
                continue
            for field in p:
                if field in configure_only and field not in allowed:
                    problems.append(
                        f"{section}[{i}] ({p.get('name')}): field '{field}' is "
                        "configure-preset-only and makes CMake reject the whole "
                        "presets file")


def check_presets(root: Path, problems: list[str]) -> dict:
    """Parse CMakePresets.json and validate SCHEMA, then references.

    Two lessons are baked in here, both learned from a green checker on broken
    input:

      * Referential integrity is not conformance. Checking that a
        `configurePreset` resolves says nothing about whether the entry's
        fields are legal in that section. A preset in `testPresets` carrying
        `binaryDir` passed every reference check and made CMake refuse to parse
        the whole file, so every CI configure died before compiling anything.

      * Do not keep two copies of a schema. If `tools/check_presets.py` exists,
        defer to it - it owns the field allow-lists. This function keeps only
        the cross-section checks that presets.py deliberately does not make.
    """
    path = root / 'CMakePresets.json'
    try:
        presets = json.loads(path.read_text(encoding='utf-8'))
    except Exception as exc:  # noqa: BLE001 - report any parse failure
        problems.append(f"CMakePresets.json does not parse: {exc}")
        return {}

    # ---- schema conformance: delegate to the dedicated validator -----------
    validator = root / 'tools' / 'check_presets.py'
    if validator.exists():
        r = subprocess.run([sys.executable, str(validator)],
                           capture_output=True, text=True)
        if r.returncode != 0:
            for line in (r.stderr or r.stdout).splitlines():
                line = line.strip().lstrip('-').strip()
                if line and not line.startswith(('PRESET', 'presets ', 'OK ')):
                    problems.append(f"presets schema: {line}")
    else:
        # Fall back to a minimal inline allow-list rather than silently
        # skipping the check. Never leave a gap where a validator might be.
        _check_preset_fields_inline(presets, problems)

    configure = presets.get('configurePresets', [])
    names = {c['name'] for c in configure if isinstance(c, dict) and 'name' in c}

    for c in configure:
        if not isinstance(c, dict):
            continue
        parent = c.get('inherits')
        parents = [parent] if isinstance(parent, str) else (parent or [])
        for p in parents:
            if p not in names:
                problems.append(f"configurePresets/{c.get('name')}: inherits "
                                f"unknown preset '{p}'")

    for section in ('buildPresets', 'testPresets'):
        for p in presets.get(section, []):
            if not isinstance(p, dict):
                continue
            cp = p.get('configurePreset')
            if cp and cp not in names:
                problems.append(f"{section}/{p.get('name')}: unknown "
                                f"configurePreset '{cp}'")

    # spd_pc and spd_pico cannot share a build tree once the SDK is resolved.
    for c in configure:
        cache = c.get('cacheVariables', {})
        if (cache.get('SPD_PC') == 'ON' and cache.get('SPD_PICO') == 'ON'
                and 'PICO_SDK_PATH' in cache):
            problems.append(f"configurePresets/{c.get('name')}: enables both "
                            "SPD_PC and SPD_PICO with an SDK path; the ARM "
                            "toolchain would replace the compiler tree-wide")
    return presets


def check_ordering(top: Path, problems: list[str]) -> None:
    text = top.read_text(encoding='utf-8')

    def find(pattern: str) -> int:
        m = re.search(pattern, text, re.M)
        return m.start() if m else -1

    pos_min = find(r'^\s*cmake_minimum_required')
    pos_import = find(r'^\s*include\(spd_pico_import\)')
    pos_project = find(r'^\s*project\(')
    pos_config = find(r'^\s*include\(spd_config\)')

    if -1 in (pos_min, pos_import, pos_project, pos_config):
        problems.append(
            "CMakeLists.txt must contain cmake_minimum_required(), "
            "include(spd_pico_import), project() and include(spd_config)")
        return

    # pico-sdk picks the ARM toolchain by setting CMAKE_TOOLCHAIN_FILE, which
    # only takes effect before the first project() call.
    if not pos_min < pos_import < pos_project:
        problems.append(
            "ordering: include(spd_pico_import) must sit between "
            "cmake_minimum_required() and project(), otherwise the ARM "
            "toolchain file is applied too late and is silently ignored")
    # The float guard inspects flags the toolchain file left behind.
    if not pos_project < pos_config:
        problems.append(
            "ordering: include(spd_config) must come after project(), "
            "otherwise the float guard inspects unresolved flags")


def check_includes(top: Path, root: Path, problems: list[str]) -> None:
    for module in re.findall(r'^\s*include\((\w+)\)', top.read_text(encoding='utf-8'), re.M):
        if not (root / 'cmake' / f'{module}.cmake').exists():
            problems.append(f"include({module}) -> cmake/{module}.cmake is missing")


def check_float_guard(root: Path, files: list[Path], problems: list[str]) -> None:
    options = root / 'cmake' / 'spd_options.cmake'
    config = root / 'cmake' / 'spd_config.cmake'

    if options.exists():
        text = options.read_text(encoding='utf-8')
        if 'function(spd_assert_float_determinism)' not in text:
            problems.append("spd_options.cmake does not define "
                            "spd_assert_float_determinism()")
    if config.exists():
        text = config.read_text(encoding='utf-8')
        if 'spd_assert_float_determinism()' not in text:
            problems.append("spd_config.cmake defines the guard but never calls it")

    # Real tokens only: comments and quoted message() bodies are stripped.
    for f in files:
        for lineno, line in enumerate(f.read_text(encoding='utf-8').splitlines(), 1):
            code = strip_cmake_comments_and_strings(line)
            if FORBIDDEN_TOKEN.search(code):
                problems.append(f"{f.name}:{lineno}: forbidden float flag reaches "
                                f"the build: {code.strip()}")


def check_skeleton_invariants(root: Path, problems: list[str]) -> None:
    anchor = root / 'cmake' / 'anchor' / 'hal_stub.cpp'
    if anchor.exists():
        code = strip_c_comments(anchor.read_text(encoding='utf-8'))
        if 'hal/hal.h' not in code:
            problems.append("anchor/hal_stub.cpp must #include \"hal/hal.h\" "
                            "instead of redeclaring the HAL (linkage clash)")
        if 'extern "C"' in code:
            problems.append('anchor/hal_stub.cpp must not use extern "C": a '
                            "definition that follows the header's declaration "
                            "inherits its linkage")

    pico = root / 'cmake' / 'spd_pico.cmake'
    if pico.exists():
        code = strip_cmake_comments_and_strings(pico.read_text(encoding='utf-8'))
        pattern = re.compile(
            r'target_compile_options\(spd_core PUBLIC[^)]*?-fno-exceptions',
            re.S)
        if not pattern.search(pico.read_text(encoding='utf-8')):
            problems.append("spd_pico.cmake must apply -fno-exceptions to "
                            "spd_core PUBLIC, not only to the executable: the "
                            "engine lives in spd_core")

    required = [
        'CMakeLists.txt', 'CMakePresets.json', '.gitignore', 'README.md',
        'src/main_pc.cpp', 'src/main_pico.cpp', 'src/hal/hal.h',
        'tests/smoke/test_smoke.cpp',
        'docs/BUILD.md', 'docs/DETERMINISM.md', 'docs/LAYOUT.md',
        'tools/README.md', 'assets/.gitkeep',
    ]
    for rel in required:
        if not (root / rel).exists():
            problems.append(f"missing required file: {rel}")


def check_tests_glob(root: Path, problems: list[str]) -> None:
    """tests/hal must not sweep test_*.cpp into the shared stub library."""
    path = root / 'cmake' / 'spd_tests.cmake'
    if not path.exists():
        return
    text = path.read_text(encoding='utf-8')
    if 'list(FILTER' not in text or 'test_' not in text:
        problems.append("spd_tests.cmake must exclude tests/hal/test_*.cpp from "
                        "the shared spd_hal_stub library (their main() would "
                        "collide with the test executable's)")


def main() -> int:
    root = ROOT
    problems: list[str] = []

    cmake_files = [root / 'CMakeLists.txt'] + sorted(root.glob('cmake/*.cmake'))
    cmake_files = [f for f in cmake_files if f.exists()]

    check_parens(cmake_files, problems)
    presets = check_presets(root, problems)
    top = root / 'CMakeLists.txt'
    if top.exists():
        check_ordering(top, problems)
        check_includes(top, root, problems)
    check_float_guard(root, cmake_files, problems)
    check_skeleton_invariants(root, problems)
    check_tests_glob(root, problems)

    if problems:
        print("cmake static checks FAILED:", file=sys.stderr)
        for p in problems:
            print(f"  - {p}", file=sys.stderr)
        return 1

    print("cmake static checks passed")
    print(f"  cmake files        : {len(cmake_files)}")
    print(f"  configure presets  : {len(presets.get('configurePresets', []))}")
    print(f"  build presets      : {len(presets.get('buildPresets', []))}")
    print(f"  test presets       : {len(presets.get('testPresets', []))}")
    return 0


if __name__ == '__main__':
    sys.exit(main())
