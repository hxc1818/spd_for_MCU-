# Level generation: Generator, builders, RegularLevel

This suite covers the generation pipeline that ties the room family, the
painters and the item tables together.

## Ported here

| Java | C++ | Notes |
|---|---|---|
| `items/Generator.java` | `items/Generator.{h,cpp}` | Category tables (JVM binary names), deck bookkeeping, `random`/`randomUsingDefaults`/tier helpers, artifact deck, `category.order`, Bundle save/restore. Unported item classes abort by name only when selected. |
| `levels/builders/Builder.java` | `levels/builders/Builder.{h,cpp}` | `findNeighbours`, `findFreeSpace`, angle helpers, `placeRoom`. Room lists are `Ref<Room>` (owning). |
| `levels/builders/RegularBuilder.java` | `.../RegularBuilder.{h,cpp}` | room setup, main path, branches, tunnel rooms. |
| `levels/builders/LoopBuilder.java` | `.../LoopBuilder.{h,cpp}` | one core loop with the parametric curve. |
| `levels/builders/FigureEightBuilder.java` | `.../FigureEightBuilder.{h,cpp}` | two loops around a landmark room. |
| `levels/builders/LineBuilder.java` | `.../LineBuilder.{h,cpp}` | line path with variance. |
| `levels/builders/BranchesBuilder.java` | `.../BranchesBuilder.{h,cpp}` | branches angled at the entrance. |
| `levels/builders/GridBuilder.java` | `.../GridBuilder.{h,cpp}` | grid-aligned placement; no golden yet (see below). |
| `levels/rooms/connection/*` | `levels/rooms/connection/*` | `ConnectionRoom` plus all six concrete rooms, so the builder tables are complete. |
| `levels/RegularLevel.java` | `levels/RegularLevel.{h,cpp}` | `build()` pipeline, `initRooms()` (entrance/exit/shop/special/secret wiring), mob/item passes (abort at the first unported dependency), room helpers, Bundle round-trip. |

`GridBuilder` is ported and compiles, but has no test yet: it needs a room
family with grid-sized rooms, and every Java standard/special room that it
would place is still unported.

`Level::create()`'s item/feeling prelude is implemented in
`levels/Level.cpp`; it aborts at the first unported item constructor. The
`MossyClump`/`TrapMechanism` feeling branch draws both `Random.Float()`
values before aborting, exactly like Java.

## Java goldens

The goldens are produced by the real upstream Java sources plus the real
`com.watabou.utils.Random`, compiled against generated stubs:

| Golden | Java driver | Regenerate with |
|---|---|---|
| `generator_golden.txt` | `java/GenGeneratorGolden.java` | `python tests/levelgen/java/gen_generator_golden.py --src <JAVA_TREE>` |
| `connection_golden.txt` | `java/GenConnectionGolden.java` | `python tests/levelgen/java/gen_connection_golden.py --src <JAVA_TREE>` |

`generator_golden.txt` dumps every Category's constants, class list, probs,
default probs, second-deck probs and totals, then seeded draw traces for
`random()`, `randomUsingDefaults()` and a mixed trace over the tier helpers.
Each trace line records the selected class and a probe `Long()`: an RNG-order
divergence is visible even when the same class is picked. The C++ side uses
Generator's test-only selection observer, so the trace runs even when the
selected item class is unported.

`connection_golden.txt` pins `ConnectionRoom.createRoom()` for every depth.

CI does not run the Java generators; the goldens are committed and consumed by
ctest. They need a JDK and the read-only reference checkout.

## C++ tests

* `test_generator.cpp` -- replays `generator_golden.txt` against the tables and
  traces.
* `test_connection_rooms.cpp` -- replays `connection_golden.txt`; also
  constructs one of each connection room so their registration TUs are linked
  (a static library would otherwise prune them).
* `test_builders.cpp` -- `angleBetweenPoints` exact values, `findFreeSpace`
  collider shrinking, `placeRoom` placement/connection, each repeated for a
  fixed seed.
* `test_regular_level.cpp` -- stage test: a RegularLevel subclass with a
  ported room list and the real LoopBuilder builds a level; same seed gives
  the identical map twice, a different seed does not.
* `test_levelgen_fatal.cpp` -- subprocess death tests for unported Generator
  selections, the exotic-conversion guard, depth 0 in the connection table,
  unported StandardRoom selections, and `RegularLevel.initRooms()` at depth 0.

A full RegularLevel map golden against Java is still limited by the unported
concrete special/secret rooms (`createRoom()` aborts until a factory
registers). `EntranceRoom.createEntrance()` and `ExitRoom.createExit()` make
Java's weighted draw and fall back to the base room while their variants are
unported. The stage test is the honest substitute; it is not claimed to match
Java.
