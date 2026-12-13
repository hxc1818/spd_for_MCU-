#!/usr/bin/env bash
# Exercise tools/publish_ci_artifacts.sh against a local bare repo, including
# the two properties that matter and are easy to get wrong:
#
#   1. Cross-workflow preservation: publishing `pico` must not delete `pc`.
#   2. Stale clearing: if this run did NOT produce a binary, the previously
#      published one must NOT survive - otherwise the branch advertises an
#      artifact this commit never built.
#
# Run: bash scratch/selftest_publish.sh
set -uo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SCRIPT="$HERE/../tools/publish_ci_artifacts.sh"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

export GH_TOKEN=dummy GITHUB_REPOSITORY=test/spd GITHUB_SHA=deadbeef1234
export GITHUB_WORKFLOW=test
export CI_ARTIFACTS_REMOTE="$WORK/remote.git"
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

# ---- run 1: pc publishes a binary and a report ---------------------------
mkdir -p "$WORK/a1/pc"
echo binary   > "$WORK/a1/pc/spd_pc"
echo ctestlog > "$WORK/a1/pc/ctest.log"
echo "# report 1" > "$WORK/a1/report.md"
echo '{}'        > "$WORK/a1/status.json"
( cd "$WORK" && bash "$SCRIPT" a1 pc report.md status.json ) >/dev/null 2>&1
check "run1: pc binary published"        yes "$(remote_has pc/spd_pc)"
check "run1: report published"           yes "$(remote_has report.md)"

# ---- run 2: pico publishes; must NOT delete pc --------------------------
mkdir -p "$WORK/a2/pico"
echo uf2 > "$WORK/a2/pico/spd_pico.uf2"
echo "# report 2" > "$WORK/a2/report.md"
echo '{}'        > "$WORK/a2/status.json"
( cd "$WORK" && bash "$SCRIPT" a2 pico report.md status.json ) >/dev/null 2>&1
check "run2: pico uf2 published"          yes "$(remote_has pico/spd_pico.uf2)"
check "run2: pc binary PRESERVED"         yes "$(remote_has pc/spd_pc)"
check "run2: report updated in place"     yes "$(remote_has report.md)"

# ---- run 3: pc still owns pc/ but produced NO binary -------------------
# This is the honesty test: the stale pc/spd_pc from run 1 must be gone.
mkdir -p "$WORK/a3/pc"
: > "$WORK/a3/pc/ctest.log"          # ran, failed, no binary
echo "# report 3" > "$WORK/a3/report.md"
echo '{}'        > "$WORK/a3/status.json"
( cd "$WORK" && bash "$SCRIPT" a3 pc report.md status.json ) >/dev/null 2>&1
check "run3: stale pc/spd_pc CLEARED"    no  "$(remote_has pc/spd_pc)"
check "run3: pico uf2 still preserved"   yes "$(remote_has pico/spd_pico.uf2)"
check "run3: ctest.log still published"  yes "$(remote_has pc/ctest.log)"

# ---- run 4: no build/ or .git pushed ----------------------------------
check "run4: no build/ in branch"        no  "$(remote_has build)"
check "run4: README present"             yes "$(remote_has README.md)"

# ---- the branch must be orphan: exactly one commit --------------------
COMMITS=$(git --git-dir="$WORK/remote.git" rev-list --count ci-artifacts)
check "branch is orphaned (1 commit)"    1 "$COMMITS"

# ---- main must be untouched -------------------------------------------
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
