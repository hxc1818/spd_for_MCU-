# Messages text layer -- Java golden harness

`tests/messages/golden_messages.txt` holds expectations written by the
**real, unmodified Java behaviour**: `java.util.Properties` bundle loading,
`String.format(Locale.ENGLISH, ...)`, `java.text.DecimalFormat` through the
exact `DecimalFormatSymbols` path `Messages.java` uses, `Double` /
`Float.toString`, and the real `Languages` enum compiled straight from the
read-only reference tree. The C++ test `test_messages.cpp` replays the golden lines through the port's
`Messages` / `formatArgs` / `decimalFormat` and asserts byte-for-byte
equality (the `Languages` metadata lines are scanned only for the decimal
separator, since the enum is not part of the text layer): that is the Java ->
C++ half of the text contract, and it runs automatically under ctest
(`messages`).

This directory is the machinery that PRODUCES the file. It is manual, like
`tests/bundle/java`'s `GenJavaBundle.java`: it needs a JDK and the
shattered-pixel-dungeon checkout, which CI does not assume. Regeneration is
rare -- only when the message data or a formatting rule deliberately
changes.

## What is committed here

| file | role |
|---|---|
| `com/goldenmessages/GenMessagesGolden.java` | loads the 9 English bundles, replays `Messages.java`'s get/format/titleCase logic over them plus a formatting/DecimalFormat/toString battery, writes `../golden_messages.txt`, self-checks the libGDX miss-marker equivalence on every value |
| `com/shatteredpixel/.../items/Item.java` (+ `KindofMisc`, `rings/Ring`, `rings/RingOfForce`) | stubs of the real classes; only `Class.getName()` matters (it feeds the message key), so the bodies are empty and the harness needs no libGDX |
| `com/shatteredpixel/.../scenes/InterlevelScene.java` | stub with a nested `Mode` class, pinning the inner-class key spelling (`scenes.interlevelscene$mode.*`) |

The real `Languages.java` is NOT copied here; the commands below compile it
straight from the read-only reference checkout (it only imports
`java.util.Locale`, so it builds outside the game project).

## Why `java.util.Properties` equals libGDX's I18NBundle on this data

`Messages.java` loads through libGDX `I18NBundle`, whose differences from
`java.util.Properties` are (a) the miss marker `???key???` instead of `null`
and (b) a couple of escape-sequence quirks. (a) is safe because
`Messages.getFromBundle` detects the marker by *shape* (length == key+6 AND
contains the key) -- so the two agree unless a real value has exactly the
marker's shape, and the harness **refuses to write the golden file** if any
of the 4996 English values does. (b) is safe because the bundles contain
none of the escapes the two parsers treat differently;
`tools/test_bake_messages.py` pins that on synthetic fixtures and
`tools/bake_messages.py --check` pins it on the real tree every run.

## Regenerating the golden file

Prerequisite: a JDK 21 (`javac` on PATH or full path below). From the repo
root (`JAVA_TREE` = the shattered-pixel-dungeon checkout; in the canonical
layout it is the sibling `../shattered-pixel-dungeon`):

```sh
JAVA_TREE=../shattered-pixel-dungeon

javac -encoding UTF-8 -d build/messages-golden-classes \
  tests/messages/java/com/goldenmessages/GenMessagesGolden.java \
  tests/messages/java/com/shatteredpixel/shatteredpixeldungeon/items/Item.java \
  tests/messages/java/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.java \
  tests/messages/java/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.java \
  tests/messages/java/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfForce.java \
  tests/messages/java/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.java \
  "$JAVA_TREE/core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/messages/Languages.java"

java -Dfile.encoding=UTF-8 -cp build/messages-golden-classes \
  com.goldenmessages.GenMessagesGolden "$JAVA_TREE" tests/messages/golden_messages.txt
```

The run also prints the settlement report to stdout: which flag/verb
combinations real Java rejects (the port's fatal test mirrors that list),
the per-language decimal separators, and one separator line per language.
If it prints `wrote ...` and `verified:`, commit
`tests/messages/golden_messages.txt` and update any pinned cases in
`tests/messages/test_messages.cpp`.

## What the golden file deliberately does NOT pin

* **DecimalFormat NaN outside English.** Java's `DecimalFormatSymbols`
  localizes the NaN text per locale (Russian writes "не\u00A0число"); the
  port prints the English symbols ("NaN", "∞") for every language. The
  `decfmt` battery therefore pins NaN/Infinity for English only. Every
  game call site formats finite values (turns, damage, favor), so this is
  documented, not observable.
* **Non-ASCII case mapping.** The port's `String` upper/lower-cases ASCII
  only (`compat/java_string.h`, a documented deviation for a port that must
  run in 520 KB of RAM); Java's `toUpperCase(Locale)` maps Cyrillic, Greek,
  etc. The `cap`/`tcase`/`upper`/`lower` batteries are therefore ASCII-only.
  The Zs-splitting in `titleCase` IS pinned beyond ASCII (NBSP U+00A0 and
  ideographic space U+3000 inputs), because that needs no case mapping.
* **`%u` and `%i`.** C-isms the port supports for ported call sites; real
  Java throws `UnknownFormatConversionException`. They cannot have
  Java-written goldens and are pinned by hand in `test_messages.cpp`.
* **`%b` of a null reference.** Java prints "false" for a null reference
  under `%b`; the port has no null-argument kind (a null `const char*` is
  the STRING "null", which `%b` prints as "true"). The harness omits that
  one case on purpose. `%s` of null IS pinned (`n:` descriptor): the port's
  STRING "null" prints "null", same as Java's null reference.
* **Widths of non-ASCII strings.** Java pads `%10s` by UTF-16 code units,
  the port by code points; identical for ASCII, so the battery stays ASCII
  there too.
* **Non-baked languages.** The committed data file bakes English only, so
  the golden `get` lines are English. A `--lang en,ru,...` bake produces the
  other tables on demand; the C++ fallback (non-baked language -> English
  tables) is pinned in the test by hand, not against Java text.
