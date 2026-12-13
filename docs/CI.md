# CI

CI is the only compiler this project has. Nothing is installed on a developer
machine, so **the workflow is the build of record** and its published output is
the feedback channel. Everything here is designed so that results are readable
with a plain `git fetch` and no API token.

## Workflows

| File | Runs on | Does |
| --- | --- | --- |
| `pc.yml` | push to `main`, manual | static checks → float-determinism guard → `spd_pc` + tests on gcc/clang |
| `pico.yml` | push to `main`, manual | arm-none-eabi + pico-sdk → `spd_pico.uf2` |

**Neither runs on `pull_request`.** That is deliberate: forks must not be able to
write to this repository through the publish step. Consequence: a PR from a fork
gets no CI. Push a branch into the repo instead.

## Reading results

```bash
git fetch origin ci-artifacts
git show origin/ci-artifacts:report.md      # start here
git show origin/ci-artifacts:status.json    # machine readable
git show origin/ci-artifacts:pc/build.log   # full log
```

`report.md` carries the head SHA, per-item present/missing status, and every
compiler error **deduplicated and grouped by file**, with runner paths and
timestamps stripped. It is written even when everything fails, which is the case
it exists for.

## The `ci-artifacts` branch contract

- It is an **orphan** branch, force-pushed and rewritten on every run. Exactly
  one commit, no history. Do not branch from it.
- The only ref any workflow force-pushes is `ci-artifacts`. `main` is never
  touched by CI.
- Layout:

```
report.md            always
status.json          always, valid JSON even on total failure
pc/spd_pc            only when the desktop build produced a binary
pc/build.log         configure + build, concatenated across matrix legs
pc/ctest.log         ctest output (may be empty)
pc/logs/<leg>/*.log  per-leg logs
pico/spd_pico.uf2    only on success
pico/spd_pico.elf
pico/size.txt        arm-none-eabi-size -A
pico/build.log
README.md            generated index
```

### Two workflows, one branch

`pc` and `pico` both publish here, so the code that merges is shared:
`tools/publish_ci_artifacts.sh`. Each run declares the top-level paths it owns
(`pc` or `pico`):

- **owned paths are replaced wholesale** — if this run did not produce
  `pc/spd_pc`, the previously published binary is *deleted*, because the branch
  must never advertise an artifact this commit did not build;
- **everything else is preserved** — a pico run cannot delete pc's output.

`tools/test_publish_ci_artifacts.sh` proves this against a throwaway bare repo,
including the stale-binary case. Run it after touching the script.

## Tooling

| Script | Role | Tested by |
| --- | --- | --- |
| `tools/check_cmake.py` | CMake tree invariants: paren balance, preset references, load-bearing include ordering, float guard present *and called* | runs as CI step 1 |
| `tools/check_flags.py` | reads `compile_commands.json`, rejects any command line that actually receives `-ffast-math`/`-Ofast`/`/fp:fast` | `tools/test_check_flags.py` (8 fixtures) |
| `tools/check_workflows.py` | the workflows' own contract: no `pull_request` trigger, `permissions: contents: write`, `persist-credentials: false`, shared publish script, disjoint owned paths | run locally |
| `tools/make_ci_report.py` | builds `report.md` + `status.json`; never raises, tolerates zero artifacts | `tools/test_make_ci_report.py` |
| `tools/publish_ci_artifacts.sh` | merges into the orphan branch and force-pushes it | `tools/test_publish_ci_artifacts.sh` (12 checks) |

Local run of all of them:

```bash
python3 tools/check_cmake.py
python3 tools/check_workflows.py
python3 tools/test_check_flags.py
python3 tools/test_make_ci_report.py
bash tools/test_publish_ci_artifacts.sh
```

## Things that bit us, kept as a list

- A source grep for `-ffast-math` matched its own documentation twice. The answer
  is not a better regex: check the compile commands instead (`check_flags.py`).
- `grep -- pattern` makes following `--include=` flags filenames. Never put `--`
  before a pattern followed by options.
- `submodules: recursive` on checkout does nothing when the repo has no
  `.gitmodules`; the SDK must be cloned explicitly.
- pico-sdk must be imported **before** `project()`, or the ARM toolchain file is
  silently ignored. `check_cmake.py` enforces the ordering.
- `actions/checkout` persists credentials by default, and its `http.extraheader`
  competes with an `x-access-token` push URL. Publish jobs set
  `persist-credentials: false`.
- `continue-on-error` still lets a later `needs:` job read a fake success, so the
  report infers outcomes from **which artifacts exist**, not from job
  conclusions.
- A `concurrency` group shared across two workflows cancels one of them; they
  must be scoped per workflow when both feed one branch.

## If the push fails

The publish step prints `git ls-remote` output first, so an auth failure is
visible rather than silent. If it 403s, the repository setting is the cause:

> Settings → Actions → General → Workflow permissions → **Read and write
> permissions**

That is a one-time manual switch and cannot be set from a workflow file.
