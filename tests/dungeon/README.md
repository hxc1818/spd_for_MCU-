# Level / Dungeon test suite

| file | what it covers |
|---|---|
| `test_level.cpp` | `Level` headless core: `setSize`, `buildFlagMaps`, `cleanWalls`, `set`/`updateCellFlags`, transitions, `findMob`, random cells, `create`, geometry, message keys |
| `test_level_bundle.cpp` | `Level` save format against the Java golden `level_bundle_golden.json`, plus a non-empty `transitions` round-trip |
| `test_dungeon.cpp` | `Dungeon` seeds, limited-drop helpers, the depth/branch class table, `LimitedDrops` |
| `test_dungeon_fatal.cpp` | subprocess test: every loud stub actually aborts |
| `TestLevel.h` | the smallest concrete `Level`, shared by the files above |

## Goldens

Both are produced by Java programs in `java/`, executed against the
**unmodified** reference classes from the read-only
`shattered-pixel-dungeon` checkout, and committed:

* `dungeon_golden.txt` -- `GenDungeonVectors.java` copies the `Dungeon`
  methods verbatim and drives the real `com.watabou.utils.Random`.
* `level_bundle_golden.json` -- `GenLevelBundle.java` mirrors
  `Level.storeInBundle()` and serialises through the real
  `com.watabou.utils.Bundle` + org.json.

Regeneration is manual (it needs a JDK and, for the bundle golden, the pinned
org.json 20170516 sources). From the repo root:

```sh
JAVA_TREE=../shattered-pixel-dungeon
ORGJSON=/tmp/orgjson     # unzipped json-20170516-sources.jar

# dungeon vectors
javac -encoding UTF-8 -d build/dungeon-java \
  tests/dungeon/java/GenDungeonVectors.java \
  tests/bundle/java/com/watabou/noosa/Game.java \
  "$JAVA_TREE/SPD-classes/src/main/java/com/watabou/utils/Random.java"
java -cp build/dungeon-java GenDungeonVectors > tests/dungeon/dungeon_golden.txt

# level bundle
javac -encoding UTF-8 -d build/dungeon-java \
  tests/dungeon/java/GenLevelBundle.java \
  tests/bundle/java/com/watabou/noosa/Game.java \
  tests/bundle/java/com/watabou/utils/Reflection.java \
  "$JAVA_TREE/SPD-classes/src/main/java/com/watabou/utils/Bundle.java" \
  "$JAVA_TREE/SPD-classes/src/main/java/com/watabou/utils/Bundlable.java" \
  "$ORGJSON/org/json/"*.java
java -cp build/dungeon-java GenLevelBundle
```

Both programs self-check through the real Java reader before writing. The
Java-written JSON member order is org.json's HashMap order and is not stable;
the C++ tests compare by key, never by member order.
