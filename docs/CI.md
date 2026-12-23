# CI

CI is the only compiler this project has. Nothing is installed on a developer
machine, so **the workflow is the build of record** and its published output is
the feedback channel. Everything here is designed so that results are readable
with a plain `git fetch` and no API token.

## Workflows

| File | Runs on | Does |
| --- | --- | --- |
| `pc.yml` | push to `main`, manual | static checks → float-determinism guard → `spd_pc` + tests on gcc/clang → `spd_pc.exe` on windows-latest (MinGW-w64/UCRT64) |
| `pico.yml` | push to `main`, manual | arm-none-eabi + pico-sdk → `spd_pico.uf2` |

**Neither runs on `pull_request`.** That is deliberate: forks must not be able to
write to this repository through the publish step. Consequence: a PR from a fork
gets no CI. Push a branch into the repo instead.

## Verification

Every checker must be proven to FAIL on the bug it claims to catch. Two checkers
were confidently green on broken input:

1. `check_cmake.py` validated preset *references* but not preset *schema*, so a
   `binaryDir` inside a `testPresets` entry passed while CMake refused to parse
   the entire presets file — and every PC CI configure died before compiling a
   single source file. The only symptom was "no binary".
2. `check_workflows.py` validated job fields but not job *shape*, so a deleted
   `float-determinism-guard:` key left its steps merged into the previous job
   and still "passed".
3. `check_cmake.py`'s float-flag pattern did not accept `)` as a flag
   terminator, so `target_compile_options(x PRIVATE -ffast-math)` — the most
   natural spelling — was **invisible** to it. And tightening it broke the
   opposite case, a flag inside `-DMSG="never use -Ofast"`, which is prose.

The last one is why `check_flags.py` tokenises with `shlex` instead of matching
a regex against the line: a define is a string, a flag is a flag, and no single
regex separates them correctly.

`tools/test_checkers_bite.py` is the meta-check. It copies the real repo, applies
one mutation per known bug class, and asserts the corresponding checker rejects
it — with an unmutated baseline run first, so "fails on the mutation" cannot be
faked by failing on everything:

```
checker                mutation                           result
check_presets.py       schema field in wrong section      detected
check_cmake.py         schema field in wrong section      detected
check_cmake.py         unbalanced paren                   detected
check_cmake.py         forbidden float flag               detected
check_workflows.py     deleted job key                    detected
check_includes.py      parent-relative include            detected
all checker/mutation pairs behave correctly
```

Add a pair here whenever a checker is added or a bug class is discovered. The
rule of thumb, stated so it survives this conversation: **a checker that has no
failing case is not a check, it is decoration.**

## Reading results

```bash
git fetch origin ci-artifacts
git show origin/ci-artifacts:report.md      # start here
git show origin/ci-artifacts:status.json    # machine readable
git show origin/ci-artifacts:pc/build.log   # full log
# the Windows bundle, when the windows job produced one - take the whole dir:
git archive origin/ci-artifacts pc-windows | tar -x
```

