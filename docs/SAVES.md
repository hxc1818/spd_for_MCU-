# The save format

A Shattered Pixel Dungeon save is one JSON object, gzip-compressed, written
by `com.watabou.utils.Bundle` (Java) or `spd::Bundle` (C++ port). It is the
correctness oracle for this port: the simulation above it is deterministic,
so "the same game state loads identically in both implementations" is the
property everything else depends on.

This document is the contract, the measured differences between the two
implementations, and where each difference is pinned by a test.

## The contract is semantic, not byte-exact

The original game's own saves are **not byte-stable across its platforms**:
org.json 20170516 (the version the game pins) serialises a `java.util.HashMap`,
so member order follows hash iteration, and `Double.toString` differs between
desktop JDKs, Android ART and RoboVM. Chasing byte equality would mean
reproducing one JVM's hash layout -- and would still be wrong on the next one.

So the contract is:

* **on the wire**: both sides emit valid, mutually parseable JSON inside a
  valid RFC 1952 gzip member;
* **after a load**: every value -- integers, longs, float bit patterns,
  strings, enums, Bundlables, collections, classes -- is identical.

Nothing may depend on member order, byte-level float spelling, or the deflate
byte stream. The two proofs, both machine-checked:

| direction | how | when |
|---|---|---|
| Java writes, C++ loads | `tests/bundle/golden/golden.bundle` + `golden_plain.json`, written by the real Java `Bundle`, asserted value-by-value by `tests/bundle/test_bundle_golden.cpp` | every ctest run (`bundle.golden`) |
| C++ writes, Java loads | `test_bundle_golden --emit <file>`, then `com.goldenbundle.VerifyJavaBundle` (the real Java `Bundle`) | manual; needs a JDK (see `tests/bundle/java/README.md`) |

The golden fixture covers every load-bearing edge: `Long.MIN_VALUE`, 2^40,
`0.1f` / `-0.0f` / `1/3f` / the smallest subnormal, a string with
`☃ </b> & "q" \s /x` in it, enum restore, reflection by name, a collection
with a skipped null, `java.lang.String` in a class array (a name the registry
does not know), and a nested bundle.

## The gzip container

Measured, both sides, same 10-byte header:

```
Java 21 GZIPOutputStream: 1f 8b 08 00 00 00 00 00 00 ff
spd::gzip::compress:      1f 8b 08 00 00 00 00 00 00 ff
                          magic def FLG MTIME---- XFL OS
```

`FLG=0` (no name/comment fields), `MTIME=0` (not reproducible, so not
written), `XFL=0`, `OS=0xff` ("unknown"). Note that older JDKs wrote `OS=0`;
either is a valid member, and our reader does not look at the byte.

What deliberately differs inside the member:

* **the deflate byte stream.** Java's `Deflater` and our zlib do not choose
  the same match encodings (the fixture: Java 451 bytes, C++ 445 bytes for
  the same data). Matching a specific compressor's output is neither
  portable nor useful, and the trailer (`CRC32` + `ISIZE`, both standard and
  validated by both readers) is what actually guards integrity.
* **the write buffer.** Java wraps the stream in 4096-byte chunks; the chunk
  boundaries of a `GZIPOutputStream(stream, 4096)` end up in the byte stream,
  not the container. Irrelevant to us.

Both directions have loaded each other's member: see the two proofs above.

## Numbers on the wire

Java writes floats as `Double.toString((double) f)` run through org.json's
`numberToString` (which strips trailing `0` and a trailing `.`); we write the
shortest `%g` spelling that `strtod` round-trips to the exact same double
(`json.cpp`, `formatDouble`). Measured on the fixture, the spellings agree
more than the theory requires:

| value | Java 21 writes | C++ writes |
|---|---|---|
| `0.1f` | `0.10000000149011612` | `0.10000000149011612` |
| `1/3f` | `0.3333333432674408` | `0.3333333432674408` |
| `0.5f` | `0.5` | `0.5` |
| `-0.0f` | `-0` | `-0` |
| `1.4e-45f` | `1.401298464324817E-45` | `1.401298464324817e-45` |

The only observed spelling difference is the exponent case (`E` vs `e`) --
and every JSON parser, including org.json's, accepts either. Integers are
plain `%lld` on both sides; `Long.MIN_VALUE` is the exact lexeme
`-9223372036854775808` on both sides, and both readers accept it exactly
(org.json via `new Long(string)`; our parser via `strtoll`, `json.cpp:517`).

Non-finite floats never reach the wire: org.json's `testValidity` refuses
NaN/Inf, so the Java `put` throws and is swallowed by `Bundle.put`'s catch;
the port logs and keeps the previous value of the key instead
(`Bundle.cpp`, `putFloat`). Pinned in `tests/bundle/test_bundle.cpp`.

