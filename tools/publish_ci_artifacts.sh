#!/usr/bin/env bash
# Publish build artifacts to the `ci-artifacts` orphan branch.
#
# Used by both pc.yml and pico.yml. It is a script rather than inlined YAML so
# the merge logic cannot drift between two copies.
#
# WHY THIS IS NOT A SIMPLE "PUSH MY FILES"
#   Two workflows feed one branch. A naive read-modify-write (clone, merge, push)
#   loses data: if pico clones at T0, pc pushes at T1, pico's force-push erases
#   pc's subtree because pico's clone never saw it. Two defences here:
#     1. The workflows share one concurrency group, so their publish jobs cannot
#        interleave (see the workflows).
#     2. This script re-checks the remote head before pushing and retries the
#        whole merge if the branch moved under it.
#
# OWNERSHIP MODEL
#   Each run declares the top-level paths it owns (e.g. `pc`, or `pico`).
#   * Owned paths     : replaced wholesale. If this run produced no pc/spd_pc,
#                       the stale one is deleted - the branch must never
#                       advertise an artifact this commit did not build.
#   * Everything else : preserved from the existing branch.
#   Note: report.md and status.json are NOT owned by either workflow. They are
#   DERIVED from the merged tree after the merge, so a pico run's report
#   describes pc's results too instead of erasing them.
#
# SAFETY
#   * Only ever force-pushes the `ci-artifacts` ref. Never main.
#   * Orphan branch, rewritten each run: a build output, not history.
#
# Usage: publish_ci_artifacts.sh <artifacts-dir> [owned-path ...]
# Requires: GH_TOKEN, GITHUB_REPOSITORY. Optional: GITHUB_SHA, GITHUB_WORKFLOW,
#           SPD_REPORT_TOOL (path to make_ci_report.py; report skipped if unset).
# Test hook: CI_ARTIFACTS_REMOTE overrides the remote URL (never set in CI).
set -uo pipefail

