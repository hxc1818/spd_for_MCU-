"""Validate both workflows: YAML parses, publish job is shaped correctly."""
import json
import sys
from pathlib import Path

# A traceback says "the checker is broken". This says "the environment is
# missing something", which is the actual problem - and that distinction cost ten
# rounds: static-checks died on this import, its dependants never started,
# nothing compiled, and every downstream diagnostic reported on a build that
# never happened. A checker must never fail for an environmental reason without
# naming the environment as the cause.
try:
    import yaml
except ImportError:  # pragma: no cover - environment guard
    sys.exit(
        "check_workflows.py needs PyYAML, which this environment does not have.\n"
        "  This is an ENVIRONMENT problem, not a code problem.\n"
        "  Fix: pip install 'pyyaml>=6,<7'\n"
        "  CI: actions/setup-python does NOT install it; add the pip line.")

ROOT = Path(__file__).resolve().parent.parent
problems = []
# Non-fatal findings: a legitimate temporary state that must not be forgotten.
# Warnings print but exit 0, so a diagnostic experiment is not blocked - while a
# permanently landed experiment still shows up in every run.
warnings = []

# expressions like ${{ ... }} are fine as YAML strings; the danger is a typo
# such as `${{ secrets:ghi }}`, which YAML still parses as a string but GitHub
# rejects. Check the shape of every expression we use.
import re
EXPR = re.compile(r'\$\{\{(.*?)\}\}')