### Negative zero parity

Java writes `-0.0f` as the integer-looking lexeme `"-0"` (measured, both
writers agree). org.json **reads** that exact lexeme back as a `Double`,
because `stringToValue` special-cases it (`org.json` 20170516,
`JSONObject.java`, `... || "-0".equals(string)` -> `Double.valueOf`), so the
sign bit survives in Java.

`json.cpp` mirrors the special case before its integer path: the exact lexeme
`"-0"` becomes `makeDouble(-0.0)`, while `"-00"` and other integer spellings
keep their ordinary integer meaning. Therefore:

* **Java -> C++**: `-0.0f` keeps bits `0x80000000`.
* **C++ -> Java**: Java reads our `"-0"` through the same special case, and
  `VerifyJavaBundle` asserts bits `0x80000000`.

Pinned in `tests/bundle/test_bundle_golden.cpp` (`floatnegz`, `floatArr[1]`)
in both directions.

## String escaping

Neither writer reproduces the other's escapes, and neither needs to. All
differences are parse-equivalent (measured on the fixture's
`snowman ☃ </b> & "q" \s /x` and `a</b>`):

| what | org.json 20170516 | spd::json writer |
|---|---|---|
| controls (`U+0000..U+001F`) | escaped | escaped |
| `"` and `\` | escaped | escaped |
| `U+0080..U+00A0`, `U+2000..U+2100` | escaped as `\uXXXX` | raw |
| the HTML trio `<`, `>`, `&` | **raw** | escaped as `\u003c` etc. |
| `/` | escaped **only** right after `<` (`<\/b>`) | raw |
| `U+2603` and all other non-escaped BMP+ | raw UTF-8 | raw UTF-8 |
| DEL (`U+007F`) | raw | raw |

Both readers accept everything in the other's column (`\/` is handled at
`json.cpp:457`; `\uXXXX` at `json.cpp:463`). Which writer "should" be
changed to match which is a style question with no correctness content, so it
stays as measured.

## Member order

Java blobs carry **HashMap iteration order**: the golden blob's `item`
object reads `{"count":7,"__className":"...","label":"hero","ratio":0.5}`,
and the order can differ between JDK builds.

The port's DOM is insertion-ordered (`json.h`, `spd_core` decision), so a
C++-authored blob reads `{"__className":"...","count":7,"ratio":0.5,...}`:
`__className` first, because `putBundlable`/`putCollection` write it before
`storeInBundle` runs. That ordering is a **writer** property only; readers on
both sides fetch by key, and so must every port of a `restoreFromBundle`.
Consequences:

* No test may assert member order inside a Java-written blob
  (`test_bundle_golden.cpp` asserts values by key; only the member *count*
  is pinned).
* Never diff two saves byte-wise to compare them; compare semantically (the
  planned canonicalising-diff tool exists for this -- see `Bundle.h`,
  `jsonValue()`).

## The reader is a deliberate superset

The frozen `json.cpp` parser accepts everything org.json accepts, plus the
forms a hand-edited save might have:

* trailing commas in arrays and objects (`json.cpp:543`, `json.cpp:577`);
  org.json rejects them -- pinned as an accepted-superset divergence in
  `tests/bundle/test_bundle.cpp`;
* `\/` escape (`json.cpp:457`), which org.json *writes* (see above);
* `//` and `/* */` comments (`json.cpp:385-392`);
* unquoted object keys (`json.cpp:561`);
* a UTF-8 BOM before the first token (`json.cpp:621`).

Our writer emits none of these extensions, so the C++ -> Java direction is
always stock-strict JSON. The superset is read-only tolerance.

## Bundle: what differs from Java

Everything below is deliberate, tested, and of the form "the Java returned
null / threw / silently continued, and we do the loud thing instead" --
never a silent change of meaning.

| Java behaviour | port behaviour | where pinned |
|---|---|---|
| `get`/`getCollection` on a member with a missing or unknown `__className`: `Game.reportException`, member silently missing | fatal, naming the class: a save that loads with objects absent is the undiagnosable failure mode | `tests/bundle/test_bundle_fatal.cpp` |
| a registered-but-unported class in a save: `newInstance` returns null, object missing | the generated stub factory aborts naming the class | `tests/bundle/test_bundle_fatal.cpp` |
| `toString`/`getKeys`/`remove`/`write` on an is-null bundle: NPE | fatal (same crash, earlier and with a message) | `tests/bundle/test_bundle_fatal.cpp` |
| `read` on malformed input: a null bundle | `read` returns `false` and reports | `tests/bundle/test_bundle.cpp` |
| wrong-type reads throw inside opt* wrappers and coerce | same coercions (numeric strings, `"true"`/`"false"` case-insensitive, `optString` coercing any value via `toString`) | `tests/bundle/test_bundle.cpp` |
| `getCollection`: an element that fails to restore is caught by the **outer** try, so the prefix is kept and the **rest is abandoned** (`Bundle.java:296-304`) | the bad element is skipped and the rest of the collection is still restored | `tests/bundle/test_bundle.cpp` |
| `getKeys`: HashMap order | insertion order (see above) | `tests/bundle/test_bundle.cpp` |
| `putBundle` shares the `JSONObject` reference | deep copy -- `json::Value` owns its children and is non-copyable, so aliasing is impossible | `tests/bundle/test_bundle.cpp` |

