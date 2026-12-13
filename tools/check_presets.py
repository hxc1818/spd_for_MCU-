#!/usr/bin/env python3
"""Validate CMakePresets.json against the schema CMake actually enforces.

Written after a real failure: `binaryDir` and `cacheVariables` were placed in a
`testPresets` entry, which made CMake refuse to read the whole file:

    CMakePresets.json:135: Invalid extra field "binaryDir" in Preset

The consequence was invisible for several rounds: every CI run died at
`cmake --preset ci-linux` before compiling a single line, so no source error
ever surfaced and the only symptom was "no binary produced".

A 50 ms static check removes that whole class of blind round trip. This is the
same reasoning as tools/check_flags.py: CI *is* our compiler, so anything that
can be checked without invoking it is worth checking.

Allowed fields per section, from the CMake 3.25+ presets schema. Only the
fields this project uses are listed; an unknown field is an error, because that
is precisely how the original bug looked.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

# Fields CMake permits in each preset kind. Anything else is "Invalid extra
# field" and makes the whole file unreadable.
CONFIGURE_FIELDS = {
    "name", "hidden", "displayName", "description", "generator",
    "binaryDir", "cacheVariables", "environment", "vendor", "toolchainFile",
    "toolset", "installDir", "architecture", "cmakeExecutable",
    "cacheMessage", "warnings", "debug", "traceMode", "graphviz", "condition",
    "inherits", "omitCompilerTest",
}
BUILD_FIELDS = {
    "name", "hidden", "displayName", "description", "configurePreset",
    "inheritConfigureEnvironment", "jobs", "targets", "configuration",
    "cleanFirst", "verbose", "nativeToolOptions", "environment", "vendor",
    "condition",
}
TEST_FIELDS = {
    "name", "hidden", "displayName", "description", "configurePreset",
    "inheritConfigureEnvironment", "environment", "configuration",
    "output", "repeat", "execution", "schedule", "filter", "vendor",
    "condition",
}
PACKAGE_FIELDS = {
    "name", "hidden", "displayName", "description", "configurePreset",
    "inheritConfigureEnvironment", "environment", "configurations",
    "generators", "variables", "vendor", "output", "condition",
}

SECTIONS = {
    "configurePresets": ("configure", CONFIGURE_FIELDS),
    "buildPresets": ("build", BUILD_FIELDS),
    "testPresets": ("test", TEST_FIELDS),
    "packagePresets": ("package", PACKAGE_FIELDS),
}

TOP_FIELDS = {
    "version", "cmakeMinimumRequired", "configurePresets", "buildPresets",
    "testPresets", "packagePresets", "vendor", "include",
}


def main() -> int:
    root = Path(__file__).resolve().parent.parent
    path = root / "CMakePresets.json"
    if not path.exists():
        print("FAIL CMakePresets.json not found")
        return 1

    try:
        d = json.loads(path.read_text(encoding="utf-8"))
    except json.JSONDecodeError as e:
        print(f"FAIL CMakePresets.json is not valid JSON: {e}")
        return 1

    problems: list[str] = []

    for k in d:
        if k not in TOP_FIELDS:
            problems.append(f"top level: unexpected field {k!r}")

    version = d.get("version")
    if not isinstance(version, int):
        problems.append(f"version must be an int, got {version!r}")
    elif version < 2:
        problems.append(f"version {version} is too old for the fields used here")

    # name -> (kind, index). Duplicates are only an error WITHIN a section:
    # CMake keeps configure/build/test presets in separate namespaces, so a
    # preset named "ci-linux" legitimately exists in all three.
    seen: dict[tuple[str, str], int] = {}

    for section, (kind, allowed) in SECTIONS.items():
        presets = d.get(section)
        if presets is None:
            continue
        if not isinstance(presets, list):
            problems.append(f"{section} must be a list")
            continue
        for i, p in enumerate(presets):
            if not isinstance(p, dict):
                problems.append(f"{section}[{i}] is not an object")
                continue
            name = p.get("name")
            where = f"{section}[{i}]" + (f" ({name})" if name else "")
            if not name:
                problems.append(f"{where}: missing 'name'")
            else:
                key = (kind, name)
                if key in seen:
                    problems.append(
                        f"duplicate preset name {name!r} in {section}"
                        f" (also at {section}[{seen[key]}])"
                    )
                else:
                    seen[key] = i

            for field in p:
                if field not in allowed:
                    problems.append(
                        f"{where}: invalid field {field!r} "
                        f"(not allowed in {section}; "
                        f"this is exactly the bug that broke CI)"
                    )

            # Required linkage
            if kind in ("build", "test", "package"):
                if "configurePreset" not in p and "inherits" not in p:
                    problems.append(
                        f"{where}: must have 'configurePreset' or 'inherits'"
                    )

    # configurePreset references must resolve to a configure preset
    configure_names = {
        p.get("name") for p in d.get("configurePresets", []) if isinstance(p, dict)
    }
    for section, (kind, _) in SECTIONS.items():
        for i, p in enumerate(d.get(section, []) or []):
            if not isinstance(p, dict):
                continue
            cp = p.get("configurePreset")
            if cp and cp not in configure_names:
                problems.append(
                    f"{section}[{i}] ({p.get('name')}): configurePreset {cp!r} "
                    f"does not name a configure preset"
                )

    # inherits must resolve within the same section (CMake allows cross-section
    # for configure only; keep it simple and require same-section).
    for section in SECTIONS:
        names = {p.get("name") for p in d.get(section, []) or [] if isinstance(p, dict)}
        for i, p in enumerate(d.get(section, []) or []):
            if not isinstance(p, dict):
                continue
            inh = p.get("inherits")
            if inh is None:
                continue
            parents = [inh] if isinstance(inh, str) else inh
            for parent in parents:
                if parent not in names:
                    problems.append(
                        f"{section}[{i}] ({p.get('name')}): inherits {parent!r} "
                        f"which is not a preset in {section}"
                    )

    if problems:
        print(f"FAIL CMakePresets.json has {len(problems)} problem(s):")
        for p in problems:
            print(f"  - {p}")
        return 1

    counts = ", ".join(
        f"{s.replace('Presets','')}={len(d.get(s, []) or [])}" for s in SECTIONS
    )
    print(f"OK CMakePresets.json version={version} ({counts})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
