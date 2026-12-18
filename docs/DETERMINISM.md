# Float determinism

Shattered Pixel Dungeon's simulation (combat rolls, level generation, mob AI,
damage maths) uses floating point. For a port to be a *port* rather than a
lookalike, the same input must produce the same output on every platform: x86-64
desktop, CI, and the RP2350's Cortex-M33 with no FPU double-precision at all.

This document states the rules the build enforces.

## Rules

1. **`-ffast-math` is forbidden. Everywhere. Without exception.**
   It is not a "performance option we might revisit"; it is a correctness bug.
   `-ffast-math` implies `-ffinite-math-only`, `-funsafe-math-optimizations`,
   `-fassociative-math`, `-freciprocal-math` and `-fno-signed-zeros`, which
   together let the compiler reassociate sums, assume NaN and ±Inf never occur,
   replace division by reciprocal multiplication, and treat `-0.0 == 0.0`. A
   reassociated sum changes the last bits; a changed last bit changes a roll.
2. **`-Ofast` is forbidden** — it is `-O3 -ffast-math` in one flag.
3. **`-ffp-contract=off`** is set for all our targets. Fused multiply-add
   computes `a*b+c` with one rounding instead of two, so an FMA-capable host and
   a non-FMA host disagree. Clang/GCC default to `fast` contraction at `-O2` on
   some targets, so this has to be explicit.
4. **`/fp:precise`** on MSVC (the default, but stated so nobody "optimises" it
   away with `/fp:fast`).
5. **No `-march=native`, no `-mtune=native`.** The build must not specialise
   for the machine that happens to be compiling it.

## What the build does about it

* `cmake/spd_options.cmake` scans `CMAKE_CXX_FLAGS`, `CMAKE_CXX_FLAGS_DEBUG`,
  `CMAKE_CXX_FLAGS_RELEASE` and `CMAKE_C_FLAGS` at configure time and calls
  `message(FATAL_ERROR)` if any non-deterministic flag appears. A toolchain file
  or a stray command-line `-D` therefore cannot get past configure.
* `spd_common_target()` adds `-fno-fast-math -ffp-contract=off` to *every*
  target we build, so the property is per-target and survives someone compiling
  a single object by hand out of the build tree.
* `.github/workflows/pc.yml` has a `reject -ffast-math` job that greps the whole
  repository for the forbidden flags. This catches the case where someone puts
  the flag in a workflow file rather than in CMake.

## Things that are deliberately *not* constrained

* **Denormals are not flushed.** `-fdenormal-fp-math` stays at the default; the
  smoke test asserts that `1.4e-45f > 0` to catch a build that started flushing.
* **`long double` is not used anywhere.** Width varies (80-bit x87, 64-bit, or
  128-bit) and that alone breaks portability. Use `float` or `double`.
* **The RNG is integer-based** (`java.util.Random`: a 48-bit LCG), so gameplay
  randomness has no floating-point dependency at all. Float determinism matters
  for the arithmetic *downstream* of a roll, not for the roll itself. The
  *order* of the rolls is a separate contract - see "RNG draw order" below.
* **`sqrtf`, `sinf`, `cosf`** differ between libms. Where a result must be
  bit-identical across hosts, it has to come from a table or from our own
  implementation in `src/compat/`, not from the platform libm. This is a known
  open risk, tracked in the compat layer's notes.

## RNG draw order

### The contract

The RNG is one shared 48-bit LCG (`compat::JavaRandom`), so the *order* and the
*number* of draws are game state. Every full-expression in the port must consume
draws in the order the Java oracle evaluates them: left to right for operands,
for function arguments, and for the two sides of an assignment. A fix changes
code shape only - the draw count and the resulting sequence stay identical.

Java guarantees left-to-right evaluation; C++ leaves the order of most
operators' operands and of function arguments unspecified. (C++17 does sequence
`=` right-then-left and `<<`/`>>` left-then-right, which is why an assignment
with draws on both sides is a hazard while a stream chain is not.) A single
expression with two draws is therefore a portability bug, not a style question:

```cpp
// Java draws Int(a) then Int(b); gcc and clang may disagree.
int x = Random::Int(a, b) + Random::Int(c, d) * w;

// The fix: one named local per draw, in Java's order. Draw count unchanged.
const int roll1 = Random::Int(a, b);
const int roll2 = Random::Int(c, d);
int x = roll1 + roll2 * w;
```

Apply the same rule to sibling call arguments
(`f(Random::Float(), Random::Float())`), to
`X[Random::Int(n)] = Random::Int(m)` (C++17 sequences the right operand first;
Java does the left first), and inside `Random`'s own implementation:
`NormalFloat` and `NormalIntRange` each draw twice, and `InvNormalIntRange`
draws twice into locals before choosing.

### Shapes that are hazards

* two draws as operands of one arithmetic/comparison operator,
* two draws as sibling arguments of one call or constructor,
* draws on both sides of `=`, or in the subscript and the value,
* a draw in a default argument combined with another draw,
* any of the above split across lines - a full-expression does not end at a
  newline.

### Shapes that are already ordered - do not "fix"

* `&&` and `||` short-circuit left to right in both languages.
* Ternary `?:`: the condition runs first, then exactly one branch.
* Braced initializer lists (`{a, b}`) are left to right in both.
* A draw nested as another draw's argument (`Random::Int(Random::Int(5))`):
  the inner call completes first in both.
* Separate statements - including the `;`-separated parts of a `for` header and
  an `if` header versus its body.

### The checker

`tools/check_rng_order.py [targets...]` scans `src/` by default; pass files or
directories to narrow it. Exit codes: `0` clean, `1` findings, `2` bad target.
Each finding names the file, the line and the two draw methods.

A line carrying `// rng-order: ok` suppresses a finding whose draws span that
line. Use it only with a one-line justification on the same line; reviewers
reject unexplained suppressions.

`tools/test_check_rng_order.py` is the executable spec: every hazard shape
above is a BUG fixture and every ordered shape a clean fixture. Add a case
before changing the checker.

### Known limits (read before trusting a green run)

* Syntactic only. A helper that draws internally counts as one call site; its
  body is checked where it is written. `ColorMath::random` is such a helper.
* Draws hidden behind macros are invisible; the `#define` body is what gets
  scanned.
* Raw string literals and preprocessor conditionals are not modelled: a
  `#if 0` branch is still scanned, and a raw string containing `)"` can hide
  the code after it.
* `src/` only today; `tests/` is not scanned.
* Conservative false positives: the comma operator inside parentheses, a
  `<<`/`>>` chain (C++17 orders it), and dead `#if 0` code can be reported.
* No cross-statement ordering. Static initializers in different TUs, and the
  declaration order of member initializers, are outside this checker.

### Enforcement status

The checker is **not yet wired into `tools/verify_all.py` or the CI
workflows**, so it does not run automatically. Until it is, run it manually
before sending a wave. (Tracked as the `rng_enforce` task.)

### Running it

```bash
python tools/check_rng_order.py
python tools/test_check_rng_order.py
```

The full scan is I/O- and interpreter-bound: on a loaded machine a run can look
hung while Python is still starting - that is startup, not a checker loop.

## Verifying

```bash
cmake --preset ci-linux-noexcept
cmake --build --preset ci-linux-noexcept --target spd_tests
ctest --preset ci-linux-noexcept
```

The `smoke` test checks the IEEE behaviour the rest of the port assumes:
`float`→`double` promotion, subnormal survival, and that C++17 `constexpr`
float arithmetic is compile-time exact.