The class-spelling asymmetry is Java's own and is preserved exactly:
`put(key, Class)` writes `"class fully.qualified.Name"` (org.json quotes
`Class.toString()`), while `put(key, Class[])` writes bare names
(`array[i].getName()`) -- and `getClass`/`getClassArray` rely on both.

## The class registry

Java restores a `Bundlable` by `Reflection.forName(className).newInstance()`.
The port compiles with `-fno-rtti` and has no runtime class loading, so a
generated table stands in: `src/compat/bundle_class_registry.generated.cpp`,
produced by `tools/gen_class_registry.py` from the read-only Java tree
(1106 restorable classes at the time of writing, plus the game's own
`SkeletonKey -> WornKey` alias). The output is committed; `--check` (wired
into CI's verify pass) fails if it is stale relative to the Java sources.

* Hand-written ports register with `SPD_REGISTER_CLASS(javaName, T)` at static
  init, next to the class; the table uses the same mechanism.
* Hand-registration TUs are kept in the link too. `SPD_REGISTER_CLASS` also
  instantiates a weak `spd::ClassAnchor<key>::value` per source file (`key` is
  FNV-1a-64 of the file's path below `src/`, `spd::anchorHash()` in
  `src/compat/Bundle.h`), and `tools/gen_class_registry.py` emits an
  `extern template` declaration plus an address-taken reference for every
  hand-registered name. The reference stays undefined in the generated TU, so
  the linker must pull the registration member (and its initialiser) out of
  the archive. Without it a class can be registered in the source yet missing
  from a loaded binary -- `docs/HANDOVER.md` known risk 1.
* Residual risk of the weak anchor: it is not an extraction root on every
  toolchain - GNU ld does not pull an archive member for a weak undefined
  reference, and clang discards the generated internal-linkage `kAnchor_*`
  variables as unused - so families the game instantiates by name from random
  tables keep explicit strong anchors: `Weapon.Enchantment` (enchantments and
  curses) and `Armor.Glyph` (glyphs and curses), one never-invoked factory per
  concrete class in `tests/levels/test_wave56_level_tails.cpp`, and (Wave 68)
  the armor family is anchored again in the four tests that random-generate
  it (`tests/levels/test_wave24_traps.cpp`, `tests/mobs/test_brute.cpp`,
  `tests/misc/test_wave67_refusals.cpp`,
  `tests/items/test_wave68_armor_random.cpp`). A new class in those families
  must be added there as well as to the Java-derived tables.
* A class that exists in the Java tree but has no C++ port yet gets a **stub
  factory that aborts naming the class** -- see the table above for why.
* Unknown names in `getClass`/`getClassArray` are null, never fatal (Java's
  `Reflection.forName` also reports and returns null); the fatal policy is
  only for `__className` on the `get`/`getCollection` restore path.
* The generated TU lives in the `spd_core` static library; nothing references
  it directly, so `registeredClassCount()` references an anchor symbol in it
  (`bundleRegistryLinkAnchor()`) to defeat the linker's dead archive-member
  pruning. `tests/bundle/test_bundle.cpp` fails if the anchor stops working.

## Verifying

Automatic (every ctest run):

```
cmake --build build/windows-ninja --target spd_tests
ctest --test-dir build/windows-ninja -R bundle
```

`bundle.bundle` (semantics), `bundle.bundle_fatal` (the abort paths,
subprocess per case), `bundle.golden` (the Java blobs above).

Manual, when the fixture deliberately changes or the save layer changes
(see `tests/bundle/java/README.md` for prerequisites and exact commands):

```
# regenerate the goldens (self-verifies through the real Java Bundle first)
java -Dfile.encoding=UTF-8 -cp build/golden-classes com.goldenbundle.GenJavaBundle

# close the C++ -> Java direction
build/windows-ninja/bin/tests/spd_test_bundle_test_bundle_golden.exe --emit <file>
java -Dfile.encoding=UTF-8 -cp build/golden-classes \
    com.goldenbundle.VerifyJavaBundle <file>
```

`OK` from `VerifyJavaBundle` and a green `bundle.golden` together mean: the
two implementations agree on every value a save can carry, in both
directions, measured against bytes the reference implementation produced.