for name in ('pc.yml', 'pico.yml'):
    path = ROOT / '.github' / 'workflows' / name
    text = path.read_text(encoding='utf-8')

    for m in EXPR.finditer(text):
        body = m.group(1).strip()
        # valid forms we use: secrets.X, github.X, matrix.X, needs.X, steps.X,
        # runner.X, env.X, always()
        if not re.match(r'^(secrets\.\w+|github\.\w+|matrix\.\w+|needs\.\w+|'
                        r'steps\.\w+\.\w+|runner\.\w+|env\.\w+|always\(\)|'
                        r'[^:]*[\w\)\]]$)', body):
            problems.append(f"{name}: malformed expression ${{{{{body}}}}}")

    try:
        doc = yaml.safe_load(text)
    except Exception as exc:
        problems.append(f"{name}: YAML error: {exc}")
        continue

    if not isinstance(doc, dict):
        problems.append(f"{name}: top level is not a mapping")
        continue

    # --- the publishing contract ---------------------------------------
    triggers = doc.get(True) or doc.get('on') or {}
    if isinstance(triggers, dict):
        if 'pull_request' in triggers:
            problems.append(f"{name}: must not run on pull_request "
                            "(forks could write to the repo)")
    jobs = doc.get('jobs', {})
    if 'publish' not in jobs:
        problems.append(f"{name}: no publish job")
        continue

    # Every job must have a name/steps structure. A step that leaks into the
    # next job block (which happened when a `jobs:` key was deleted by a bad
    # edit) still parses as valid YAML, so assert the shape explicitly.
    for jname, job in jobs.items():
        if not isinstance(job, dict):
            problems.append(f"{name}: job '{jname}' is not a mapping")
            continue
        if 'runs-on' not in job:
            problems.append(
                f"{name}: job '{jname}' has no runs-on - a step has probably "
                "leaked into it from the previous job block")
        if 'steps' not in job:
            problems.append(f"{name}: job '{jname}' has no steps")
    if 'float-determinism-guard' not in jobs and 'pc' in name:
        problems.append(f"{name}: float-determinism-guard job is missing")

    # The pc workflow owns the pc-windows publish path, so it must actually
    # build it on a Windows runner. Without this job the publish step would own
    # a path nothing produces - and dutifully delete the previous exe.
    if name == 'pc.yml':
        windows_jobs = [j for j in jobs.values()
                        if isinstance(j, dict)
                        and str(j.get('runs-on', '')).startswith('windows')]
        if not windows_jobs:
            problems.append(
                f"{name}: no job runs on a Windows runner, but the publish "
                "contract includes the pc-windows path")

    pub = jobs['publish']
    steps = pub.get('steps', [])
    flat = yaml.safe_dump(pub)

    if pub.get('permissions', {}).get('contents') != 'write':
        problems.append(f"{name}: publish job must declare "
                        "permissions: contents: write")
    if 'always()' not in str(pub.get('if', '')):
        problems.append(f"{name}: publish job must use if: always()")
    if not pub.get('needs'):
        # Diagnostic experiments deliberately remove `needs` to isolate whether
        # a job is schedulable at all. That is legitimate temporarily, so this
        # is a warning rather than an error - but it must be stated, because a
        # publish job with no `needs` runs BEFORE the build and will therefore
        # always publish empty artifacts. If someone lands this permanently, the
        # report will say "no compilation was attempted" forever.
        warnings.append(
            f"{name}: publish job has no `needs:` - it will run concurrently with "
            "the build and publish empty artifacts. Fine as a one-off "
            "diagnostic; must be restored before merging.")

    # Both workflows force-push one branch, so their publish jobs must share a
    # concurrency group or they can interleave and erase each other's work.
    conc = pub.get('concurrency') or {}
    if isinstance(conc, dict):
        if conc.get('group') != 'ci-artifacts-publish':
            problems.append(
                f"{name}: publish job concurrency group must be "
                "'ci-artifacts-publish' so pc and pico serialize")
        if conc.get('cancel-in-progress') is not False:
            problems.append(
                f"{name}: publish concurrency must not cancel in progress "
                "(a half-written branch is worse than a stale one)")
    else:
        problems.append(f"{name}: publish job needs a concurrency group")

    script = ROOT / 'tools' / 'publish_ci_artifacts.sh'
    if script.exists():
        if 'publish_ci_artifacts.sh' not in flat:
            problems.append(f"{name}: publish job does not call the shared script")
    else:
        problems.append("tools/publish_ci_artifacts.sh is missing")

    # make_ci_report must be invoked with --status-out
    if 'make_ci_report.py' not in flat:
        problems.append(f"{name}: publish job does not build a report")
    elif '--status-out' not in flat:
        problems.append(f"{name}: publish job does not write status.json")

    # THE structural invariant: only the push may fail the publish job. Every
    # other step must be continue-on-error, or a failed compile kills the report
    # - exactly when the report matters most.
    for step in steps:
        if not isinstance(step, dict):
            continue
        label = step.get('name') or step.get('uses') or '?'
        is_push = (step.get('id') == 'push'
                   or 'Push orphan branch' in str(step.get('name', '')))
        if is_push:
            continue
        if step.get('uses') in ('actions/upload-artifact@v4',):
            continue          # guarded by if: always()
        if step.get('continue-on-error') is not True:
            problems.append(
                f"{name}: publish step '{label}' is not continue-on-error; "
                "only the push may fail this job")

    # download-artifact throws when nothing matches.
    dl = [s for s in steps
          if isinstance(s, dict) and 'download-artifact' in s.get('uses', '')]
    if not dl:
        problems.append(f"{name}: publish job never downloads artifacts")
    for s in dl:
        if s.get('continue-on-error') is not True:
            problems.append(f"{name}: download-artifact must be continue-on-error")

    # The push step must record its own failure reason.
    push_steps = [s for s in steps
                  if isinstance(s, dict) and 'Push orphan branch' in str(s.get('name', ''))]
    if not push_steps:
        problems.append(f"{name}: no 'Push orphan branch' step")
    else:
        body = str(push_steps[0])
        if 'push-error.txt' not in body:
            problems.append(f"{name}: push step must write push-error.txt")
        if 'GITHUB_OUTPUT' not in body:
            problems.append(f"{name}: push step must publish its outcome")

    # no submodule checkout: the repo has no .gitmodules
    for jname, job in jobs.items():
        for step in job.get('steps', []) or []:
            if isinstance(step, dict):
                uses = step.get('uses', '')
                if 'actions/checkout' in uses:
                    with_ = step.get('with') or {}
                    if with_.get('submodules'):
                        problems.append(
                            f"{name}:{jname}: checkout uses 'submodules' but "
                            "the repo has no .gitmodules")

    # ------------------------------------------------------------------
    # `cp -f "$d"/*.log  <file>` is wrong unless the glob matches exactly one
    # file: cp refuses with 2+ ("target is not a directory") and creates
    # nothing with 0. Behind `|| true` and a pre-created `: > dest`, that
    # leaves a 0-byte file that looks like a successful capture. This is what
    # made pico/build.log empty on every run.
    # Only real command lines are inspected: comments are stripped first so
    # this document cannot trip it.
    # ------------------------------------------------------------------
    code_lines = []
    for lineno, line in enumerate(text.splitlines(), 1):
        stripped = line.lstrip()
        if stripped.startswith('#'):
            continue
        # drop trailing shell comments too
        code_lines.append(re.sub(r'\s+#.*$', '', line))
    cp_glob = re.compile(
        r'\bcp\s+(?:-[a-zA-Z]+\s+)*["\']?[^"\'\s]*\*[^"\'\s]*["\']?\s+'
        r'(?:"?[^"\s]*\.(?:log|txt|json|md)"?)\s*(?:$|2>|\|)')
    for line in code_lines:
        if cp_glob.search(line):
            problems.append(
                f"{name}: `cp <glob> <file>` in a shell step - with 0 or 2+ "
                "matches this silently leaves an empty/pre-existing file. "
                "Concatenate with a for-loop instead.")
            break

    # Capture must be shell-level, not a cp after the fact.
    if 'tee -a out/' not in text and 'tee -a artifacts/' not in text:
        problems.append(f"{name}: build output is not teed at the shell level, "
                        "so a failing step leaves no log")

    # A breadcrumb written before anything else runs.
    if name == 'pico.yml' and 'pico job started' not in text:
        problems.append(f"{name}: no start-of-job breadcrumb in the build log")

    # Liveness proof: a file written by the publish job before it can fail, so
    # "publish never ran" is distinguishable from "publish ran and failed".
    if f'{name.split(".")[0]}-publish-ran.txt' not in text:
        problems.append(
            f"{name}: no publish liveness record. Without it, 'the publish job "
            "never ran' and 'it ran and failed' are indistinguishable from the "
            "branch alone.")

    # A cancelled run never reaches `publish`, and `if: always()` cannot rescue
    # it. cancel-in-progress: true silently guarantees the publish job starves
    # whenever pushes are frequent.
    wconc = doc.get('concurrency') or {}
    if isinstance(wconc, dict) and wconc.get('cancel-in-progress') is True:
        problems.append(
            f"{name}: workflow concurrency.cancel-in-progress is true - a "
            "cancelled run never reaches publish, so the branch goes stale")

    # Advisory checks must not be able to abort the pico build before it has
    # produced any diagnostic output.
    if name == 'pico.yml':
        for step in jobs.get('firmware', {}).get('steps', []) or []:
            if isinstance(step, dict) and 'Static checks' == str(step.get('name')):
                if step.get('continue-on-error') is not True:
                    problems.append(
                        f"{name}: 'Static checks' must be continue-on-error on "
                        "the pico job, or it kills the build before any "
                        "diagnostic output exists")