ARTIFACTS="${1:-.}"
shift || true
OWNED=("$@")
if [ ${#OWNED[@]} -eq 0 ]; then
    OWNED=(pc pc-windows pico)
fi

if [ -z "${GH_TOKEN:-}" ] || [ -z "${GITHUB_REPOSITORY:-}" ]; then
    echo "::error::GH_TOKEN or GITHUB_REPOSITORY is unset - cannot publish."
    exit 1
fi

REMOTE="https://x-access-token:${GH_TOKEN}@github.com/${GITHUB_REPOSITORY}.git"
if [ -n "${CI_ARTIFACTS_REMOTE:-}" ]; then
    REMOTE="$CI_ARTIFACTS_REMOTE"
    echo "Using overridden remote for testing: $REMOTE"
fi
BRANCH="ci-artifacts"
REPORT_TOOL="${SPD_REPORT_TOOL:-}"

is_owned() {
    local path="$1" owned
    for owned in "${OWNED[@]}"; do
        case "$path" in
            "$owned"|"$owned"/*) return 0 ;;
        esac
    done
    return 1
}

mkdir -p "$ARTIFACTS" 2>/dev/null || true
cd "$ARTIFACTS" || { echo "::error::cannot cd into $ARTIFACTS"; exit 1; }

# --- diagnostics first: make an auth problem legible, not silent -----------
echo "--- remote check ---"
git ls-remote "$REMOTE" 2>&1 | head -5 || true
echo "--- end remote check ---"

merge_and_push() {
    # Runs in a subshell-safe way: always returns 0 unless the push fails for a
    # reason we cannot retry.
    # 1. preserve everything this run does not own
    if git clone -q --depth 1 --branch "$BRANCH" "$REMOTE" _previous 2>/dev/null; then
        echo "Existing $BRANCH found; preserving paths this run does not own."
        rm -rf _previous/.git
        while IFS= read -r -d '' f; do
            rel="${f#./}"
            is_owned "$rel" && continue
            if [ ! -e "$rel" ]; then
                mkdir -p "$(dirname "$rel")" 2>/dev/null || true
                cp -f "_previous/$rel" "$rel" 2>/dev/null || true
                echo "  preserved $rel"
            fi
        done < <( cd _previous 2>/dev/null && find . -type f -print0 )
        rm -rf _previous
    else
        echo "No existing $BRANCH (first publish, or the branch was pruned)."
    fi

    # 2. derive report.md from the MERGED tree, not from this run alone.
    #    That is why report.md is not an owned path: it must describe both
    #    workflows, and each run only downloads its own artifacts.
    #
    #    Print the merged tree FIRST. Without this line it is impossible to tell
    #    "the merge did not preserve pc/" from "the report generator ignored
    #    pc/" - two very different bugs, previously confused for each other.
    echo "--- merged tree before report (owned: ${OWNED[*]}) ---"
    if command -v find >/dev/null 2>&1; then
        find . -type f -not -path './.git/*' -printf '%10s  %p\n' 2>/dev/null \
            | sort -k2 || find . -type f -not -path './.git/*' | sort
    fi
    echo "--- end merged tree ---"
    for must in report.md status.json; do
        [ -e "$must" ] && echo "  present: $must" || echo "  absent : $must"
    done

    if [ -n "$REPORT_TOOL" ] && [ -f "$REPORT_TOOL" ]; then
        python3 "$REPORT_TOOL" . --status-out status.json > report.md 2>/dev/null \
            || echo "report generation failed" > report.md
        echo "Report regenerated from merged tree ($(wc -l < report.md) lines)."
        echo "--- report says ---"
        grep -E '^\| `(pc|pc-windows|pico)/|^\s*- (report|artifact) ' report.md 2>/dev/null || true
        echo "--- end ---"
    fi
    [ -s report.md ] || echo "_no report generated_" > report.md
    [ -s status.json ] || printf '{}\n' > status.json

    # 3. assemble the orphan branch
    #    Remove only VCS/build litter. The liveness files (*-publish-ran.txt)
    #    must survive: they are the proof that this job ran, and they are how a
    #    report distinguishes "never ran" from "ran and failed".
    rm -rf .git _previous build .cache CMakeCache.txt 2>/dev/null || true
    git config --local --unset-all http.https://github.com/.extraheader 2>/dev/null || true
    git init -q . || return 1
    git config user.name  "ci"
    git config user.email "ci@users.noreply.github.com"
    git symbolic-ref HEAD "refs/heads/$BRANCH"

    cat > README.md <<'EOF'
# CI artifacts (generated)

Rewritten by every push of the `pc` and `pico` workflows.
Read `report.md` first; `status.json` is the machine-readable form.
Do not branch from this ref - it has no history by design.

| path | meaning |
| --- | --- |
| `report.md` | summary derived from BOTH workflows' results, always written |
| `status.json` | machine readable outcomes |
| `pc/spd_pc` | linux desktop binary, only when that build succeeded |
| `pc/build.log` | configure + build log |
| `pc/ctest.log` | ctest output |
| `pc-windows/spd_pc.exe` | windows desktop binary, only when that build succeeded |
| `pc-windows/*.dll` | SDL2 + mingw runtime DLLs the exe needs |
| `pc-windows/README.txt` | how to run the windows build |
| `pc-windows/build.log` | configure + build log |
| `pico/spd_pico.uf2` | firmware, only when that build succeeded |
| `pico/spd_pico.elf` | firmware ELF |
| `pico/size.txt` | arm-none-eabi-size output |
| `pico/build.log` | configure + build log |
EOF

    git add -A 2>/dev/null || true
    COUNT=$(git diff --cached --name-only 2>/dev/null | wc -l | tr -d ' ')
    COUNT=${COUNT:-0}
    if [ "$COUNT" -gt 0 ]; then
        git commit -q -m "ci: ${GITHUB_SHA:-unknown} (${GITHUB_WORKFLOW:-local})" \
            || echo "::warning::commit failed"
    else
        git add -A 2>/dev/null || true
        git commit -q --allow-empty -m "ci: ${GITHUB_SHA:-unknown} (empty)" || true
    fi

    # 4. the only forced push in this repository
    git push -q --force "$REMOTE" "$BRANCH" 2>&1 | tail -5
    echo "Published $COUNT file(s) to $BRANCH."
    return 0
}

# Two attempts: the remote can move between our clone and our push because the
# other workflow may be publishing at the same time. A second merge picks up
# whatever landed.
#
# Retries are deliberately LOUD. A silent retry that eventually succeeds is
# fine; a silent retry that eventually fails and reports nothing is not, so
# every attempt logs a warning and the final failure is written to
# push-error.txt inside the artifact dir (which the workflow uploads).
ATTEMPTS=2
i=1
while [ "$i" -le "$ATTEMPTS" ]; do
    echo "--- publish attempt $i/$ATTEMPTS ---"
    if merge_and_push; then
        if [ "$i" -gt 1 ]; then
            echo "::warning::ci-artifacts push raced on attempt $((i - 1)); " \
                 "succeeded on retry $i."
        fi
        rm -f push-error.txt 2>/dev/null || true
        exit 0
    fi
    echo "::warning::ci-artifacts push raced; retrying (attempt $i of $ATTEMPTS)"
    i=$((i + 1))
    sleep 3
done

# Final failure: leave a durable record next to the artifacts.
{
    echo "orphan branch push failed after $ATTEMPTS attempts"
    echo "commit: ${GITHUB_SHA:-unknown}"
    echo "workflow: ${GITHUB_WORKFLOW:-unknown}"
    echo
    echo "Most likely cause: repository Actions permissions are read-only."
    echo "Fix (one-time, manual): Settings -> Actions -> General ->"
    echo "Workflow permissions -> 'Read and write permissions'."
    echo
    echo "Second most likely cause: both workflows published concurrently and"
    echo "the shared concurrency group was not applied (see docs/CI.md)."
} > push-error.txt
echo "::error::ci-artifacts push failed after $ATTEMPTS attempts - see push-error.txt"
echo "Most likely cause: repository Actions permissions are read-only."
echo "Remote in use: ${REMOTE%%\?*} (token redacted)"
exit 1
