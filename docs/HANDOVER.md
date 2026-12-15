# Handover

State of the Shattered Pixel Dungeon 4.0.3 -> C++17 port as of
`1a285b7` (2026-12-14), after Waves 5-20. The Playable Shell, the SDL2 PC
Desktop HAL, the hero starting loadout, the headless new-game flow, the first
Sewers/Prison/Caves mobs and level infrastructure, all five main dungeon
region levels, and a full `Ballistica` raycast are in place. Read this first
when resuming work.

## Where things stand

- **PC build and tests are green.** 147 ctest executables pass in both the
  default build and `-fno-exceptions -fno-rtti` (`SPD_NO_EXCEPTIONS=ON`).
  `spd_pc` links `spd_game_main` and runs on the `pc_sdl2` HAL
  (SDL2 2.32.10 in `D:\temp\toolchain`).
- **The RP2350 firmware is deliberately deprioritized.** The board has not been
  prototyped. `pico.yml` may be red; do not spend time on it unless asked.
  The C++ port is the deliverable.
- `python tools/verify_all.py`: all 27 groups pass.
- The generated artifacts are all up to date:
  - class registry: 1103 restorable (833 stubs, 282 hand-registered), 1 alias
  - explicit source list: 255 files (`cmake/spd_sources.cmake`)
  - messages data: 4996 English entries
- The six source-scanning static checks pass over 682 C/C++ files
  (`check_includes`, `check_shadowing`, `check_alias_collision`,
  `check_no_rtti`, `check_unconstrained_ctor`, `check_hash_comments`).

## What is ported (headless core)

| Area | Contents |
| --- | --- |
| Compat | `Bundle` (save layer), `json`, `gzip`, `java_*` shims, `java_format` |
| Utils | `Random`, `Graph`, `Signal`, `SparseArray`, `PathFinder`, `Rect`, `Point`, `BArray`, `Callback` |
| Mechanics | `Ballistica` (Bresenham raycast), `ShadowCaster` |
| Actors | `Actor` scheduler, `Char` + combat/DOT/shield, `Mob` + Rat/Gnoll/Crab/Snake/Albino/Slime/Swarm/CausticSlime/Skeleton/DM100/DM200/DM201/Thief/Guard/Shaman (+`RedShaman`/`BlueShaman`/`PurpleShaman`)/Spinner/Bandit/Bat/Brute/ArmoredBrute, `Blob` base + `Fire`/`ToxicGas`/`ParalyticGas`/`Web`, `Hero` core, `Belongings` skeleton |
| Buffs | `Buff`/`FlavourBuff`/`CounterBuff` + ~40 concrete buffs (`docs/BUFFS.md` has the inventory) |
| Hero | `Talent` (160 constants + 32 nested classes), `ArmorAbility` base, `HeroAction`, `HeroClass`/`HeroSubClass`, `initHero()` for all six classes, `QuickSlot`, `SPDSettings` seam |
| Items | `Item`, `Heap`, `EquipableItem`, `KindOfWeapon`, `Weapon`, `Armor`, `Plant`, `Potion`, `Scroll`, `Wand`, `Ring`, `Food`, `Gold`, `KindofMisc`, `Runestone`, `InventoryStone` + generated families, `Bag` + all four bag types, `Artifact`, `MissileWeapon`, starting gear |
| Levels | `Level`, `Dungeon`, `LevelTransition`, `Terrain`, `Challenges`, `Room` family, all painters, `Patch`, `Generator`, `RegularLevel`, builders, connection rooms, `EntranceRoom`, `SpecialRoom`, `SecretRoom`, `ShopRoom`, `SewerLevel`, `PrisonLevel`, `CavesLevel`, `CityLevel`, `HallsLevel`, `Trap` base + 8 concrete traps (`AlarmTrap`, `GrippingTrap`, `OozeTrap`, `TeleportationTrap`, `WornDartTrap`, `PoisonDartTrap`, `ToxicTrap`, `BurningTrap`) |
| Text | `Messages` with baked `.properties` data and a language seam |
| Video | noosa core (`Game`, `Scene`, `Group`, `Camera`, `Visual`, `Image`, `Texture`, `Bitmap`, `Color`, `Renderer`) and input framework |
| PC desktop | `pc_sdl2` SDL2 HAL (`src/hal/pc_sdl2/sdl_hal.cpp`), `src/main_pc.cpp`, `cmake/spd_pc.cmake` (`spd_pc` -> `spd_game_main`) |
| UI & Scenes (Playable Shell) | `Component`, `NinePatch`, `BitmapText` (built-in 5x7 ASCII font), `Chrome` (procedural placeholder seam), `Button`, `Window`, `StyledButton`, `RedButton`, `PixelScene` (`Fader`), `TitleScene`, `GameScene` skeleton (placeholder tilemap + hero marker + HUD + modal window lifecycle), `GameMain` (`spd_game_main`) |

