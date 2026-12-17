#!/usr/bin/env bash
# Exercise tools/publish_ci_artifacts.sh against a local bare repo.
#
# Properties under test, each one a bug we actually shipped:
#   1. Cross-workflow preservation: publishing `pico` must not delete `pc`.
#   2. Stale clearing: if this run produced no binary, the previously published
#      one must NOT survive.
#   3. Report is derived from the merged tree, so a pico run's report still
#      describes pc's results. (The bug: both workflows owned report.md and
#      status.json, so pico's report erased pc's.)
#   4. Only ci-artifacts is force-pushed; main is never touched.
#   5. The branch is orphaned (one commit, no history).
#
# Run: bash tools/test_publish_ci_artifacts.sh
set -uo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SCRIPT="$HERE/publish_ci_artifacts.sh"
TOOL="$HERE/make_ci_report.py"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

export GH_TOKEN=dummy GITHUB_REPOSITORY=test/spd GITHUB_SHA=deadbeef1234
export GITHUB_WORKFLOW=test
export CI_ARTIFACTS_REMOTE="$WORK/remote.git"
export SPD_REPORT_TOOL="$TOOL"
git init -q --bare "$WORK/remote.git"

fail=0
check() { # name expected actual
    if [ "$2" = "$3" ]; then
        echo "PASS  $1"
    else
        echo "FAIL  $1 (want '$2', got '$3')"
        fail=$((fail + 1))
    fi
}
remote_has() {
    git --git-dir="$WORK/remote.git" cat-file -e "ci-artifacts:$1" 2>/dev/null \
        && echo yes || echo no
}
remote_show() {
    git --git-dir="$WORK/remote.git" show "ci-artifacts:$1" 2>/dev/null || true
}

# ---- run 1: pc publishes a binary ---------------------------------------
mkdir -p "$WORK/a1/pc"
echo binary   > "$WORK/a1/pc/spd_pc"
echo ctestlog > "$WORK/a1/pc/ctest.log"
echo buildlog > "$WORK/a1/pc/build.log"
( cd "$WORK" && bash "$SCRIPT" a1 pc ) >/dev/null 2>&1
check "run1: pc binary published"        yes "$(remote_has pc/spd_pc)"
check "run1: report exists"              yes "$(remote_has report.md)"
check "run1: status exists"              yes "$(remote_has status.json)"

# ---- run 2: pico publishes; must NOT delete pc, and its report must
#            still report pc's binary as present (the shipped bug) -------
mkdir -p "$WORK/a2/pico"
echo uf2 > "$WORK/a2/pico/spd_pico.uf2"
echo txt > "$WORK/a2/pico/size.txt"
( cd "$WORK" && bash "$SCRIPT" a2 pico ) >/dev/null 2>&1
check "run2: pico uf2 published"          yes "$(remote_has pico/spd_pico.uf2)"
check "run2: pc binary PRESERVED"         yes "$(remote_has pc/spd_pc)"
check "run2: pc ctest.log preserved"      yes "$(remote_has pc/ctest.log)"
if remote_show report.md | grep -q 'pc/spd_pc.*present'; then
    echo "PASS  run2: report still knows about pc"
else
    echo "FAIL  run2: report lost pc (report.md was erased by the pico run)"
    echo "      report was:"
    remote_show report.md | sed 's/^/      /' | head -20
    fail=$((fail + 1))
fi
if remote_show report.md | grep -q 'pico/spd_pico.uf2.*present'; then
    echo "PASS  run2: report knows about pico"
else
    echo "FAIL  run2: report does not mention pico"
    fail=$((fail + 1))
fi

# ---- run 3: pc still owns pc/ but produced NO binary -------------------
mkdir -p "$WORK/a3/pc"
: > "$WORK/a3/pc/ctest.log"
: > "$WORK/a3/pc/build.log"
( cd "$WORK" && bash "$SCRIPT" a3 pc ) >/dev/null 2>&1
check "run3: stale pc/spd_pc CLEARED"     no  "$(remote_has pc/spd_pc)"
check "run3: pico uf2 still preserved"    yes "$(remote_has pico/spd_pico.uf2)"
check "run3: ctest.log still published"   yes "$(remote_has pc/ctest.log)"
if remote_show report.md | grep -q 'pc/spd_pc.*\*\*missing\*\*'; then
    echo "PASS  run3: report says pc binary missing (honest)"
else
    echo "FAIL  run3: report still claims a pc binary"
    fail=$((fail + 1))
fi

# ---- run 4: pc-windows publishes; pc/ and pico/ must survive ------------
mkdir -p "$WORK/a4/pc-windows"
echo exe    > "$WORK/a4/pc-windows/spd_pc.exe"
echo dll    > "$WORK/a4/pc-windows/SDL2.dll"
# sdl2-compat: SDL2.dll itself loads SDL3.dll, so the artifact must carry both.
echo dll3   > "$WORK/a4/pc-windows/SDL3.dll"
echo readme > "$WORK/a4/pc-windows/README.txt"
( cd "$WORK" && bash "$SCRIPT" a4 pc-windows ) >/dev/null 2>&1
check "run4: pc-windows exe published"    yes "$(remote_has pc-windows/spd_pc.exe)"
check "run4: pc-windows SDL2.dll published" yes "$(remote_has pc-windows/SDL2.dll)"
check "run4: pc-windows SDL3.dll published" yes "$(remote_has pc-windows/SDL3.dll)"
check "run4: pc ctest.log preserved"      yes "$(remote_has pc/ctest.log)"
check "run4: pico uf2 preserved"          yes "$(remote_has pico/spd_pico.uf2)"
if remote_show report.md | grep -q 'pc-windows/spd_pc.exe.*present'; then
    echo "PASS  run4: report knows about pc-windows"
else
    echo "FAIL  run4: report does not mention pc-windows"
    fail=$((fail + 1))
fi

# ---- run 5: pc publishes again; pc-windows must NOT be clobbered --------
mkdir -p "$WORK/a5/pc"
echo binary > "$WORK/a5/pc/spd_pc"
echo build  > "$WORK/a5/pc/build.log"
( cd "$WORK" && bash "$SCRIPT" a5 pc ) >/dev/null 2>&1
check "run5: pc binary republished"       yes "$(remote_has pc/spd_pc)"
check "run5: pc-windows exe PRESERVED"    yes "$(remote_has pc-windows/spd_pc.exe)"

# ---- run 6: pc-windows produced nothing; its stale payload is cleared --
mkdir -p "$WORK/a6/pc-windows"
: > "$WORK/a6/pc-windows/build.log"
( cd "$WORK" && bash "$SCRIPT" a6 pc-windows ) >/dev/null 2>&1
check "run6: stale pc-windows exe CLEARED" no "$(remote_has pc-windows/spd_pc.exe)"
check "run6: pc binary preserved"          yes "$(remote_has pc/spd_pc)"

# ---- invariants --------------------------------------------------------
check "no build/ in branch"               no  "$(remote_has build)"
check "no .git/ in branch"                no  "$(remote_has .git/config)"
check "README present"                    yes "$(remote_has README.md)"
COMMITS=$(git --git-dir="$WORK/remote.git" rev-list --count ci-artifacts)
check "branch is orphaned (1 commit)"     1 "$COMMITS"
if git --git-dir="$WORK/remote.git" rev-parse --verify -q main >/dev/null; then
    echo "FAIL  a 'main' ref appeared in the remote"
    fail=$((fail + 1))
else
    echo "PASS  no 'main' ref touched"
fi

echo
if [ "$fail" -ne 0 ]; then
    echo "$fail check(s) failed"
    exit 1
fi
echo "all publish checks passed"
