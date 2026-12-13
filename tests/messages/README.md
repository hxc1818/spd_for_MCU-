# Messages text layer

The text layer is `Messages` (`src/game/com/shatteredpixel/shatteredpixeldungeon/messages/`):
every user-visible string is looked up by key in the nine message bundles,
in `Assets.Messages` order, first bundle containing the key wins. This
directory holds its tests and the Java golden harness.

## Where the text comes from

`tools/bake_messages.py` reads the read-only Java reference tree
(`../shattered-pixel-dungeon` by default, or `--src` / `$SPD_SRC`) and writes
the committed `messages_data.generated.cpp`:

* Each bundle is `core/src/main/assets/messages/<b>/<b>.properties`, with
  `_<code>` language files overlaid **on top of the English root** (libGDX
  `I18NBundle` merge order: language first, root underneath).
* English is requested as `Locale.ROOT`, so it reads the root file only.
* Indonesian mirrors the Java hack: `createBundle("<bundle>_in", "in")` makes
  the `_in` file the root, with **no** English base underneath.
* Lookups scan the nine merged bundles in `prop_files` order.

The `.properties` parser is a port of libGDX's `PropertiesUtils` state
machine (escapes, continuations, duplicate-key last-wins) over UTF-16 code
units; the module docstring in `bake_messages.py` documents the two quirks it
keeps and the simplifications. Only English is baked by default (the file is
~770 KB of source); `--lang en,ru,...` bakes more, and any unbaked language
falls back to the English tables at runtime.

Regenerate / verify:

```sh
python tools/bake_messages.py --src ../shattered-pixel-dungeon
python tools/bake_messages.py --src ../shattered-pixel-dungeon --check
python tools/test_bake_messages.py
```

## Tests

* `test_messages.cpp` -- replays `golden_messages.txt` (written by real Java:
  `String.format(Locale.ENGLISH)`, `DecimalFormat`, `Double/Float/Integer/Long
  .toString`, the real `Languages` enum, and all 4996 English bundle entries)
  through the port, and pins the generated table invariants (strict key sort,
  contiguous blob, English first) plus port-only behaviour (`%u`/`%i`, the
  non-baked-language fallback, key normalization).
* `test_messages_fatal.cpp` -- the format/pattern errors real Java rejects (and
  the three DecimalFormat patterns the port deliberately refuses) abort the
  child process. It re-executes itself per case because `throwJavaException`
  is fatal under `-fno-exceptions`.
* `java/` -- the manual generator for the golden file, see `java/README.md`.

`langinfo` lines are only scanned for the per-language decimal separator, and
`langmatch`/`langlocale` are skipped: the `Languages` enum is not part of the
text layer (the runtime seam is `Messages::setLanguageFn`, default English).

## Fidelity limits (documented, deliberate)

* Case mapping (`capitalize`/`titleCase`/`upperCase`/`lowerCase`) is ASCII-only,
  matching `java_string.h`'s policy; Java maps the full Unicode range per
  locale.
* `spd::String` indexes by code point, not UTF-16 unit (`%s` precision, the
  miss-marker length check), see `java_string.h`.
* A malformed format string, missing argument or argument/conversion mismatch
  is **fatal**: Java's `Messages.format` catches `IllegalFormatException`,
  logs and returns the raw format; the port has no exceptions and treats an
  uncaught Java exception as fatal (`compat.h` policy).
* `Messages::decimalFormat` uses the English `.` unless the caller passes a
  separator; per-language symbols belong to the (unported) `Languages` layer.
* `titleCase`'s two fixed regexes (`(?<=\p{Zs})`, `:|[0-9]`) are spelled out by
  hand instead of pulling a regex engine into the text layer.
