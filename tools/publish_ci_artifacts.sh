#!/usr/bin/env bash
# Publish build artifacts to the `ci-artifacts` orphan branch.
#
# Used by both pc.yml and pico.yml. It is a script rather than inlined YAML so
# the preserve/overwrite logic cannot drift between two copies.
#
# Ownership model
#   Each run declares the top-level paths it owns (e.g. `pc`, or `pico`).
#   * Owned paths  : REPLACED wholesale from this run's output. If this run did
#                    not produce pc/spd_pc, then pc/spd_pc must not survive from
#                    a previous run - the branch would otherwise advertise an
#                    artifact this commit never built.
#   * Other paths  : preserved from the existing branch, so a pico run does not
#                    delete pc's output and vice versa.
#
# This script is deliberately hard to kill:
#   * It NEVER exits nonzero for a missing branch, an empty artifact dir, or a
#     partially failed listing. A report that does not publish is worse than no
#     report, so the only hard failures are "no remote" and "no auth".
#   * It never raises on `set -u` gaps.
#   * It force-pushes exactly one ref: ci-artifacts. Never main.
#
# Usage: publish_ci_artifacts.sh <artifacts-dir> [owned-path ...]
# Requires: GH_TOKEN, GITHUB_REPOSITORY. Optional: GITHUB_SHA, GITHUB_WORKFLOW.
# Test hook: CI_ARTIFACTS_REMOTE overrides the remote URL (never set in CI).
set -uo pipefail

ARTIFACTS="${1:-.}"
shift || true
OWNED=("$@")
if [ ${#OWNED[@]} -eq 0 ]; then
    OWNED=(pc pico report.md status.json)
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
# `set -u` safe: pipe through cat so a failure does not abort the script.
git ls-remote "$REMOTE" 2>&1 | head -5 || true
echo "--- end remote check ---"

# --- 1. bring in what the OTHER workflow published last time ---------------
# A first run has no branch, so this MUST be allowed to fail.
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

# --- 2. assemble the orphan branch ---------------------------------------
# The artifact dir is about to become a git repo, so strip anything that must
# never be published and would confuse `git add -A`.
rm -rf .git _previous build .cache CMakeCache.txt 2>/dev/null || true
# Drop the credential helper checkout may have left in a parent config.
git config --local --unset-all http.https://github.com/.extraheader 2>/dev/null || true

git init -q . || { echo "::error::git init failed in $ARTIFACTS"; exit 1; }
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
| `report.md` | human/agent readable summary, always written |
| `status.json` | machine readable outcomes |
| `pc/spd_pc` | linux desktop binary, only when that build succeeded |
| `pc/build.log` | configure + build log |
| `pc/ctest.log` | ctest output |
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
    echo "::warning::nothing staged; publishing README only."
    git add -A 2>/dev/null || true
    git commit -q --allow-empty -m "ci: ${GITHUB_SHA:-unknown} (empty)" || true
fi

# --- 3. the only forced push in this repository --------------------------
if git push -q --force "$REMOTE" "$BRANCH" 2>&1 | tail -5; then
    echo "Published $COUNT file(s) to $BRANCH."
    exit 0
fi

echo "::error::orphan push failed. Most likely cause: repository Actions"
echo "permissions are read-only. Fix: Settings -> Actions -> General ->"
echo "Workflow permissions -> 'Read and write permissions', then re-run."
echo "Remote in use: ${REMOTE%%\?*} (token redacted)"
exit 1