### Completed since the Playable Shell

- **SDL2 PC Desktop HAL.** `src/hal/pc_sdl2/sdl_hal.cpp` completes the desktop
  backend; `src/main_pc.cpp` and `cmake/spd_pc.cmake` build `spd_pc`, which
  links `spd_game_main` and runs on `pc_sdl2` (SDL2 2.32.10 in
  `D:\temp\toolchain`).
- **Rooms & levelgen.** `EntranceRoom`, `SpecialRoom`, `SecretRoom` and
  `ShopRoom` are ported and wired into `RegularLevel::initRooms()`.
  `ExitRoom::createExit` also falls back cleanly for unported exit variants.
- **Hero starting loadout and `HeroClass::initHero()` (all six classes).**
  `QuickSlot` + `Dungeon::quickslot` + `SPDSettings`, `Bag` + `VelvetPouch`,
  `ScrollHolder`, `PotionBandolier`, `MagicalHolster`, `Belongings::Backpack` +
  `Artifact` slot, `Waterskin`, `BrokenSeal` + `Armor::affixSeal`,
  `WornShortsword`, `Rapier`, `MagesStaff`, `WandOfMagicMissile`, `SpiritBow`,
  `Artifact` base + `CloakOfShadows` + `HolyTome`, `MissileWeapon` base +
  `ThrowingStone`/`ThrowingKnife`/`ThrowingSpike`,
  `ScrollOfIdentify`/`Upgrade`/`RemoveCurse`/`MagicMapping`/`MirrorImage`,
  `PotionOfPurity`, `PotionOfHealing` (via extended `tools/gen_items.py`), and
  `HeroClass::initHero()` + all six class helpers
  (`tests/hero/test_hero_class_init.cpp`, 217 checks).
- **Tooling.** `tools/gen_items.py` was extended for `Potion` static helpers
  (11 potions generated); `tools/gen_rooms.py` was extended
  (`tools/test_gen_rooms.py`, 54 checks).
- **Wave 16 - playable new game, mob death, Sewers mobs.** `Dungeon::newGame()`
  installs a hero (through `HeroClass::initHero()`) and a depth-1
  `RegularLevel`; `GameMain::wireDefaultScenes()` wires `TitleScene` PLAY to a
  `GameScene` (`tests/scenes/test_new_game_flow.cpp`). On `pc_sdl2`,
  `spd_pc.exe --selftest` exercises the HAL smoke path and
  `spd_pc.exe --frames 2` runs two headless frames through `GameMain`.
  `Mob::die`/loot and `Hero::damage` advanced (`tests/mobs/test_mob_die.cpp`),
  and the Sewers roster covered `Rat`, `Gnoll`, `Crab`, `Snake`.
- **Wave 17 - Sewers content and batch item generation.** `SewerLevel` landed
  with the `Level.h` hooks virtualized for level subclasses, alongside the mobs
  `Albino`, `Slime`, `Swarm`, and the `gen_items.py` batch expansion below.
- **Wave 18 - Prison content and Trap/Blob bases.** `PrisonLevel`,
  `CausticSlime` + the `Blob` base (`actors/blobs/Blob.{h,cpp}`), `Skeleton`,
  the `Trap` base (`levels/traps/Trap.{h,cpp}`), `DM100`, `Thief`, and `Guard`.
  `Mob::rollToDropLoot()` is now virtual so subclasses can override the loot
  roll.
- **Wave 19 - `Ballistica`, blobs, traps, Caves.** Full `Ballistica`
  Bresenham raycast (`mechanics/Ballistica.{h,cpp}`,
  `tests/mechanics/test_ballistica.cpp`), the `Runestone` and
  `InventoryStone` bases, core blobs (`Fire`, `ToxicGas`, `ParalyticGas`),
  4 core traps (`AlarmTrap`, `GrippingTrap`, `OozeTrap`, `TeleportationTrap`),
  Caves mobs (`Bandit`, `Bat`, `Brute`, `ArmoredBrute`), and `CavesLevel`.
