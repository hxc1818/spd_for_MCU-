# Room pilot + generated standard rooms

Hand-ported room foundation (docs/PORTING.md: pilot a few room classes by hand,
do not mass-translate), then the converter for the mechanical tail.

## Ported

| Java | C++ | Notes |
|---|---|---|
| `levels/rooms/Room.java` | `src/game/.../levels/rooms/Room.{h,cpp}` | Rect geometry, `inside`/`intersect`, random cells, connection logic, `Graph.Node`, `Bundlable`, nested `Door` |
| `levels/painters/Painter.java` | `src/game/.../levels/painters/Painter.{h,cpp}` | static `set`/`fill`/`drawLine`/`fillEllipse`/`fillDiamond`/`drawInside`; concrete painters are unported |
| `levels/rooms/standard/StandardRoom.java` | `src/game/.../levels/rooms/standard/StandardRoom.{h,cpp}` | size categories, weights, `canMerge`; `createRoom()` is a loud stub; `DeferSizeCat` keeps the virtual-initialiser draw count at one |
| `levels/rooms/standard/exit/ExitRoom.java` | `src/game/.../levels/rooms/standard/exit/ExitRoom.{h,cpp}` | the pilot special room; `createExit()` is a loud stub |

## Generated (tools/gen_rooms.py)

| Java | Notes |
|---|---|
| `EmptyRoom` | paint-only: wall ring, empty interior, doors set REGULAR |
| `CircleWallRoom` | `sizeCatProbs() {0,3,1}` + ellipse paint with inward door cuts |
| `SkullsRoom` | min 7x7, `{0,3,1}` + nested ellipses and door cuts |

## Hand-ported exception

| Java | C++ | Why not generated |
|---|---|---|
| `CirclePitRoom` | `.../rooms/standard/CirclePitRoom.{h,cpp}` | its paint has locals, a switch and a centre-to-edge loop; the converter refuses anything past the shared door-loop shape |

`Room` is Bundlable, so the nested `Room$Door`, `ExitRoom` and every concrete
room above are registered in `src/compat/bundle_class_registry.generated.cpp`
through `SPD_REGISTER_CLASS` (regenerate with
`python tools/gen_class_registry.py --src <JAVA_TREE>`).

## Not ported (loud stubs, never silent)

* `StandardRoom::createRoom()` and `ExitRoom::createExit()`: the Java room
  tables and `Dungeon.depth`-dependent selection still need `Reflection` and
  the remaining concrete rooms.
* `EntranceRoom`, `SpecialRoom`, the builders (`Builder`, `LoopBuilder`,
  `FigureEightBuilder`, ...), the concrete painters and `RegularLevel`.
  `RegularLevel` is the layer that would tie rooms to `Level::create()`; no
  ported room needs it yet, and it needs the whole room family plus the item
  `Generator`.

## Tests

* `test_room.cpp` -- geometry (`width`/`height` inclusive, strict-perimeter
  `inside`, `intersect`), random-cell bounds, placeable-point families,
  neighbours/doors/`edges`, `Room::set(Room)`, Bundle round-trips, registry
  entries, Painter primitives (including the Rect-vs-Room overload difference),
  StandardRoom size categories and ExitRoom overrides. Also pins the generated
  rooms' registry names, a registry Bundle round-trip, and that the deferred
  size-category constructor consumes exactly Java's one draw.
* `test_rooms_golden.cpp` -- replays `room_golden.txt`, produced by the real
  upstream Java room code (see below). Covers `ExitRoom` plus the generated
  rooms and `CirclePitRoom`: dimensions, weights, size-category probability
  bits and the painted 20x20 map.
* `test_room_fatal.cpp` -- subprocess death tests for `createRoom`,
  `createExit`, a null Door in `edges`/`paint`, `Room::set(self)` and Painter
  bounds.

## Regenerating the Java golden

`room_golden.txt` is written by the UNMODIFIED upstream `Room.java`,
`StandardRoom.java`, `ExitRoom.java`, `EmptyRoom.java`, `CircleWallRoom.java`,
`SkullsRoom.java`, `CirclePitRoom.java`, `Painter.java`, `LevelTransition.java`,
`Terrain.java` and `com.watabou.utils.{Rect,Point,Random,Graph}`, run against
minimal stubs with a fixed seed. `GenRoomGolden.java` is the Java program;
`gen_room_golden.py` writes the stubs, compiles and runs it:

```sh
python tests/rooms/java/gen_room_golden.py --src <JAVA_TREE>
```

It needs a JDK and the read-only reference checkout; CI does not run it (the
golden is committed and consumed by ctest). Nothing outside
`build/java-golden/rooms/` is written except the golden itself.

Why stubs: `ExitRoom` extends `StandardRoom`, whose static table names all ~35
standard rooms and all ~20 exit variants. They are only class literals, so the
driver generates one-line stubs for exactly the names the real files list
(parsed from them, so the list cannot drift). `Level`, `Dungeon`, `Bundle`,
`Bundlable`, `Reflection` and `Game` are stubbed the same way; the save layer's
real Bundle behaviour is covered by the Bundle suite, not here.

## Semantic notes

* `Room` shadows `Rect`'s non-virtual `width()/height()/inside()/center()`
  (Java overrides them). `Painter` therefore has explicit `Room` overloads:
  passing a Room through `const Rect&` would lose the inclusive `+1` edge that
  Java's virtual dispatch keeps. Do not slice rooms through `Rect&`.
* Java evaluates method arguments left to right; C++ does not. Every place the
  port relies on draw order (`Room::setSize`, `Room::random`, `Room::center`)
  hoists the draws into named locals in Java's order.
