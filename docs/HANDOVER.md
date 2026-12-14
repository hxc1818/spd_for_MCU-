# Handover

State of the Shattered Pixel Dungeon 4.0.3 -> C++17 port as of
`d010978` (2026-12-14), with the Playable Shell milestone landing on top.
Read this first when resuming work.

## Where things stand

- **PC build and tests are green.** 81 ctest executables pass in both the
  default build and `-fno-exceptions -fno-rtti` (`SPD_NO_EXCEPTIONS=ON`), and
  `spd_pc` links `spd_game_main`.
- **The RP2350 firmware is deliberately deprioritized.** The board has not been
  prototyped. `pico.yml` may be red; do not spend time on it unless asked.
  The C++ port is the deliverable.
- `python tools/verify_all.py`: all 27 groups pass.
- The generated artifacts are all up to date:
  - class registry: 1103 restorable (939 stubs, 175 hand-registered), 1 alias
  - explicit source list: 175 files (`cmake/spd_sources.cmake`)
  - messages data: 4996 English entries

## What is ported (headless core)

| Area | Contents |
| --- | --- |
| Compat | `Bundle` (save layer), `json`, `gzip`, `java_*` shims, `java_format` |
| Utils | `Random`, `Graph`, `Signal`, `SparseArray`, `PathFinder`, `Rect`, `Point`, `BArray`, `Callback` |
| Actors | `Actor` scheduler, `Char` + combat/DOT/shield, `Mob` + Gnoll/Crab, `Hero` core, `Belongings` skeleton |
| Buffs | `Buff`/`FlavourBuff`/`CounterBuff` + ~37 concrete buffs (`docs/BUFFS.md` has the inventory) |
| Hero | `Talent` (160 constants + 32 nested classes), `ArmorAbility` base, `HeroAction`, `HeroClass`/`HeroSubClass` |
| Items | `Item`, `Heap`, `EquipableItem`, `KindOfWeapon`, `Weapon`, `Armor`, `Plant`, `Potion`, `Scroll`, `Wand`, `Ring`, `Food`, `Gold`, `KindofMisc` + generated families |
| Levels | `Level`, `Dungeon`, `LevelTransition`, `Terrain`, `Challenges`, `Room` family, all painters, `Patch`, `Generator`, `RegularLevel`, builders, connection rooms |
| Text | `Messages` with baked `.properties` data and a language seam |
| Video | noosa core (`Game`, `Scene`, `Group`, `Camera`, `Visual`, `Image`, `Texture`, `Bitmap`, `Color`, `Renderer`) and input framework |
| UI & Scenes (Playable Shell) | `Component`, `NinePatch`, `BitmapText` (built-in 5x7 ASCII font), `Chrome` (procedural placeholder seam), `Button`, `Window`, `StyledButton`, `RedButton`, `PixelScene` (`Fader`), `TitleScene`, `GameScene` skeleton (placeholder tilemap + hero marker + HUD + modal window lifecycle), `GameMain` (`spd_game_main`) |

### Generated families (pilot-then-converter, see `docs/PORTING.md`)

Converters live in `tools/` and are deterministic with `--check`:
`gen_items.py` (melee weapons, armour, plants + nested seeds, potions,
scrolls, wands, rings, food), `gen_rooms.py` (standard rooms),
`gen_class_registry.py`, `gen_source_list.py`, `bake_messages.py`.
Coverage report: `tools/item_conversion_report.txt`.

## What is not ported yet

Everything below is a loud stub or a documented seam, never a silent no-op:

- **Scenes / UI / sprites / effects**: `InterlevelScene`, concrete gameplay
  `Window` subclasses, sprites (`CharSprite`, `ItemSprite`), particles,
  gameplay HUD panes, `HeroIcon`, `BuffIndicator` component (only the icon-id
  constants exist). `PixelScene`, `TitleScene`, the `GameScene` skeleton and
  basic `Window`/`Button`/`StyledButton`/`RedButton`/`Chrome` are now ported.