# ---- the two workflows must publish disjoint, documented paths ----------
# Format-tolerant: the invocation is wrapped across lines in both files.
WANT = {
    'pc.yml': ['pc', 'pc-windows', 'report.md', 'status.json'],
    'pico.yml': ['pico', 'report.md', 'status.json'],
}
declared = {}
for name, want in WANT.items():
    text = (ROOT / '.github' / 'workflows' / name).read_text(encoding='utf-8')
    m = re.search(r'publish_ci_artifacts\.sh\s*\\?\s*\n?\s*artifacts\b([^\n]*)',
                  text)
    if not m:
        problems.append(f"{name}: cannot find the publish script invocation")
        continue
    args = m.group(1).split()
    declared[name] = args
    for w in want:
        if w not in args:
            problems.append(f"{name}: publish args missing '{w}' (got {args})")

# report.md and status.json are DERIVED from the merged branch, not owned by
# either workflow (docs/CI.md), so they are excluded here. Everything else a
# workflow declares is replaced wholesale by that run - a path declared twice
# means one workflow silently deletes the other's artifacts.
owned = {name: {a for a in args if a not in ('report.md', 'status.json')}
         for name, args in declared.items()}
shared = owned.get('pc.yml', set()) & owned.get('pico.yml', set())
if shared:
    problems.append(
        f"pc.yml and pico.yml both declare owned publish path(s) "
        f"{sorted(shared)} - one run would delete the other's artifacts")

# ---- the shared script must guard the force push -----------------------
sh = (ROOT / 'tools' / 'publish_ci_artifacts.sh').read_text(encoding='utf-8')
if '--force' not in sh:
    problems.append("publish script never force-pushes")
if re.search(r'push[^\n]*--force[^\n]*\bmain\b', sh):
    problems.append("publish script force-pushes main - destructive")
for guard in ('rm -rf .git', 'BRANCH="ci-artifacts"'):
    if guard not in sh:
        problems.append(f"publish script missing guard: {guard}")
if 'git clone' not in sh or 'BRANCH' not in sh:
    problems.append("publish script does not preserve the other workflow's files "
                    "(two workflows force-pushing one branch would clobber)")
# The first run has no branch; that must not be fatal.
if re.search(r'git clone[^\n]*ci-artifacts[^\n]*$', sh, re.M):
    problems.append("publish script's clone of the branch must be allowed to "
                    "fail (it does not exist on the first run)")
if 'set -e' in sh.split('\n')[17] or re.search(r'^set -e', sh, re.M):
    problems.append("publish script must not use `set -e`: a missing branch or a "
                    "failed listing would abort before the push")

# Checkout in a publish job must not persist credentials: it writes an
# http.extraheader that competes with the x-access-token URL and 403s.
for name in ('pc.yml', 'pico.yml'):
    text = (ROOT / '.github' / 'workflows' / name).read_text(encoding='utf-8')
    doc = yaml.safe_load(text)
    pub = doc.get('jobs', {}).get('publish', {})
    for step in pub.get('steps', []) or []:
        if isinstance(step, dict) and 'actions/checkout' in step.get('uses', ''):
            with_ = step.get('with') or {}
            if with_.get('persist-credentials') is not False:
                problems.append(f"{name}: publish checkout must set "
                                "persist-credentials: false")

if problems:
    print("WORKFLOW PROBLEMS:")
    for p in problems:
        print("  -", p)
    sys.exit(1)
for w in warnings:
    print("WARNING:", w)
print("workflow checks passed" + (f" ({len(warnings)} warning(s))" if warnings else ""))
