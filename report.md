## Did it compile?

**No compilation was attempted this run** - no stage record and no build tree were published. A "0 errors" figure here is meaningless.

## First error

**No compiler errors in the published logs.**

# spd_mcu CI report

- repo: `hxc1818/spd_for_MCU-`
- **report generated from commit: `00f3174de255`** on `main`
- artifact build commit: `00f3174de255` (same, this run)
- run: `51964173140` (event: `push`)
- artifacts found: 0 payload(s), 6 file(s) total, 4 log(s)

## Outcomes

Inferred from published artifacts, not from job conclusions:

| item | state |
| --- | --- |
| `pc/spd_pc` | **missing** |
| `pc-windows/spd_pc.exe` | **missing** |
| `pc/ctest.log` | **missing** |
| `pico/spd_pico.uf2` | **missing** |
| `pico/spd_pico.elf` | **missing** |

Compiler errors: **0**

## Publish-job liveness

`pico/publish-ran.txt` - **this commit's** publish job ran.

```
workflow=pico
job=publish
started_at=2026-12-26T15:08:35Z
commit=00f3174de255164212abd5ff040f844488ae587c
event=push
run_id=51964173140
needs.firmware.result=failure
```

`pico-publish-ran.txt` - **this commit's** publish job ran.

```
workflow=pico
job=publish
started_at=2026-12-26T15:08:35Z
commit=00f3174de255164212abd5ff040f844488ae587c
event=push
run_id=51964173140
needs.firmware.result=failure
```

## Errors by file

No compiler errors found in the published logs.

## Files published

- `pico-publish-ran.txt`
- `pico/build.log`
- `pico/commit.txt`
- `pico/publish-ran.txt`
- `pico/size.txt`
- `report.md`

## How to read this

```bash
git fetch origin ci-artifacts
git show origin/ci-artifacts:report.md
```

The branch is rewritten by every push (orphan, force-pushed). It is a
build output, not history - do not branch from it.
