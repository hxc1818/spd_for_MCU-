# Level painters

Hand-port of `levels/painters/*.java` (docs/PORTING.md: core systems are always
hand-ported). `Painter` (the static tile helpers) was already in the room
pilot; this batch adds `RegularPainter` and the six region painters.

## Ported

| Java | C++ | Notes |
|---|---|---|
| `levels/painters/RegularPainter.java` | `src/game/.../levels/painters/RegularPainter.{h,cpp}` | room shifting/sizing, door placement, merge seams, hidden-door graph logic, water/grass patches, trap painting, the pushed decoration generator |
| `levels/painters/SewerPainter.java` | `.../painters/SewerPainter.{h,cpp}` | full |
| `levels/painters/PrisonPainter.java` | `.../painters/PrisonPainter.{h,cpp}` | full; `instanceof SpecialRoom/FissureRoom/ChasmBridgeRoom` via the `isInstanceOf` chain |
| `levels/painters/CavesPainter.java` | `.../painters/CavesPainter.{h,cpp}` | full; `generateGold()` is virtual for the Mining override |
| `levels/painters/CityPainter.java` | `.../painters/CityPainter.{h,cpp}` | full; `Random.Int(21 - depth)` keeps Java's negative-bound behaviour |
| `levels/painters/HallsPainter.java` | `.../painters/HallsPainter.{h,cpp}` | full |
| `levels/painters/MiningLevelPainter.java` | `.../painters/MiningLevelPainter.{h,cpp}` | full geometry/gold placement, including DarkGold counting from heap items |
| `levels/Patch.java` | `src/game/.../levels/Patch.{h,cpp}` | full; needed by water/grass painting |
| `tiles/DungeonTileSheet.java` | `src/game/.../tiles/DungeonTileSheet.{h,cpp}` | level-generation subset only: `floorTile`, `wallStitcheable` |

## Loud stubs (never silent)

* `RegularPainter::paintTraps()` is ported and places real traps. It aborts
  loudly only when the level's `trapClasses()`/`trapChances()` are empty:
  `CityLevel`, `PrisonLevel`, `CavesLevel` and `HallsLevel` still return `{}`
  because their trap tables were never wired in (their own files). Java always
  has a table there. No golden sets traps.
* `MiningLevelPainter::generateGold()` walks heap items and counts `DarkGold`
  (ported). A null heap entry is Java's NPE and aborts loudly.

## Seams (function pointers, like `Level::CharLargeCheck`)

* `RegularPainter::setIntroProvider()` /
  `setGuideSearchingFoundProvider()` stand in for `SPDSettings.intro()` and
  `Document.ADVENTURERS_GUIDE.isPageFound(GUIDE_SEARCHING)`, which only hide
  entrance doors on floors 1-2 during the tutorial. Defaults disable that
  tutorial-only behaviour; the UI port installs the real settings.

## Room type tests without RTTI

Java's painters test the room hierarchy with `instanceof`. `Room::isInstanceOf`
is the port-wide class-name chain (the same mechanism `Plant`/`Item` already
use): `Room` answers for itself, `StandardRoom` extends the chain, and an
unported category/concrete class can never be the runtime class of an object,
so asking about it is correctly false. `RegularPainter`'s `(StandardRoom)`
cast is guarded by the chain and raises Java's `ClassCastException` otherwise.

## Tests

* `test_painters_golden.cpp` -- replays `painter_golden.txt`, produced by the
  real upstream Java painters (see below). Eight scenarios: Sewer (water,
  grass), Prison (CHASM feeling), Caves, City, City at depth 25, Halls,
  Mining (gold), Sewer on the SECRETS feeling, and `paint(level, null)`.
  Every map row is pinned, plus door positions/types, room rects and a POST
  sequence of RNG draws that catches draw-count divergence.
* `test_painters.cpp` -- hidden-door chance math, the tutorial door seam,
  Patch edge fills/determinism, DungeonTileSheet predicates, the
  `isInstanceOf` chain, Door type monotonicity, and the empty-level no-rooms
  path.
* `test_painters_fatal.cpp` -- subprocess death tests for a null trap class
  (the trap pass is ported), a null heap entry in the DarkGold count, the
  StandardRoom cast and a null Door.

## Regenerating the Java golden

`painter_golden.txt` is written by the UNMODIFIED upstream painters, `Patch`,
`Room`, `StandardRoom`, `EmptyRoom`/`CircleWallRoom`/`SkullsRoom`/
`CirclePitRoom`, `ExitRoom`, `LevelTransition`, `Terrain`, `PathFinder` and
`com.watabou.utils.{BArray,Graph,Point,Random,Rect}`, run against minimal
stubs with a fresh fixed seed per scenario. `GenPainterGolden.java` is the
Java program; `gen_painter_golden.py` writes the stubs, compiles and runs it:

```sh
python tests/painters/java/gen_painter_golden.py --src <JAVA_TREE>
```

It needs a JDK and the read-only reference checkout; CI does not run it (the
golden is committed and consumed by ctest). Nothing outside
`build/java-golden/painters/` is written except the golden itself.

The stubs mirror what the painters touch: `Level` (map/flags/rooms/traps/
heaps/transitions), `Dungeon`, `SPDSettings`, `Document`, `DungeonTileSheet`
(the two pure predicates, copied verbatim), `Trap`, `TrapMechanism`,
`Heap`/`Item`/`DarkGold`, `Mob`, `ShatteredPixelDungeon`, `Bundle`/
`Bundlable`/`Reflection`/`SparseArray`, `Game`, and one-line class stubs for
the rooms the real tables and `instanceof`s name.

## Semantic notes

* RNG order is the contract: Java method arguments are evaluated left to
  right, C++ is not, so every multi-draw expression (`Rect.center()`,
  `Random.Int(1, w - 1) + Random.Int(1, h - 1) * w`) is copied with the draws
  in Java's order.
* `room.square()` in CavesPainter is written as `room.width() * room.height()`:
  Java's `Rect.square()` dispatches to `Room`'s overridden inclusive
  `width()/height()`, while C++'s `Rect::square()` is non-virtual.
* `Random.Int(max)` with `max <= 0` returns 0 **without drawing** (City at
  depth > 21 relies on it), in both languages.