- **PC SDL2 HAL backend**: `src/hal/pc_sdl2/sdl_hal.cpp` is the remaining
  desktop windowing/input step. SDL2 is not currently installed in
  `D:\temp\toolchain`, so `spd_pc` links the stub HAL until SDL2 is provided.
- **Hero subclasses and abilities**: `initHero()` for the six classes,
  19 concrete armour abilities, spells, most talents' gameplay effects.
- **Remaining content classes**: ~939 registry stubs - most items (artifacts,
  bags, missiles, exotic potions/scrolls/brews/elixirs), most mobs, NPCs,
  quests, bosses, blobs, traps, both `Hero`'s and `Mob`'s full death/loot
  paths, `Journal`/`Badges`/`Notes`/`Catalog`, `GamesInProgress`, `SPDSettings`.
- **Audio**: stubbed behind the HAL.
- **Assets**: no asset pipeline (`assets/generated` is ignored); image and
  sound ids are documented placeholders.

`docs/SAVES.md` documents the save-compatibility contract, `docs/BUFFS.md`
the buff inventory, `docs/DETERMINISM.md` the float rules, `docs/PORTING.md`
the porting policy.

## Known risks / open decisions

1. Static-library pruning of registrations: a TU that only registers classes at
   static-init time can be dropped unless something references it. The
   generated registry has a link anchor; hand-registered classes rely on being
   referenced by game code (`docs/SAVES.md`).
2. Exact-name `instanceof` stand-ins (`isInstanceOf`, `isHero`, `asHero`):
   subclasses that forget an override silently fail assignability checks.
3. Shadows instead of overrides where the frozen base API is non-virtual
   (`Char::spend`, `Mob::fixTime`, `Hero::next`): calls through the base
   pointer skip the subclass gate. Documented per site.
4. Java `HashSet` iteration order is unreproducible; the port is insertion-
   ordered and deterministic (pinned in tests).
5. `Char`/`Hero`/`Mob` ownership of `Ref`s: a parked `Actor::current` can
   dangle if destroyed without remove/unpark.
6. A transient single ctest failure was seen once during a full run at
   `5f55962` and never reproduced (two full green runs after). Watch for flakes.

## How to work

```powershell
. D:\temp\toolchain\env.ps1      # portable llvm-mingw + CMake + Ninja
cmake --preset windows-ninja
cmake --build build/windows-ninja --target spd_tests
ctest --test-dir build/windows-ninja --output-on-failure
```

No-exceptions configuration:

```powershell
cmake -S . -B build\noexcept -G Ninja -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ `
  -DSPD_PC=OFF -DSPD_PICO=OFF -DSPD_TESTS=ON -DSPD_NO_EXCEPTIONS=ON -DSPD_SANITIZE=OFF
cmake --build build\noexcept --target spd_tests
ctest --test-dir build\noexcept --output-on-failure
```

Checkers: `python tools/verify_all.py`, plus each generator's `--check`.

After adding sources or registering classes, regenerate (never hand-edit):
`python tools/gen_source_list.py` and
`python tools/gen_class_registry.py --src <java tree>`.

## Suggested next steps

1. **Playable shell: done.** `PixelScene`, `Window`/`Button`/`Chrome`,
   `TitleScene`, the `GameScene` skeleton and `spd_game_main` are ported.
   Remaining desktop step: `sdl_hal.cpp` plus SDL2 in the toolchain.
2. **Entrance/Shop/Special/Secret rooms** so `RegularLevel::initRooms()` can
   complete and a full level golden becomes possible.
3. **Hero start**: `HeroClass.initHero` + starting items once Generator can
   supply them.
4. **Finish the remaining standard rooms** (37 refused) and more connection
   room goldens.
5. **Item families**: artifacts, bags, missiles, exotic potions/scrolls.
6. **Mob combat completion**: `Mob::die`/loot, `Hero::damage`, then more mobs.

Java reference tree (read-only): `E:\整合\项目\spn\shattered-pixel-dungeon`.
