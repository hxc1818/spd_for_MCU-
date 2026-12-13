# Save-layer Java golden harness

`tests/bundle/golden/` holds blobs written by the **real, unmodified Java
game code** (`com.watabou.utils.Bundle` from the read-only reference tree,
pinned `org.json:json:20170516`, `java.util.zip` gzip). The C++ test
`test_bundle_golden.cpp` loads them with `spd::Bundle::read()` and asserts
every value: that is the Java -> C++ half of the save-format contract, and it
runs automatically under ctest.

This directory is the machinery that PRODUCES those blobs. It is manual, like
`tests/random`'s `GenJavaSamples.java`: it needs a JDK and the org.json
sources jar, which CI does not assume. Regeneration is rare -- only when the
save fixture deliberately changes.

## What is committed here

| file | role |
|---|---|
| `com/watabou/noosa/Game.java` | stub of the one `Bundle.java` dependency (`Game.reportException`) that lives in the noosa/libGDX layer and cannot compile outside the game project |
| `com/watabou/utils/Reflection.java` | stub of the libGDX-backed `Reflection`, using plain `java.lang.reflect` (same observable behaviour for the four members `Bundle.java` calls) |
| `com/goldenbundle/GenJavaBundle.java` | builds the fixture bundle, writes `golden.bundle` (gzip) + `golden_plain.json`, self-verifies both through the real `Bundle.read()` first, emits `manifest.txt` |
| `com/goldenbundle/VerifyJavaBundle.java` | the reverse direction: loads a blob written by the C++ side (`test_bundle_golden --emit`) in the real `Bundle` and asserts every value |

The real `Bundle.java` / `Bundlable.java` are NOT copied here; the commands
below compile them straight from the read-only reference checkout.

## Regenerating the goldens

Prerequisite: a JDK (`javac` on PATH) and the org.json sources jar, extracted
once to a scratch directory (never committed):

```sh
# any scratch dir; keep it out of the repo
curl -O https://repo1.maven.org/maven2/org/json/json/20170516/json-20170516-sources.jar
unzip json-20170516-sources.jar -d /tmp/orgjson
```

Then, from the repo root (`JAVA_TREE` = the shattered-pixel-dungeon
checkout; in the canonical layout it is the sibling
`../shattered-pixel-dungeon`):

```sh
JAVA_TREE=../shattered-pixel-dungeon
ORGJSON=/tmp/orgjson

javac -encoding UTF-8 -d build/golden-classes \
  tests/bundle/java/com/watabou/noosa/Game.java \
  tests/bundle/java/com/watabou/utils/Reflection.java \
  tests/bundle/java/com/goldenbundle/GenJavaBundle.java \
  tests/bundle/java/com/goldenbundle/VerifyJavaBundle.java \
  "$JAVA_TREE/SPD-classes/src/main/java/com/watabou/utils/Bundle.java" \
  "$JAVA_TREE/SPD-classes/src/main/java/com/watabou/utils/Bundlable.java" \
  "$ORGJSON/org/json/JSONObject.java" \
  "$ORGJSON/org/json/JSONArray.java" \
  "$ORGJSON/org/json/JSONException.java" \
  "$ORGJSON/org/json/JSONTokener.java" \
  "$ORGJSON/org/json/JSONPointer.java" \
  "$ORGJSON/org/json/JSONPointerException.java" \
  "$ORGJSON/org/json/JSONString.java"

# run from the repo root: the default output dir is relative to it
java -Dfile.encoding=UTF-8 -cp build/golden-classes \
  com.goldenbundle.GenJavaBundle
```

`-Dfile.encoding=UTF-8` pins the charset `Bundle.write` uses for its
`OutputStreamWriter` (JDK 18+ defaults to UTF-8 anyway). It matters for real:
the fixture's U+2603 snowman is written as RAW UTF-8 bytes (org.json escapes
only controls, U+0080..U+00A0 and U+2000..U+2100), so `golden_plain.json` is
not pure ASCII.

`GenJavaBundle` refuses to write anything unless both blobs round-trip
through the real `Bundle.read()` with every fixture value asserted. If it
prints `verified:`, the new blobs are good; commit
`tests/bundle/golden/golden.bundle`, `golden_plain.json` and `manifest.txt`,
and update the hardcoded expectations in `tests/bundle/test_bundle_golden.cpp`
(the C++ test prints a diff-friendly message for each mismatch).

Byte-for-byte regeneration across JDK builds is NOT guaranteed and does not
need to be: org.json emits `HashMap` iteration order, which may shuffle
between JVM versions. The C++ side reads by key and never depends on member
order; see `docs/SAVES.md`.

## Verifying a C++-written blob in Java (manual, both directions closed)

```sh
# 1. the C++ test re-serialises the same fixture with OUR writer/gzip:
build/windows-ninja/bin/tests/spd_test_bundle_test_bundle_golden.exe \
  --emit /tmp/cpp_written.bundle

# 2. the real Java Bundle must load it and agree on every value:
java -Dfile.encoding=UTF-8 -cp build/golden-classes \
  com.goldenbundle.VerifyJavaBundle /tmp/cpp_written.bundle
```

`OK:` means a save written by the port loads in the reference implementation
with identical meaning.