- **Wave 20 - stones family, City/Halls, full Caves roster.** `tools/gen_items.py`
  grew `--family stones`, emitting 9 concrete `Runestone`/`InventoryStone`
  subclasses (`items/stones/generated_stones.generated.{h,cpp}`,
  `test_generated_stones.cpp`; `test_gen_items.py` is now 176 checks), plus the
  elemental/status buffs `Blindness`, `Burning`, `Frost`, 4 more traps
  (`WornDartTrap`, `PoisonDartTrap`, `ToxicTrap`, `BurningTrap`), `DM100` and
  `Guard` wired to live `Ballistica` trajectories, the complete Caves mob
  roster (`DM200`, `DM201`, `Shaman` with `RedShaman`/`BlueShaman`/
  `PurpleShaman`, `Web` blob + `Spinner`), and `CityLevel` + `HallsLevel` -
  completing all 5 main dungeon region levels (`SewerLevel`, `PrisonLevel`,
  `CavesLevel`, `CityLevel`, `HallsLevel`).
- **Batch item generation.** `tools/gen_items.py` grew `--family NAME` and
  `--all` over the committed families (12 today). The Wave 18 batch generated
  22 classes - 7 missiles, 8 exotic potions, 7 exotic scrolls - with 3 new
  test suites (`test_generated_missiles`, `test_generated_exotic_potions`,
  `test_generated_exotic_scrolls`) and `tools/test_gen_items.py` (160 checks
  then; 176 after the Wave 20 stones family).

### Generated families (pilot-then-converter, see `docs/PORTING.md`)

Converters live in `tools/` and are deterministic with `--check`:
`gen_items.py` (12 families: melee weapons, armour, plants + nested seeds,
potions including `Potion` static helpers, scrolls, wands, rings, food,
missiles, exotic potions, exotic scrolls, stones; pick one with `--family NAME`
or check them all with `--all`), `gen_rooms.py` (standard rooms, extended),
`gen_class_registry.py`, `gen_source_list.py`, `bake_messages.py`.
Coverage report: `tools/item_conversion_report.txt`.

## What is not ported yet

Everything below is a loud stub or a documented seam, never a silent no-op:

- **Scenes / UI / sprites / effects**: `InterlevelScene`, concrete gameplay
  `Window` subclasses, sprites (`CharSprite`, `ItemSprite`), particles,
  gameplay HUD panes, `HeroIcon`, `BuffIndicator` component (only the icon-id
  constants exist). `PixelScene`, `TitleScene`, the `GameScene` skeleton and
  basic `Window`/`Button`/`StyledButton`/`RedButton`/`Chrome` are now ported.
- **Hero subclasses and abilities**: 19 concrete armour abilities, spells,
  most talents' gameplay effects. `initHero()` and the new-game flow are
  ported (`Dungeon::newGame()` + `TitleScene` PLAY), but the in-game loop is
  still the `GameScene` skeleton.
- **Remaining content classes**: ~833 registry stubs - most items (remaining
  artifacts, brews/elixirs, remaining missiles, remaining runestones, most
  wands/rings), most mobs (City/Halls and later), NPCs, quests, bosses,
  remaining concrete `Blob` (`CorrosiveGas`) and `Trap` subclasses, most
  standard/special/secret room variants, both `Hero`'s and `Mob`'s full
  death/loot paths, `Journal`/`Badges`/`Notes`/`Catalog`, `GamesInProgress`,
  and the full `SPDSettings` (only its quickslot seam is ported).
- **Blob persistence and cell flags**: wired. `Level::storeInBundle(blobs)`/
  `restoreFromBundle(blobs)` round-trip the blob map, and
  `buildFlagMaps()`/`updateCellFlags()` dispatch to `Blob::onBuildFlagMaps()`/
  `onUpdateCellFlags()` for active blobs. `occupyCell()`/`pressCell()` handle
  the Web blob; the SacrificialFire block stays a loud refusal until it is
  ported.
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
cmake --build build/windows-ninja --target spd_pc   # SDL2 desktop binary
build\windows-ninja\spd_pc.exe --selftest           # HAL smoke test
build\windows-ninja\spd_pc.exe --frames 2           # two headless frames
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

1. **Remaining Buffs/Blobs** - the rest of the concrete buffs and blobs
   (`CorrosiveGas`), plus the remaining blob-aware Level branches
   (`SacrificialFire`, SmokeScreen fog).
2. **City/Halls mobs** - `Elemental`, `Monk`, `Warlock`, `Ghoul`, `Golem`,
   `Succubus`, `EvilEye`, `Scorpio`, `RipperDemon`.
3. **Bosses**, then **concrete Wands/Rings/Artifacts/Quests**.
4. **Full HUD/sprite rendering layer** - sprites, particles, and gameplay HUD
   panes (see the not-ported list above).

Java reference tree (read-only): `E:\整合\项目\spn\shattered-pixel-dungeon`.