`pc-windows/` carries `spd_pc.exe` plus its **complete runtime DLL closure**
(SDL2.dll, SDL3.dll because MSYS2's SDL2 is sdl2-compat, the mingw runtime
`libgcc_s_seh-1.dll`/`libstdc++-6.dll`/`libwinpthread-1.dll`, and anything else
the closure finds). Every file must stay next to the exe; run `spd_pc.exe`
from that directory. No SDL or MinGW install is needed on the target machine.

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
pc-windows/spd_pc.exe  only when the Windows build produced a binary
pc-windows/*.dll     complete runtime closure (SDL2/SDL3 + mingw) the exe loads
pc-windows/README.txt  how to run + the shipped DLL list
pc-windows/build.log   configure + build
pc-windows/ldd.txt     DLL resolution check
pico/spd_pico.uf2    only on success
pico/spd_pico.elf
pico/size.txt        arm-none-eabi-size -A
pico/build.log
README.md            generated index
```

### Two workflows, one branch

`pc` and `pico` both publish here, so the merge code is shared:
`tools/publish_ci_artifacts.sh`. Each run declares the top-level paths it owns:
the `pc` workflow owns `pc` **and** `pc-windows` (the Windows exe is built by
the same workflow), the `pico` workflow owns `pico`:

- **owned paths are replaced wholesale** — if this run did not produce
  `pc/spd_pc`, the previously published binary is *deleted*, because the branch
  must never advertise an artifact this commit did not build;
- **everything else is preserved** — a pico run cannot delete pc's output.

> [!IMPORTANT]
> **`report.md` and `status.json` are NOT owned by either workflow.** They are
> *derived*: after the merge, the script regenerates them from the merged tree.

This is the single most expensive mistake made in this project so far, and the
distinction is worth stating precisely, because the two failures are not equally
bad:

| failure | effect | why it is worse |
| --- | --- | --- |
| losing data | a file is gone from the branch | visible, self-announcing |
| **lying about data** | the branch still holds `pc/spd_pc`, but the report says `pc/spd_pc: missing` | sends people to fix the wrong thing |

Both workflows originally listed `report.md` as owned. Each run downloads only
its **own** artifacts, so a pico run generated a report from a tree containing
only pico — and then overwrote pc's report with it. The branch was correct the
whole time; the report was not. Two rounds of work were aimed at a
non-existent clobbering bug as a result.

The rule that follows: **a path that describes the whole branch cannot be owned
by one producer of it.** Derive it after the merge, or do not publish it.

`tools/test_publish_ci_artifacts.sh` asserts exactly this (`run2: report still
knows about pc`), so the mistake cannot silently come back.

### Race prevention

Two workflows force-pushing one branch can interleave: pico clones at T0, pc
pushes at T1, pico's force-push erases what its clone never saw. Two defences:

1. both publish jobs declare the same `concurrency` group
   (`ci-artifacts-publish`) with `cancel-in-progress: false`, so they serialise;
2. the script re-clones and retries the whole merge up to 2× if the push races.

Retry was chosen over serialising the *builds* because putting the PC feedback
loop behind pico's ~400 MB SDK clone would add ten minutes to the loop every
translation worker depends on. Retries are loud: `::warning::` on each race,
and a final failure writes `push-error.txt` next to the artifacts.

### Staleness: the report names its commit

`report.md` states **the commit the report was generated from** next to **the
commit the artifacts were built from**, taken from `commit.txt` which each
workflow writes beside its artifacts. If they differ, a warning banner appears
*above the title*, naming both SHAs.

Without this, a stale branch and a fresh one look identical — which misled a
whole round of work once already. If the banner appears, read the results as
belonging to the artifact SHA, not the report SHA.

## Tooling

| Script | Role | Tested by |
| --- | --- | --- |
| `tools/check_cmake.py` | CMake tree invariants: paren balance, preset references, load-bearing include ordering, float guard present *and called* | runs as CI step 1 |
| `tools/check_flags.py` | reads `compile_commands.json`, rejects any command line that actually receives `-ffast-math`/`-Ofast`/`/fp:fast` | `tools/test_check_flags.py` (8 fixtures) |
| `tools/check_workflows.py` | the workflows' own contract: no `pull_request` trigger, `permissions: contents: write`, `persist-credentials: false`, shared publish script, disjoint owned paths | run locally |
| `tools/make_ci_report.py` | builds `report.md` + `status.json`; never raises, tolerates zero artifacts | `tools/test_make_ci_report.py` |
| `tools/publish_ci_artifacts.sh` | merges into the orphan branch and force-pushes it | `tools/test_publish_ci_artifacts.sh` (27 checks) |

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
- The Debug noexcept leg builds one executable per test (384 at the time, 445
  today) and filled the ubuntu runner's disk - the final links died with
  `ld.bfd: final link failed: No space left on device` while every test passed
  on the other legs. Two fixes, both scoped to the build job: remove
  preinstalled SDKs (dotnet, Android, ghc, CodeQL) and prune docker images
  before installing the toolchain, and link that leg with
  `-Wl,--strip-debug` via `CMAKE_EXE_LINKER_FLAGS` (the leg proves
  `-fno-exceptions`/`-fno-rtti` semantics, not debuggability).
  `/opt/hostedtoolcache/Python` and `/usr/lib` are deliberately left alone
  (setup-python and apt need them). Note `-DCMAKE_CXX_FLAGS_DEBUG=-g0` does NOT
  work: `spd_options.cmake` FORCEs that variable to `-O0 -g` at configure time,
  so the linker is the only workflow-level place to drop debug info.

## If the push fails

The publish step prints `git ls-remote` output first, so an auth failure is
visible rather than silent. If it 403s, the repository setting is the cause:

> Settings → Actions → General → Workflow permissions → **Read and write
> permissions**

That is a one-time manual switch and cannot be set from a workflow file.
