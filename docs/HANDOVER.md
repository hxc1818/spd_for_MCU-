# Handover

State of the Shattered Pixel Dungeon 4.0.3 -> C++17 port as of
`701258cf` (2026-12-23), after Waves 5-78.
Wave 36B-Core finished the central
wiring (rooms/generator/dungeon/levels/MobSpawner and
Hero/Char/HeroClass/Talent/Belongings) on top of the Wave 36A UI/windows/scenes
batch, Wave 37 completed the playable-shell branches (scenes flow, unified
windows/UI, zero-gaps custom tilemaps and bundlable registry parity) plus the
PC SDL2 and RP2350/Pico HALs, and Wave 38 bridged the playable loop (hero
movement and turn pumping in `GameScene`), installed the real asset/font
pipeline and staged audio, and cleared the last two real registry stubs.
Waves 39-45 then turned the shell into a running game: real sprite/UI atlases
and the save/load stack (39), complete level and item serialisation plus hero
targeting and render completion (40), the real Chrome nine-patch, the trap
painter, OGG decode and blend modes (41), live scene sprites, MP3 decode and
hero/world sprite tails (42), the CharSprite back-reference, mob tails,
hero forms and the triangle rasteriser (43), the mob sprite tails, hero
death/targeting paths, renderer fidelity and UI seams (44), and the death
tails, UI hooks, end-to-end run flow, effects and RNG-order determinism
fixes (45). Wave 46 closed the run transitions (stairs, pause/quicksave, game
over), item glow, the hero tier/doom tails and the window tails, and the
Wave 47 hive-swarm harvest folded in the Pico I2S sink and audio ring, the
RGB565 bake tooling, compat-layer hardening, extra noosa coverage and the
RNG draw-order checker wired into `verify_all`. Wave 48 closed the last effect
call sites, the weapon tail trackers, the victory/badge entry and the
Doom/key plumbing, and Wave 49 restored quickslot positions through
`Belongings`, closed the combat proc tails, finished the Trinity use flow and
pinned the rankings record's armor tier. Wave 50 finished the weapon info
tails (hero damage rolls, reach and enchant proc multipliers, melee/armor
info), the melee ability hooks, and the item extras (read-only `Item::image()`,
emitters, the HeroDisguise avatar and Trinity button icons). Wave 51 completed
the weapon/armor proc-chance paths, the MagesStaff staff-particle factory with
the disguise-aware hero avatar, and the quickslot placeholder/display wiring.
Wave 52 closed the cast/evoke/proc paths (`Item::cast`/`evoke`, the full
`Weapon::proc`, the HolyWeapon attack branch), gave 12 concrete wands their
real staff-particle styling (with the named MagesStaff imbue selector and
RunicBlade's duelist ability), and finished the armor glyph tails (Stone
evasion, the glyph-curse proc multiplier). Wave 53 finished the throw path
(the thrower listener, `Item::doThrow` and `MissileSprite`'s flight), closed
the identify tails (Catalog/Statistics recording in
`Item`/`Weapon`/`Armor::identify`), and added a deterministic gameplay soak
that plays a run for hundreds of real actor turns. Wave 54 made the item
pickup/throw/drop path real, closed the collect/known tails
(Catalog/Statistics recording, bag restore, vault belongings), and finished
the mob lifecycle (`Mob::destroy`, `Level::spawnMob`) and the armor proc.
Wave 55 made the pickup animation real (`GameScene::pickUp` + the toolbar's
flying item), wired the boss quest-item drops (Goo, DM300, Tengu,
DwarfKing) with the hero death-cause plumbing into `Hero::Doom`, and added the
RP2350 board layer (pin policy, compile-time checks, `docs/RP2350.md`).
Wave 56 closed the consumable use tails (`Potion::drink`/`shatter`/`splash`,
`InventoryScroll::doRead`), the weapon/wand tails (`Weapon::random`/`enchant`,
the true upgrade, `Wand::buffedLvl`) with the `Char::die` death-cause token, the
level tails (boss bones remains, the non-boss quest drops, the sacrifice prize,
`Level::occupyCell`'s SacrificialFire branch), and anchored the class registry
so no hand-registration TU is dropped from the link. Wave 57 closed the wand
tails (Java's `onZap(Ballistica)` signature threaded through every wand,
`Wand$Charger`'s identity and the magic-missile zap/hit), the consumable
selectors and the remaining scroll tails, and wired the hero sprite's
armor-tier film. Wave 58 finished the equip/unequip paths (the shared
`EquipableItem`/`KindOfWeapon` core, the real `Armor` overrides and the
equipped-transmutation branch), ported the remaining selector windows
(enchant/glyph with their cancel dialog, metamorph choose/replace, the
`WndUpgrade` tails), and closed the wand leftovers (real
`Wand::fx`/`execute(ZAP)`/`collect`, the concrete wand fx overrides,
`MindForm`'s callback, the `GameScene` avatar hook and `DM201`'s sprite zap).
Wave 59 turned the visible dungeon over to the real tilemap stack (terrain,
walls, terrain features and fog in `GameScene`), polished the title screen,
HUD and window chrome, and closed entity/effect visual gaps (real sprite
films, effect atlas frames, particle colours and blend modes). Wave 60
reconciled the world scale (16 px cells tied to `DungeonTilemap::SIZE`),
ported `WallBlockingTilemap` and wired the raised-terrain and occlusion
layers, closed the UI tails (metamorph clicks, window save/restore, the
title version label, the danger indicator's camera pan) and finished the
entity leftovers (`GooParticle`, `WildMagic`'s wand fx, `KindofMisc`
slots). Wave 61 wired the window save/restore paths (15 zero-arg windows
registered, resize/reset/switch restoring into the fresh scene), made
`Level::plant` real and moved its garden/larder/regrowth call sites onto it,
and finished the misc-slot tails (artifact equip, the three-slot swap
window, the arcane bomb's goo warning). Wave 62 completed the plant family
(`Plant::Seed::onThrow`, `Plant::trigger`'s hero/Bestiary tails and the
`wither` seed re-drop, `Seed::execute(PLANT)`, `Level::pressCell`'s plant
branch, `CursedWand`'s random plant, and the garden rooms on `Level::plant`),
made the bomb fuse dispatch virtual (`Bomb::Fuse::ignite`/`freeze`/`snuff`/
`trigger` and `Bomb::explode`) and routed the remaining window creation
sites through `PixelScene::makeRestorableWindow`. Wave 63 closed the cell
press tails (`Level::pressCell`'s trap reveal/trigger with the
TimeBubble/timeFreeze delayed press, grass trample and well), finished the
plant activate family (`BlandfruitBush::activate` dropping a Blandfruit and
`Fadeleaf`'s Warden inter-floor return), made the argument-taking windows
(`WndEnchantSelect`, `WndGlyphSelect`, `WndMetamorphReplace`) restorable
through the new `PixelScene::makeRestorableWindow<T>(args...)` factory, and
swept the effects/noosa refusals (ShadowBox's Java no-arg constructor,
`Pushing`'s camera pan, Halo's LINEAR glow filter, `IceBlock::melt`'s
Splash). Wave 64 finished the combat/effect seams (`Char::asMob`,
`FloatingText`'s surprise branch, the `GameScene::targetedCell` reticle pool,
the public `sortMobSprites` and `HeroSprite`'s camera panFollow), the
occupancy and trap tails (`Level::occupyCell`'s Burning/Ooze-on-water and
RejuvenatingSteps branches, `Trap::trigger`'s Bestiary and TRAP sample,
`HighGrass`'s PetrifiedSeed/dew loot), and the audio/UI tails (the full Java
`Music` playlist API with a HAL completion probe, `Sample::load`, cursor
pixmap scaling, the remaining LINEAR texture filters and the real alchemy
gradient). Wave 65 wired the last `GameScene::targetedCell` call sites and
made Level's `targeted_cells` save round-trip real (the scene adopts the
restored reticles), finished the misc source tails (HornOfPlenty's food table
and Blandfruit branch, Ghoul's Pushing spawn, HighGrass's Sandals of Nature
charge and CharSprite's mob-sort hook), and completed the music stream on the
HAL side (looping, the one-shot completion event that advances the playlist,
the per-source fade gain and Sample pause/unload). Wave 66 wired level music
at Java's call site (every region/boss level's playlist and the seal/unseal
callbacks), closed `GhoulLifeLink::fx` through the new
`GameScene::addSprite(Mob)` (the life-linked sprite now survives scene syncs),
verified the hero-exp horn tail and ShadowBox's filter, made the window
restore factories nullable like Java's caught NPE, and migrated the whole UI
layer to a retrying `UiAtlas` resolver (22 atlases, no magenta placeholders)
with the PC HAL's asset-root search order. Wave 67 extended the retrying
resolution to `windows/**`, `HeroSprite::tiers()` and the effects/particle
textures (auditing every sprite film geometry and particle constant against
Java), and swept 17 loud refusals in `Mob`, `Level`, `Weapon`, `Armor`,
`CursingTrap` and `Item`. Wave 68 closed the frontend last mile (Chrome, the
item-icon film, ShadowBox and the recycled effects re-resolving their sheets
after a late loader install, plus the split fireball sheets), made
`Level::seal()`/`unseal()` virtual with the sealed-resurrect preserve list
fully ported, and finished the armor random family
(`Armor::random`/`inscribe`, `Glyph::random*`) with `CursingTrap`'s armor
curse paths.
All five main dungeon region levels and bosses, every trap, all
bombs, all armor glyphs/curses, all weapon curses/enchantments, every base
potion/scroll, all five Boss Levels and the UI/window/scene shell are ported;
1106 bundlable classes are restorable and 8 are still aborting stubs. Read
this first when resuming work.

## Where things stand

- **CI:** the last recorded full run is at `2b46f7ec` (after Wave 73): **440**
  ctest tests registered and all three ctest legs - `clang-release`,
  `gcc-release` and `gcc-debug-noexcept` - passed **440/440** (Wave 69 alone
  was 432/432 at `e2a6c479`). The Debug
  noexcept leg had exhausted the ubuntu runner's disk at Wave 53 (the final
  links died with `No space left on device` while every test passed on the
  other legs), so `pc.yml` removes preinstalled SDKs (dotnet, Android, ghc,
  CodeQL) and prunes docker images before installing its toolchain, and since
  `b3eb83e` links that leg with `-Wl,--strip-debug` (the leg proves the
  no-exceptions/no-RTTI semantics, not debuggability; `docs/CI.md`). The
  Wave 45 RNG-order fixes (left-to-right evaluation of
  multi-draw `Random` expressions) resolved the compiler-dependent
  `painters.painters_golden` mismatch the gcc legs hit at `5d86605`; the
  once-seen transient flake (risk 6) stays unexplained. Waves 74-78 (443-457
  tests) are pushed: the `2b1768ab` run found two incomplete-type errors in
  `CrystalSpire.cpp` (fixed at `d55c47df`) and `091e167c` found the
  `BlobEmitter` one (fixed at `f1bcbba8`); the other results are not
  recorded yet.
- **Counts at `d2bc9a13`:** source list **1323** core source files
  (`cmake/spd_sources.cmake`; +1 in Wave 66 for `ui/UiAtlas.cpp` - before it
  the last production additions were Wave 60's `GooParticle.cpp` and
  `WallBlockingTilemap.cpp`); class registry **1106 restorable** bundlable
  classes with **8 unported stubs** (the permanent Java-semantics exclusions -
  see "What is not ported yet"), **1131 hand-registered**, 1 alias (all
  unchanged in Waves 66-70), and every hand-registration TU anchored into the
  link (Wave 56); and the `-DSPD_PICO=ON` build **exits 0** (`PICO_EC=0`, last
  recorded at the Wave 37 gate).
- **PC runtime smoke test passes:** `spd_pc.exe --selftest` exits 0
  (`backend=pc_sdl2 display=480x320 band=320 fps=60 t=113ms`) and
  `spd_pc.exe --frames 2` exits 0 (last recorded at `000d936`; the
  `pc/spd_pc` artifact at `597260a` is what the `pc.yml` legs build and
  test). `spd_pc` links `spd_game_main` and runs on the `pc_sdl2` HAL
  (SDL2 2.32.10 in `D:\temp\toolchain`).
- **Windows exe artifact.** `pc.yml` now builds `spd_pc.exe` on a
  `windows-latest` runner (MSYS2 UCRT64 MinGW-w64, Ninja Release; `6b58298`)
  and publishes it to the `ci-artifacts` orphan branch under `pc-windows/`
  with its complete runtime DLL closure. Pull and play:
  ```bash
  git fetch origin ci-artifacts
  git archive origin/ci-artifacts pc-windows | tar -x
  pc-windows/spd_pc.exe
  ```
  `pc-windows/README.txt` lists the shipped DLLs (SDL2, SDL3, libiconv-2,
  libgcc_s_seh-1, libstdc++-6, libwinpthread-1) and documents Windows 10+
  x86_64; every file must stay next to the exe. SDL2.dll is sdl2-compat over
  SDL3, which is loaded at runtime with `LoadLibrary` and so never appears in
  an import table: SDL3.dll is shipped explicitly (`049bf29`) and the closure
  walk now re-seeds from the final file set until it reaches a fixed point
  (`5d86605`).
  `cmake/spd_pc.cmake` links `SDL2main` before `SDL2` because GNU ld resolves
  static archives left to right and never revisits them (`183964a`). The
  full contract is in `docs/CI.md`.
- **CTest/noexcept history.** The `597260a` run above supersedes the per-wave
  counts that follow. Historical `noexcept` subsets: Wave 21 10/10 at
  `6ac125d`, Wave 22
  9/9 at `3d76fbe` (`actors.wave22_blobs`, `levels.wave22_traps`,
  `buffs.utility_buffs`, `mobs.dm200`, `mobs.necromancer`, `mobs.elemental`,
  `mobs.halls_mobs_a`, `mobs.eye`, `mobs.ripper_spawner`), Wave 23 8/8 at
  `fa000fd` (24.00s: `actors.wave23_blobs`, `buffs.stealth_amok`,
  `levels.wave23_traps`, `mobs.sewer_minibosses`, `mobs.goo`, `mobs.rot_plants`,
  `mobs.statue`, `mobs.mimic`), Wave 24 9/9 at `a59fb59` (37.41s:
  `buffs.wave24_buffs`, `mobs.npc_flock_cone`, `levels.wave24_traps`,
  `actors.wells`, `mobs.mimic_variants`, `mobs.mimic`, `mobs.piranhas`,
  `mobs.bee_pylon`, `levels.wave24_traps_b`), and Wave 25 9/9 at `853a491`
  (10.68s: `items.exotic_scroll`, `items.bomb`, `items.honeypot`,
  `items.scroll_teleportation`, `items.wand_blastwave`,
  `items.wand_fireblast`, `items.wand_lightning`, `levels.chasm_pitfall`,
  `mobs.mob_spawner`), and Wave 26 15/15 at `a6bb51e` (51.89s:
  `dungeon.dungeon_fatal`, `dungeon.level`, `dungeon.level_bundle`,
  `levels.core_traps`, `levels.level_wiring`, `levels.wave23_traps`,
  `levels.wave24_traps`, `levels.wave24_traps_b`, `items.wand_regrowth`,
  `items.wave26_items`, `mobs.dm300`, `mobs.dwarf_king`, `mobs.piranhas`,
  `mobs.yog_dzewa`, `mobs.yog_fist`), and Wave 27 8/8 at `2ade69f` (16.31s:
  `items.wave27_items`, `items.wave27_wands`, `levels.caves_boss_level`,
  `levels.city_boss_level`, `levels.halls_last_levels`,
  `levels.sewer_boss_level`, `levels.wave27_traps`, `mobs.tengu`), Wave 28
  9/9 at `c833d02` (18.57s: `buffs.buff_classes`, `buffs.wave28_buffs_a`,
  `buffs.wave28_buffs_b`, `items.armor_curses`, `items.armor_glyphs`,
  `items.wave28_bombs`, `items.weapon_curses`, `items.weapon_ench_a`,
  `levels.prison_boss_level`), and Wave 29 17/17 at `fd3bcd3` (12.38s: all
  Wave 29 and modified targets).
- **The RP2350 target builds but has no real board behind it yet (pins
  unassigned through Wave 70).** The
  `-DSPD_PICO=ON` build exits 0, but every LCD/touch/SD/I2S/PSRAM pin in
  `src/hal/rp2350/board_pins.h` (included by `boards/spd_rp2350.h`) is
  unassigned (`0xFF`) until the schematic is fixed, and the RP2350 HAL keeps
  the WAV-only audio path while the PC HAL now decodes OGG (Wave 41) and MP3
  (Wave 42). The Pico audio sink is real code now
  (`src/hal/rp2350/pico_i2s.cpp`: PIO I2S transmitter + DMA ring, fed by
  `hal_audio_pump`) but stays a no-op until the I2S pins are assigned. The
  board header applies the pin policy at compile time (all-or-none groups, no
  shared GPIO, LRCK = BCLK + 1) and `docs/RP2350.md` is the bring-up manual.
  Hardware bring-up stays deprioritized; the C++ port is the deliverable.
- Generated artifacts are `--check` clean at the counts above
  (`python tools/gen_source_list.py --check` verified locally; run
  `python tools/verify_all.py` for the full aggregate).
- The source-scanning static checks pass; `check_hash_comments` is clean over
  the tree's C/C++ files, and `python tools/verify_all.py` is the aggregate
  gate for includes, shadowing, alias collision, no-RTTI, unconstrained
  constructors, presets, CMake and the generator tests.

## What is ported (headless core)

| Area | Contents |
| --- | --- |
| Compat | `Bundle` (save layer), `json`, `gzip`, `java_*` shims, `java_format` |
| Utils | `Random`, `Graph`, `Signal`, `SparseArray`, `PathFinder`, `Rect`, `Point`, `BArray`, `Callback` |
| Mechanics | `Ballistica` (Bresenham raycast), `ShadowCaster`, `ConeAOE` |
| Actors | `Actor` scheduler, `Char` + combat/DOT/shield, `Mob` + Rat/Gnoll/Crab/Snake/Albino/Slime/Swarm/CausticSlime/Skeleton/DM100/DM200/DM201/Thief/Guard/Shaman (+`RedShaman`/`BlueShaman`/`PurpleShaman`)/Spinner/Bandit/Bat/Brute/ArmoredBrute/Monk (+`Senior`)/Warlock (+`Degrade`)/Ghoul/Golem/`Elemental` (`FireElemental`, `NewbornFireElemental`, `FrostElemental`, `ShockElemental`, `ChaosElemental`)/Wraith/Necromancer/SpectralNecromancer/Succubus/Scorpio (+`Acidic`)/Eye/RipperDemon/DemonSpawner/Goo/FetidRat/GnollTrickster/GreatCrab/RotLasher/RotHeart/`Statue` (+`ArmoredStatue`)/Mimic (+`GoldenMimic`/`CrystalMimic`)/`TormentedSpirit`/`Piranha` (+`PhantomPiranha`)/`Bee`/`Pylon`/`NPC` (+`Sheep`)/`MobSpawner`/`DM300` (+`DM300$FallingRockBuff`)/`DwarfKing` (+`DKBarrior`/`DKGhoul`/`DKGolem`/`DKMonk`/`DKWarlock`/`KingDamager`/`Summoning`)/`YogFist` (+`BurningFist`/`SoiledFist`/`RottingFist`/`RustedFist`/`BrightFist`/`DarkFist`)/`YogDzewa` (+`YogEye`/`YogRipper`/`YogScorpio`/`Larva`)/`Tengu` (+`BombAbility`/`BombItem`/`FireAbility`/`FireBlob`/`ShockerAbility`/`ShockerBlob`/`ShockerItem`), `Blob` base + 16 concrete blobs (`Fire`, `ToxicGas`, `ParalyticGas`, `Web`, `CorrosiveGas`, `ConfusionGas`, `Freezing`, `SmokeScreen`, `Electricity`, `StormCloud`, `StenchGas`, `Regrowth`, `Blizzard`, `Inferno`, `GooWarn`, `Foliage`), `Hero` core, `Belongings` skeleton |
| Buffs | `Buff`/`FlavourBuff`/`CounterBuff` + ~70 concrete buffs (`docs/BUFFS.md` has the inventory) |
| Hero | `Talent` (160 constants + 32 nested classes), `ArmorAbility` base, `HeroAction`, `HeroClass`/`HeroSubClass`, `initHero()` for all six classes, `QuickSlot`, `SPDSettings` seam |
| Items | `Item`, `Heap`, `EquipableItem`, `KindOfWeapon`, `Weapon`, `Armor`, `Plant`, `Potion`, `Scroll`, `Wand`, `Ring`, `Food`, `Gold`, `KindofMisc`, `Runestone`, `InventoryStone` + generated families, `Bag` + all four bag types, `Artifact`, `MissileWeapon`, wells (`WellWater`, `WaterOfHealth`, `WaterOfAwareness`), `ScrollOfTeleportation`, `Bomb` (+`Fuse`/`ConjuredBomb`/`DoubleBomb`), `Honeypot` (+`ShatteredPot`), combat wands (`WandOfBlastWave`, `WandOfLightning`, `WandOfFireblast`), `WandOfTransfusion`, `WandOfRegrowth` (+`Dewcatcher`/`Seedpod`/`Lotus`), `WandOfCorruption`, `WandOfLivingEarth` (+`RockArmor`/`EarthGuardian`), boss rewards/survival items `TengusMask`/`KingsCrown`/`Amulet`/`Ankh`/`Dewdrop`, quest items `GooBlob`/`MetalShard`, starting gear, all 10 specialized bombs (`items/bombs/`), all 13 armor glyphs, all 8 armor curses, all 10 weapon curses, weapon enchantments batches A+B (all 17, completing `items/weapon/enchantments/`), the elemental beam wands (`WandOfCorrosion`, `WandOfDisintegration`, `WandOfFrost`, `WandOfPrismaticLight`), `WandOfWarding` (+`Ward`/`WardSentry`), `Stylus`, all 5 `items/keys/` and 6 `items/quest/` items, every base `PotionOf*`, `InventoryScroll` + the last 6 `ScrollOf*`, and artifacts A/B (`CapeOfThorns`, `ChaliceOfBlood`, `AlchemistsToolkit`, `EtherealChains`, `HornOfPlenty`, `MasterThievesArmband`, `LloydsBeacon`) |
| Levels | `Level`, `Dungeon` (including `interfloorTeleportAllowed()`), `LevelTransition`, `Terrain`, `Challenges`, `Room` family, all painters, `Patch`, `Generator`, `RegularLevel`, builders, connection rooms, `EntranceRoom`, `SpecialRoom`, `SecretRoom`, `ShopRoom`, `SewerLevel`, `PrisonLevel`, `CavesLevel`, `CityLevel`, `HallsLevel`, `SewerBossLevel` (+`GooBossRoom`/`DiamondGooRoom`/`ThickPillarsGooRoom`/`ThinPillarsGooRoom`/`WalledGooRoom`/`SewerBossEntranceRoom`/`SewerBossExitRoom`), `PrisonBossLevel`, `CavesBossLevel` (+`PylonEnergy`), `CityBossLevel`, `HallsBossLevel`, `LastLevel`, `DeadEndLevel`, `LastShopLevel`, `Chasm` (+`Chasm::Falling`), `Door`, `Trap` base + 33 concrete traps (`AlarmTrap`, `GrippingTrap`, `OozeTrap`, `TeleportationTrap`, `WornDartTrap`, `PoisonDartTrap`, `ToxicTrap`, `BurningTrap`, `FlashingTrap`, `DisintegrationTrap`, `WeakeningTrap`, `BlazingTrap`, `ChillingTrap`, `FrostTrap`, `CorrosionTrap`, `ConfusionTrap`, `ShockingTrap`, `StormTrap`, `RockfallTrap`, `GrimTrap`, `WarpingTrap`, `SummoningTrap`, `CursingTrap`, `DisarmingTrap`, `GatewayTrap`, `GeyserTrap`, `ExplosiveTrap`, `FlockTrap`, `PitfallTrap`, `TenguDartTrap`, `DistortionTrap`, `GnollRockfallTrap`, `GuardianTrap`) |
| Text | `Messages` with baked `.properties` data and a language seam |
| Video | noosa core (`Game`, `Scene`, `Group`, `Camera`, `Visual`, `Image`, `Texture`, `Bitmap`, `Color`, `Renderer`) and input framework |
| PC desktop | `pc_sdl2` SDL2 HAL (`src/hal/pc_sdl2/sdl_hal.cpp`), `src/main_pc.cpp`, `cmake/spd_pc.cmake` (`spd_pc` -> `spd_game_main`) |
| UI & Scenes (Playable Shell) | `Component`, `NinePatch`, `BitmapText` (real 8x8 `pixel_font.png`, 5x7 fallback), `Chrome` (real `interfaces/chrome.png` nine-patches, procedural headless fallback), `Button`, `Window` + the concrete `windows/` classes, `StyledButton`, `RedButton`, `PixelScene` (`Fader`), and the full `scenes/` set (`TitleScene`, `GameScene`, `InterlevelScene`, `HeroSelectScene`, `JournalScene`, `RankingsScene`, `StartScene`, `WelcomeScene`, `NewsScene`, `ChangesScene`, `AboutScene`, `SupporterScene`, `SurfaceScene`, `AlchemyScene`, `AmuletScene`), `GameMain` (`spd_game_main`) |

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
- **Wave 21 - blob seams, blobs #2, traps #3, status buffs, City mobs.**
  All six real `Blob` seams are wired in `levels/Level.cpp`
  (`restoreFromBundle`, `storeInBundle`, `buildFlagMaps`, `updateCellFlags`,
  `destroy` -> `Web::clear`, `occupyCell` -> `Web::affectChar`;
  `tests/levels/test_level_blobs.cpp`). Blobs #2: `CorrosiveGas`,
  `ConfusionGas`, `Freezing`, `SmokeScreen`
  (`tests/actors/test_wave21_blobs.cpp`). Traps #3: `FlashingTrap`,
  `DisintegrationTrap`, `WeakeningTrap`, `BlazingTrap`
  (`tests/levels/test_wave21_traps.cpp`). Status buffs: `Charm`,
  `MagicalSleep`, `Dread` (`BuffIndicator::HEART=21`, `MAGIC_SLEEP=30`;
  `tests/buffs/test_status_buffs.cpp`). Dwarven Metropolis mobs: `Monk`
  (`Monk::Focus`) + `Senior`, `Degrade` (`DEGRADE=48`) + `Warlock`, `Ghoul`
  (`Ghoul::GhoulLifeLink`), `Golem`
  (`tests/mobs/test_{monk,warlock,ghoul,golem}.cpp`).
- **Wave 22 - blobs #3, traps #4, utility buffs, complete region rosters.**
  Blobs #3: `Electricity`, `StormCloud`, `StenchGas`, `Regrowth`
  (`tests/actors/test_wave22_blobs.cpp`). Traps #4: `ChillingTrap`,
  `FrostTrap`, `CorrosionTrap`, `ConfusionTrap`
  (`tests/levels/test_wave22_traps.cpp`). Utility buffs and `DM201` wiring:
  `Light` (`DISTANCE=6`, `BuffIndicator::LIGHT=22`), `Levitation`
  (`BuffIndicator::LEVITATION=1`), `DM201::zap()` live `CorrosiveGas` blob
  seeding, and the `Dungeon::setObserveHookForTest()` seam
  (`tests/buffs/test_utility_buffs.cpp`, `tests/mobs/test_dm200.cpp`).
  **Milestone: all five main dungeon region regular mob rosters are
  complete** (Sewers, Prison, Caves, Dwarven Metropolis, Demon Halls) -
  Prison completed with `Wraith`, `Necromancer` (`NecroSkeleton`) and
  `SpectralNecromancer` (`tests/mobs/test_necromancer.cpp`); Dwarven
  Metropolis completed with the `Elemental` family (`FireElemental`,
  `NewbornFireElemental`, `FrostElemental`, `ShockElemental`,
  `ChaosElemental`; `tests/mobs/test_elemental.cpp`); Demon Halls completed
  with `Succubus`, `Scorpio`, `Acidic`, `Eye`, `RipperDemon` and
  `DemonSpawner` (`tests/mobs/test_{halls_mobs_a,eye,ripper_spawner}.cpp`).
- **Wave 23 - first boss, quest minibosses, blobs #4, stealth buffs, traps
  #5.** **First dungeon boss:** `Goo` (`pumpedUp`/`healInc`, 2-turn telegraph
  charge, water healing, `Ooze` proc, `LockedFloor` integration, `Ballistica`
  pump cancellation; `tests/mobs/test_goo.cpp`). **Sewers & Prison quest
  minibosses and special mobs:** `FetidRat`, `GnollTrickster`, `GreatCrab`
  (`tests/mobs/test_sewer_minibosses.cpp`), `RotLasher` + `RotHeart`
  (`tests/mobs/test_rot_plants.cpp`), `Statue` + `ArmoredStatue`
  (`tests/mobs/test_statue.cpp`), `Mimic` (`tests/mobs/test_mimic.cpp`).
  **Blobs #4 and stealth/amok:** `Blizzard`, `Inferno`, `GooWarn`
  (`tests/actors/test_wave23_blobs.cpp`); `Amok`
  (`BuffIndicator::AMOK=9`), `Shadows` (`SHADOWS=13`), and the `Foliage`
  blob (`tests/buffs/test_stealth_amok.cpp`). **Traps #5 and the level
  seam:** `ShockingTrap`, `StormTrap`, `RockfallTrap` (+
  `Level::asRegularLevel()` / `RegularLevel::asRegularLevel()`
  `-fno-rtti` downcast seam), `GrimTrap`, `WarpingTrap`
  (`tests/levels/test_wave23_traps.cpp`).
- **Wave 24 - wells, NPC/flock mechanics, boss/trap prerequisite buffs,
  special mobs, traps #6/#7.** **Boss/trap prerequisite buffs:**
  `BlobImmunity` (`BuffIndicator::IMMUNITY=25`), `PinCushion`
  (`PINCUSHION=49`), `LifeLink`, `Awareness`
  (`BuffIndicator::HERB_HEALING=19`; `tests/buffs/test_wave24_buffs.cpp`).
  **NPCs, mechanics and the flock trap:** `NPC`, `Sheep`, `FlockTrap`,
  `ConeAOE` (`tests/mobs/test_npc_flock_cone.cpp`). **Traps #6:** `SummoningTrap`,
  `CursingTrap`, `DisarmingTrap` (`tests/levels/test_wave24_traps.cpp`);
  **traps #7:** `GatewayTrap`, `GeyserTrap`, `ExplosiveTrap`
  (`tests/levels/test_wave24_traps_b.cpp`). **Wells:** `WellWater`,
  `WaterOfHealth`, `WaterOfAwareness` (`tests/actors/test_wells.cpp`).
  **Special mobs and miniboss/boss units:** `GoldenMimic`, `CrystalMimic`,
  `TormentedSpirit` (+ the `Mimic` virtual hooks,
  `tests/mobs/test_mimic_variants.cpp`), `Piranha`, `PhantomPiranha`
  (`tests/mobs/test_piranhas.cpp`), `Bee`, `Pylon`
  (`tests/mobs/test_bee_pylon.cpp`).
- **Wave 24 integration notes / follow-up seams.** `Level::occupyCell`'s
  Piranha `dieOnLand` tail and `Level.cpp`'s `SHEEP` dotted name wait for core
  wiring alongside `MobSpawner`, `Chasm` and `ScrollOfTeleportation` (all three
  are now ported and wired as of Wave 26). Pitfalls
  found this wave: `Armor::identify(bool)` hides `Item::identify()`, so call
  `static_cast<Item&>(armor).identify()`; `Poison::attachTo` returns `false` on
  spriteless test chars even while attaching; `MissileWeapon` constructors
  draw unique random `setID` values.
- **Wave 25 - region mob spawner, chasm/pitfall, combat items and wands.**
  **Engine & level features:** `MobSpawner` with the full depth 1-25 region
  rotation tables (`tests/mobs/test_mob_spawner.cpp`; its
  `Level::spawnMob`/`respawnCooldown` seams stay loud stubs until the Wave 26
  core wiring), `Chasm` + `Chasm::Falling` (`levels/features/Chasm.{h,cpp}`;
  the fall-bleed buff, whose alive-hero fall branch still refuses until
  `InterlevelScene` lands), and `PitfallTrap` + `PitfallTrap::DelayedPit`
  (`tests/levels/test_chasm_pitfall.cpp`; 29 traps total). **Utility & combat
  items:** `ScrollOfTeleportation` (plus the `ExoticScroll.cpp`
  `kLinkScrollOfTeleportation` static-archive linkage anchor;
  `tests/items/test_scroll_teleportation.cpp`), `Bomb` +
  `Fuse`/`ConjuredBomb`/`DoubleBomb` (`tests/items/test_bomb.cpp`), and
  `Honeypot` + `ShatteredPot` (`tests/items/test_honeypot.cpp`). **Combat
  wands:** `WandOfBlastWave` (`throwChar`;
  `tests/items/test_wand_blastwave.cpp`), `WandOfLightning` (`arc` chain and
  water bonus; `tests/items/test_wand_lightning.cpp`), and `WandOfFireblast`
  (`ConeAOE` fire tiers; `tests/items/test_wand_fireblast.cpp`).
- **Wave 26 - live level/trap wiring, boss items and wands, bosses #3-#5.**
  **Integration:** `a6bb51e` finishes the Wave 26A/B integration (48 files
  changed, 25 created, +14600/-460 lines across `1884f42..a6bb51e`).
  **Wave 26A - live wiring:** `Door` (`enter`/`leave`) plus the live `Level`
  wiring (`openDoor`/`closeDoor`, `chasm` hero/mob fall, `piranha` water chase,
  `Sheep::occupyCell`, live `MobSpawner::createMob`;
  `tests/levels/test_level_wiring.cpp`, with
  `tests/dungeon/test_dungeon_fatal.cpp` and
  `tests/levels/test_wave24_traps.cpp` updated). Six traps are now live
  (`TeleportationTrap`, `GatewayTrap`, `SummoningTrap`, `DisarmingTrap`,
  `GeyserTrap`, `ExplosiveTrap`) over the ported `ScrollOfTeleportation`,
  `WandOfBlastWave` and `Bomb` (`tests/levels/test_core_traps.cpp`,
  `test_wave23_traps.cpp`, `test_wave24_traps.cpp`, `test_wave24_traps_b.cpp`).
  Boss quest items and wand: `GooBlob`, `MetalShard`, `WandOfTransfusion`
  (`tests/items/test_wave26_items.cpp`). Boss #3 `DM300`
  (+`DM300$FallingRockBuff`: supercharge, gas vent actor, rockfall, blastwave
  slam; `tests/mobs/test_dm300.cpp`).
  **Wave 26B - bosses #4/#5 and `WandOfRegrowth`:** `DwarfKing` (+`DKBarrior`,
  `DKGhoul`, `DKGolem`, `DKMonk`, `DKWarlock`, `KingDamager`, `Summoning`, plus
  virtualized `Char::isImmune` hooks and `Warlock::zap`;
  `tests/mobs/test_dwarf_king.cpp`), `YogFist` (+`BurningFist`, `SoiledFist`,
  `RottingFist`, `RustedFist`, `BrightFist`, `DarkFist`;
  `tests/mobs/test_yog_fist.cpp`), `YogDzewa` (+`YogEye`, `YogRipper`,
  `YogScorpio`, `Larva`; `tests/mobs/test_yog_dzewa.cpp`), and `WandOfRegrowth`
  (+`Dewcatcher`, `Dewcatcher$Seed`, `Seedpod`, `Seedpod$Seed`, `Lotus`;
  `tests/items/test_wand_regrowth.cpp`). Follow-up seams: `DM300::die()`'s
  `MetalShard` drop stays gated behind BossLevels wiring (alongside
  `Goo` -> `GooBlob`), and `DKGhoul::die()` falls back to `Mob::die()` because
  `Ghoul` handles `GhoulLifeLink`.
- **Wave 27 - boss #2, final traps, boss rewards/wands, four more boss
  levels.** **Integration:** `2ade69f` finishes the Wave 27A/B integration (62
  files changed, 60 created, +18267/-180 lines across `026dfa3..2ade69f`).
  **Wave 27A - `Tengu` and the final item batches:** boss #2 `Tengu`
  (+`BombAbility`, `BombItem`, `FireAbility`, `FireBlob`, `ShockerAbility`,
  `ShockerBlob`, `ShockerItem`; `tests/mobs/test_tengu.cpp`), completing all
  **5 main dungeon bosses** (`Goo`, `Tengu`, `DM300`, `DwarfKing`,
  `YogDzewa`). The final 4 traps complete **100% of `levels/traps/`**:
  `TenguDartTrap`, `DistortionTrap`, `GnollRockfallTrap`, `GuardianTrap`
  (+`GuardianTrap$Guardian`; `tests/levels/test_wave27_traps.cpp`). Boss
  rewards and survival items: `TengusMask`, `KingsCrown`, `Amulet`, `Ankh`,
  `Dewdrop` (`tests/items/test_wave27_items.cpp`). Unique wands:
  `WandOfCorruption`, `WandOfLivingEarth` (+`RockArmor`, `EarthGuardian`;
  `tests/items/test_wave27_wands.cpp`).
  **Wave 27B - four more boss levels and the last levels:** `SewerBossLevel`
  + all 7 `levels/rooms/sewerboss/` rooms (`GooBossRoom`, `DiamondGooRoom`,
  `ThickPillarsGooRoom`, `ThinPillarsGooRoom`, `WalledGooRoom`,
  `SewerBossEntranceRoom`, `SewerBossExitRoom`;
  `tests/levels/test_sewer_boss_level.cpp`), `HallsBossLevel`, `LastLevel`,
  `DeadEndLevel` (`tests/levels/test_halls_last_levels.cpp`), `CityBossLevel`,
  `LastShopLevel` (`tests/levels/test_city_boss_level.cpp`), and
  `CavesBossLevel` (+`CavesBossLevel$PylonEnergy` blob;
  `tests/levels/test_caves_boss_level.cpp`). Follow-up seams:
  `PrisonBossLevel`'s dotted lookup and `TengusMask`'s drop wiring wait on
  `PrisonBossLevel` / boss drops wiring.
- **Wave 28 - all five Boss Levels, 18 core buffs, all bombs, all armor
  glyphs/curses, all weapon curses, weapon enchantments A.**
  **Integration:** `c833d02` finishes the Wave 28A/B integration (156 files
  changed, 153 created, +23041/-405 lines across `73dd843..c833d02`).
  **Wave 28A - `PrisonBossLevel`, core buffs and all bombs:**
  `PrisonBossLevel` (`tests/levels/test_prison_boss_level.cpp`), completing
  **all 5 Boss Levels** (`SewerBossLevel`, `PrisonBossLevel`, `CavesBossLevel`,
  `CityBossLevel`, `HallsBossLevel`). Core Buffs Batch A (`actors/buffs/`):
  `Hunger`, `Regeneration`, `WellFed`, `MindVision`, `MagicalSight`, `Drowsy`,
  `MagicImmune`, `ScrollEmpower`, `TimeStasis` (+ `ui/BuffIndicator.h`
  verbatim constants `HUNGER=5`, `STARVATION=6`, `COMBO=17`, `DROWSY=29`;
  `tests/buffs/test_wave28_buffs_a.cpp`). Core Buffs Batch B:
  `ArcaneArmor`, `Barkskin`, `HoldFast`, `FireImbue`, `FrostImbue`,
  `ToxicImbue`, `ArtifactRecharge`, `GreaterHaste`, `EnhancedRings`
  (`tests/buffs/test_wave28_buffs_b.cpp`). All 10 specialized bombs
  (`items/bombs/`): `ArcaneBomb` (`$ArcaneBombFuse`), `Firebomb`,
  `FlashBangBomb`, `FrostBomb`, `HolyBomb`, `Noisemaker` (`$NoisemakerFuse`),
  `RegrowthBomb`, `ShrapnelBomb`, `SmokeBomb`, `WoollyBomb`
  (`tests/items/test_wave28_bombs.cpp`), completing **100% of
  `items/bombs/`**.
  **Wave 28B - armor glyphs/curses and weapon curses/enchantments A:** all 13
  armor glyphs (`items/armor/glyphs/`): `Affection`, `AntiMagic`, `Brimstone`,
  `Camouflage`, `Entanglement`, `Flow` (`$FlowTracker`), `Obfuscation`,
  `Potential`, `Repulsion`, `Stone`, `Swiftness`, `Thorns`, `Viscosity`
  (`$DeferedDamage`, `$ViscosityTracker`; `tests/items/test_armor_glyphs.cpp`),
  completing **100% of `items/armor/glyphs/`**; all 8 armor curses
  (`items/armor/curses/`): `AntiEntropy`, `Bulk`, `Corrosion`, `Displacement`,
  `Metabolism`, `Multiplicity`, `Overgrowth`, `Stench` (+
  `GlyphCurseSupport.h`; `tests/items/test_armor_curses.cpp`), completing
  **100% of `items/armor/curses/`**; all 10 weapon curses
  (`items/weapon/curses/`): `Annoying`, `Dazzling`, `Displacing`, `Explosive`
  (`$ExplosiveCurseBomb`), `Friendly`, `Polarized`, `Pressurized`,
  `Sacrificial`, `Wayward` (`$WaywardBuff`), `Wondrous`
  (`tests/items/test_weapon_curses.cpp`), completing **100% of
  `items/weapon/curses/`**; and Weapon Enchantments Batch A
  (`items/weapon/enchantments/`): `Blazing`, `Chilling`, `Elastic`,
  `Eldritch`, `Grim` (`$GrimTracker`), `Lucky` (`$LuckProc`), `Projecting`,
  `Shocking`, `Vampiric`, `Venomous`, `Vorpal` (`$VorpalTracker`) (+
  `EnchantmentProc.{h,cpp}`; `tests/items/test_weapon_ench_a.cpp`).
- **Wave 29 - last enchantments, all wands, all potions/scrolls, keys/quest
  items, artifacts A/B.** **Integration:** `fd3bcd3` finishes the Wave 29A/B
  integration (127 files changed, 104 created, 2 generated families deleted,
  +22718/-2096 lines across `4e24876..fd3bcd3`).
  **Wave 29A - weapon enchantments B, elemental wands,
  `WandOfWarding`/`Stylus`, keys and quest items:** the remaining 6 weapon
  enchantments `Blocking`, `Blooming`, `Corrupting`, `Crystal`, `Kinetic`,
  `Unstable` (`tests/items/test_weapon_ench_b.cpp`), completing **100% of
  `items/weapon/enchantments/`**; 4 elemental beam wands `WandOfCorrosion`,
  `WandOfDisintegration`, `WandOfFrost`, `WandOfPrismaticLight` (with
  `generated_wands.generated.{h,cpp}` regenerated;
  `tests/items/test_generated_wands.cpp`,
  `tests/items/test_wave29_wands_elem.cpp`); `WandOfWarding` (+`Ward`,
  `WardSentry`, and the `Ward::throwItems()` no-op override) and `Stylus`
  (`tests/items/test_wand_warding_stylus.cpp`); all 5 `items/keys/` (`Key`,
  `IronKey`, `GoldenKey`, `CrystalKey`, `WornKey`) and 6 `items/quest/`
  (`CeremonialCandle`, `CorpseDust` + `$DustGhostSpawner`, `DarkGold`,
  `DwarfToken`, `Embers`, `ImpStatue`)
  (`tests/items/test_keys_quest_items.cpp`).
  **Wave 29B - all potions and scrolls, artifacts A/B:** the 11 remaining
  concrete `items/potions/PotionOf*` (`Experience`, `Frost`, `Haste`,
  `Healing`, `Invisibility`, `Levitation`, `LiquidFlame`, `MindVision`,
  `ParalyticGas`, `Strength`, `ToxicGas`), deleting
  `generated_potions.generated.{h,cpp}`, adding the `ExoticPotion.cpp`
  `kLink*` anchors, and adding `tests/items/test_wave29_potions.cpp` (with
  `HeroClass.cpp`, `Acidic.cpp`, `Necromancer.cpp` and `Warlock.cpp`
  updated); `InventoryScroll` + the remaining 6 concrete
  `items/scrolls/ScrollOf*` (`Lullaby`, `Rage`, `Recharging`, `Retribution`,
  `Terror`, `Transmutation`), deleting
  `generated_scrolls.generated.{h,cpp}`, adding the `ExoticScroll.cpp`
  `kLink*` anchors, and adding `tests/items/test_wave29_scrolls.cpp` (with
  `HeroClass.cpp`, `tests/mobs/test_halls_mobs_a.cpp` and others updated);
  4 artifacts A `CapeOfThorns`, `ChaliceOfBlood`, `AlchemistsToolkit`,
  `EtherealChains` (`tests/items/test_artifacts_a.cpp`) and 3 artifacts B
  `HornOfPlenty`, `MasterThievesArmband`, `LloydsBeacon` plus
  `Dungeon::interfloorTeleportAllowed()` in `Dungeon.cpp`
  (`tests/items/test_artifacts_b.cpp`).
- **Waves 30-36A - content completion and the UI/window shell.** `main` gained
  263 commits between Wave 29 and Wave 37. Wave 36A merged four disjoint
  branches (`05308ae` UI HUD, `8925782`/`c6ffc44` windows A/B, `810d75f`
  scenes + changelist) on a unified base, filling in the HUD widgets, window
  classes and the scene/changelist layer. This document does not enumerate
  Waves 30-35 in detail; the commit history is the record.
- **Wave 36B-Core - core audit and central wiring** (merges `8740dd2`,
  `fa7190e`, `28c9039`). Three disjoint branches audited the remaining core
  Java classes and completed the central wiring in
  `Rooms`/`Generator`/`Dungeon`/`Level`/`MobSpawner` and
  `Hero`/`Char`/`HeroClass`/`Talent`/`Belongings`, then integrated and fixed
  the resulting test/link failures on the playable tree.
- **Wave 37 - playable-shell branches and the PC/Pico HALs** (merges
  `26ef164` scenes flow, `5ccf2e3` UI unify, `7a1f9a7` zero-gaps, `c8eab59`
  HAL; final `000d936`).
  - Scenes flow and UI unification advanced the interactive shell: window
    selectors/slot actions, journal alchemy/notes/badges, hero/ranking
    talent+badge tabs, settings backup, blacksmith reforge/upgrade and
    `WndUseItem` journal wiring (`c7a7faf`), plus remaining Windows wiring
    fixes (`6198913`, `c9e154d`).
  - Zero-gaps: `Level` custom-tilemap save/restore and `setCellToWater`
    (`d275999`), nested `PrisonBossLevel` custom tilemaps (`392d898`), and
    `tests/bundle/test_wave37_registry_parity.cpp`, which pins every registry
    stub to a documented exclusion and every relocated Java class to its C++
    home.
  - The PC SDL2 and RP2350/Pico HALs were completed (merge `c8eab59`),
    followed by the last playable-flow fixes in `MeleeWeapon`, `Item`,
    `Badges` and `Journal` (`000d936`).
- **Wave 38 - playable-loop bridge, real assets/font, audio staging, registry
  completion** (`1f7a00a` + follow-up `3cda179`; CI green 317/317).
  - Playable loop: `GameScene` installs `CellSelector` + the movement key
    listener + `HeroSprite` and pumps a bounded `Actor::processOne()` while the
    hero is ready; `Hero::handle(int)` is ported
    (`CellSelector::requestHeroMove` -> `HeroAction`); `Actor::init()` and
    `Dungeon::observe()` are implemented and `Dungeon::switchLevel()` no longer
    throws (`tests/scenes/test_wave38_playable_loop.cpp`).
  - Assets/font: `pngDecode` handles 1/2/4-bit grey and palette PNGs (all 141
    Java PNGs are decodable), `BitmapCache`'s HAL asset loader is installed at
    boot in `GameMain`, `BitmapText` uses the real 8x8 `pixel_font.png` (5x7
    fallback), and `tools/stage_assets.py` converts JPEG splashes to PNG at
    staging time.
  - Audio: `tools/convert_audio.py` converts OGG music + MP3 SFX to mono
    16-bit 22050 Hz WAV via ffmpeg into the gitignored `assets/audio`;
    `hal_audio_load_sample()` provides a sample bank in both HALs (replacing
    the synthesized tone), `Sample` maps `Assets.Sounds` ids and `WavStream`
    retries `.ogg` as `.wav`. OGG/MP3 are still not decoded at runtime - the
    offline conversion is the path.
  - Registry: the last two real stubs, `Sai$ComboStrikeTracker` and
    `MissileWeapon$UpgradedSetTracker`, are ported, registered and wired; the
    remaining 8 are permanent Java-semantics exclusions (abstract classes / no
    no-arg ctor).
  - Portability/fixes: `HeroSelectScene` uses `std::max<int64_t>` (LP64
    `int64_t` is `long` on some targets and `long long` on others); the POSIX
    `hal_files_list` in `hal_stub` fills `HalDirEntry.size`/`is_dir`; test
    corrections in `test_wave35_hal_platform`, `test_wave38_audio`,
    `test_game_scene` and `test_wave37_playable_flow`.
- **Wave 39 - real sprite/UI atlases, save-load stack, hero powers**
  (`909c0a4`; fixes `2bdc6c3`).
  - Sprites: `TextureCache.get` on the HAL loader; `CharSprite.sheet()` with
    the real Java sheet geometry across 86 sprite classes; `HeroSprite` class
    sheets + tiers/avatar; `Mob::sprite()` registry switch (113 names); effects
    sheets; `ItemSpriteSheet::initFromAssets` wired in `GameMain`.
  - UI/windows: 19 atlases wired through `Texture::get` with headless
    fallbacks; `WndTextInput`, `WndOptions` info rows, `WndQuickBag`,
    `WndClericSpells`, `WndHeroInfo` talents, `WndInfoMob` buffs,
    `WndGame`/`WndRanking`/`InterlevelScene` switches,
    `InventoryPane`/`CustomNoteButton`/`ItemJournalButton` interactions; named
    sound ids.
  - Save/load: real `Dungeon` `saveGame`/`saveLevel`/`saveAll`/`loadGame`/
    `loadLevel`/`deleteGame`/`preview`; `GamesInProgress` and `Rankings`
    file-backed; `InterlevelScene` descend/ascend/fall/return with error
    surfacing; `GameScene` fog; `HeroSelectScene` challenges/dailies;
    Start/Rankings/Alchemy/Amulet scenes.
  - Hero powers: 13 cleric spells wired, Judgement/Flash/DivineIntervention/
    BeamingRay/GuidingLight/HolyLance/Smite/Sunray; armor charge completion
    for warrior/mage/cleric/huntress/rogue/duelist abilities + Ratmogrify;
    `Hero::heroDamageIntRange`; 14 talent `tintIcon` overrides, FOCUSED_MEAL,
    SUCKER_PUNCH; 13 buffs' `tintIcon`.
  - Tests: `test_wave39_sprites` (69), `test_wave39_ui_windows`,
    `test_wave39_save_load` (47), `test_wave39_hero_powers` (~90); updated
    cleric/talent/wave36 windows tests.
- **Wave 40 - level save completeness, item handlers/rankings, hero targeting,
  render completion** (`277acf0`; fixes `79cafea`, `2f08e64`, `66b30e6`,
  `3fba73a`).
  - Levels: `Level` mobs/heaps/traps/plants/respawner serialization,
    `findPrizeItem`, hero FOV branch, `levelExplorePercent`, `RegularLevel`
    item creation, `Dungeon::switchLevel` trailing `saveAll` + observe via
    `updateFieldOfView` + identification init/save wiring.
  - Items/meta: real Scroll/Potion/Ring `ItemStatusHandler` save/restore,
    `Item` quickslotpos + `detachAll`, `Rankings` submit/calculateScore/
    save-loadGameData (EscapeCrystal).
  - Hero: `ElementalStrike` all enchantment/curse effect helpers,
    `ArmorAbility` targeting through `GameScene::selectCell`,
    `WndItemtypeSelect` + form spells, `Stasis` desc.
  - Render: Guardian/NecroSkeleton/AfterImage sprites + Mob registry/
    `newSprite` + `BossHealthBar` skull, real Window shadow, `GradientTexture`
    for Archs/TitleBackground, sprite state poses, Emitter seams.
  - Tests: `test_wave40_level_save` (39), `test_wave40_item_save` (75),
    `test_wave40_hero_targeting`, `test_wave40_render` (93).
- **Wave 41 - real Chrome nine-patch, trap painter, OGG decode, blend modes,
  gameplay seams** (`5294282`).
  - Chrome: all 16 types use Java's exact `chrome.png` slices/margins with the
    procedural headless fallback; `RegularPainter::paintTraps` fully ported
    (weighted trap selection, reveal, `setTrap`); `MiningLevelPainter`
    DarkGold counting.
  - Audio: `stb_vorbis` v1.22 vendored via the `spd_stb_vorbis` include target;
    OGG sniffing + streaming (loop-optimized) on PC, original OGG preferred
    over staged WAV; RP2350 keeps WAV-only with the measured memory rationale;
    the sample bank accepts OGG or WAV.
  - Noosa/effects: Renderer Normal/Light blend modes; `Gizmo::revive` virtual
    + real `Emitter::revive`; light-mode effects honored; `BadgeBanner`
    highlight + badge sound.
  - Gameplay: `Artifact::transferUpgrade` consumed by SpiritForm and
    ScrollOfTransmutation; `Char::attack` used by the ElementalStrike cone;
    `Crystal::repair(null)`; `RingOfWealth::genConsumableDrop` ->
    `Lucky::genLoot`; `AllyBuff::affectAndLoot`; `WndItemConfirm`/
    `WndUseTrinity` + Trinity form accessors and activation;
    `HeroIcon(ActionIndicator/ClericSpell)`.
  - Tests: `test_wave41_chrome` (453), `test_wave41_ogg` (64),
    `test_wave41_particles`, `test_wave41_gameplay_seams`; painters fatal/
    README and the wave40 level-save test updated.
- **Wave 42 - live scene sprites, MP3 decode, hero tails, world tails**
  (`9b031b3`; fixes `87c14a6`, `bfd533d`).
  - Scenes/sprites: `GameScene` owns hero+mob sprites (reconciled/sorted per
    frame), emoicon group, `effect()`/`emoIcon()`, FOV-driven visibility,
    bounded emitter pools; `CharSprite` emitter borrow + full state tails;
    `GhostSprite` die emitters; CharSprite-dependent effects (`EmoIcon`,
    `ShieldHalo`, `TorchHalo`, `IceBlock`, `DarkBlock`, `GlowBlock`)
    implemented.
  - Audio: `dr_mp3` v0.7.3 vendored via the `spd_dr_mp3` include target; MP3
    magic sniffing, sample-bank and streaming music decode, OGG > MP3 > WAV
    asset preference; the sample bank resolves originals first.
  - Hero: `Hero::attack` override with tracker cleanup tails and the virtual
    `Char::attack` entry; `Weapon::Enchantment::rare()`; Trinity use-text/
    charge math and `WndUseTrinity` click bodies; `Artifact::resetForTrinity`;
    `HeroSubClass::icon()` + 17 ability `icon()` overrides; `WndItemConfirm`
    full Java `getText`.
  - World: City/Prison/Caves/Halls trap tables; `Mob::rollToDropLoot` tail
    (stolen gate, heap drop, Ring of Wealth, Lucky, Soul Eater); real Bones
    file IO; `WndJournal` scene tabs wired into `JournalScene`; the DriedRose
    guard closed.
  - Tests: `test_wave42_scene_sprites`, `test_wave42_mp3` (33),
    `test_wave42_hero_tails`, `test_wave42_world_tails` (104); region-level
    and wave41 seam tests updated.
- **Wave 43 - char sprite back-reference, scene groups, mob tails, hero
  forms, triangle primitives** (`27f4ec1`; fixes `37d8f44`).
  - Char/Scene: `Char::move`/`moveSprite` sprite branches ported, the sprite
    back-reference restored for hero and mobs, `Char::die` -> `sprite.die()`;
    `GameScene` gains ripples/gases/statuses/healthIndicators groups,
    `add(Blob/Heap/Mob)`, a FloatingText provider and Ghoul life-link
    visibility; `CharSprite` link/showStatus/burst/die are now real.
  - Mobs: live-hero `lootChance` (Wealth, BountyHunter/Preparation,
    ShardOfOblivion), a session sprite pool keyed by mob with destruction
    cleanup, Ghoul life-link visibility.
  - Hero: MindForm targetSelector (wand/thrown `onSelect`/prompt), BodyForm
    enchant/glyph, `ArmorAbility::icon` base (`HeroIcon::NONE`), form icons
    and `AscendBuff` fx.
  - Renderer: an allocation-free indexed triangle rasteriser sharing the quad
    blend/RGB565 path; Flare rays and CircleArc submit real geometry.
  - Tests: `test_wave43_char_sprite`, `test_wave43_mob_tails`,
    `test_wave43_hero_forms`, `test_wave43_triangles` (91); the wave42 sprite
    test and talent fatal updated.
- **Wave 44 - mob sprite tails, hero death/targeting paths, render fidelity,
  UI seams** (`73abc3c`; fixes `de2d30f`, `8e533d1`).
  - Mobs/Char: the stealth movement shadow with fade reuse, the `MobSprite`
    identity stand-in, `Char::die`'s `MobSprite::fall` tail, the `doAttack`
    animation branch, the `GameScene` spells group + `SpellSprite` recycling,
    and `Enchanting::showGlow`.
  - Hero/items: `Item`/`Wand` `targetingPos` + `throwPos`/`throwSound`,
    `Levitation::detachesWithinDelay`, `ArtifactBuff::isCursed`,
    `RoundShield`'s guard verb, the toolkit curse, the blessed-ankh revive and
    `reallyDie` reveal/bones/scatter path, and the skeleton-key and
    talisman-search curses.
  - Renderer: `brightnessMulti` applied in `Visual::lighting` (quad and
    triangle paths), the `Texture` filter API with bilinear sampling
    (gradient textures marked LINEAR), typed `Group::recycle<T>()` and
    `Wound` reuse, the `MagicMissile::boltFromChar` destination, and
    `Beam`/`Lightning` verified.
  - UI/windows: `Button` `hoverText`/`secondaryTooltipAction` virtual,
    `Toolbar`/indicators wired, `WndInfoSubclass`/`WndInfoArmorAbility` talent
    panes, the real `IconTitle` notification, `WndJournal` lore grid +
    bestiary counters, `GLog` wiring, and the `WndGameInProgress`/
    `WndKeyBindings` paths.
  - Tests: `test_wave44_mob_sprite_tails` (55),
    `test_wave44_hero_item_tails`, `test_wave44_render_fidelity` (39),
    `test_wave44_ui_seams`.
- **Wave 45 - death tails, UI hooks, end-to-end run flow, effects, RNG-order
  determinism** (`77c9db8`; fixes `7c35763`, `597260a`).
  - Hero/combat: the `Char` `hitSound`/`blockSound` virtuals wired into
    `attack()`, the real `KindOfWeapon::hitSound`, hero hit/block sounds, the
    unblessed-ankh `WndResurrect` path (+ `Marked` detach), the `reallyDie`
    DEATH sample + `deleteGame`, and `WndResurrect::instance` as a strong
    `Ref` (`tests/hero/test_wave45_death_tails.cpp`).
  - UI: `GameScene` cancel/toggleInvPane/selectCell/examineCell/
    centerNextWndOnInvPane/endIntro/show offsets, `Toolbar` hidden buttons +
    informer + radial flows, `Belongings::getBags` + `WndBag` tabs,
    `InventoryPane` centring/`handleCell`, `MenuPane` intro hide,
    `KeyBindings::getKeyName` and the large `StatusPane`
    (`tests/scenes/test_wave45_ui_hooks.cpp`).
  - Flow: real `ExitButton` in `StartScene`/`RankingsScene`, the
    `HeroSelectScene` seed input + `WndHeroInfo` + victory congrats,
    `InterlevelScene` `WndError`/`GameLog`, the `WndGame` fade, and
    `Dungeon::init` installing the hero-char provider and initialising the
    selected class; the full-run test covers start -> play -> descend -> save
    -> continue -> return -> death -> rankings
    (`tests/scenes/test_wave45_full_run.cpp`).
  - Effects: real `Pushing`/`Swap`/`Surprise`/`Transmuting`, halos derived
    from `noosa::Halo`, `Effects`/`BadgeBanner` atlas defaults
    (`tests/ui/test_wave45_effects.cpp`).
  - Determinism: `Patch::generate` and 29 other sites (Paralysis,
    MagicMissile, Speck, Splash, 12 particle classes, Emitter,
    InterlevelScene) now sequence multi-draw `Random` expressions
    left-to-right like Java, fixing the gcc-vs-clang painters golden
    divergence.
- **Wave 46 - transitions, pause/game over, item glow, hero tier/doom,
  window tails** (`46b0963`; fixes `c864f9f`, `cecef20`, `3c5b83b`; 44 files,
  +3202/-252 in the main commit).
  - Transitions: real `Level::activateTransition`/`beforeTransition` (locked
    gate, `InterlevelScene` mode, buff detach, partial-turn spending),
    `Dungeon::fail`/`win` with rankings submit, `GameScene::onPause`
    quicksave and the game-over banner/buttons, and dead-hero resume.
  - Items/effects: the `Item::glowing()` registry (Embers, VaultBeacon,
    blessed Ankh, lit Bomb, wand resin), the `ItemSprite` glow view/copy and
    `Enchanting::show`.
  - Hero/UI: `Hero::tier()`, public `canSelfTrample`, the `Hero::Doom`
    interface with Burning/Poison/Corrosion/Hunger/ToxicGas/Chasm onDeath
    wired into die/reallyDie, `StatusPane` avatar refresh and the gameOver
    call.
  - Windows: the right-click examine menu, `flashForDocument` and the tag
    strip layout/wiring, `WndJournal` catalog access and equipment/
    consumable grids, Toolbar trample and the settings flip/brightness hooks.
  - Tests: `test_wave46_transitions`, `test_wave46_item_glow`,
    `test_wave46_hero_hud`, `test_wave46_window_tails`.
- **Wave 47 hive-swarm harvest - Pico I2S/audio ring, RGB565 bake, compat
  hardening, noosa coverage, RNG-order gate** (`2112eaf`, merged at
  `b90cf39`; sub-commits `dae9a17` compat, `7fc1ab8`/`9d818ff` RNG, `ae57fe7`
  noosa, `2907875`/`07082c2`/`c0720a9` Pico).
  - Pico: the real I2S output sink (`src/hal/rp2350/pico_i2s.cpp`, PIO
    transmitter + DMA ring) fed by `hal_audio_pump`, host-modelled by
    `test_pico_i2s_program` and `test_pico_audio_ring`; the real RP2350
    backend is now host-tested (`test_pico_host_{audio,input,storage}`) and
    the RGB565 bake index is committed (`assets/rgb565_manifest.json`,
    `src/compat/rgb565_manifest.h`, pinned by `test_rgb565_manifest`).
  - Assets: `tools/bake_rgb565.py` + `tools/test_bake_rgb565.py` bake the
    staged art into the RP2350's native RGB565 blob with the committed
    indexes; `docs/ASSETS.md` documents format, rounding and `--check`.
  - Compat: Bundle/json/gzip/java shim hardening with the
    `test_bundle_edges`, `test_gzip_json` and `test_java_shims` suites.
  - Noosa: Java's `Math.round` in `MovieClip::Animation::clone`, plus camera/
    input/`CameraScrollTweener`/completion-listener coverage
    (`test_tweeners_movieclip`, `test_wave47_input_camera`).
  - Determinism: `tools/check_rng_order.py` (20 fixtures in
    `tools/test_check_rng_order.py`) flags two `Random` draws in one
    unsequenced full-expression; the last multi-draw sites in `Random.cpp`
    are sequenced left-to-right like Java, `docs/DETERMINISM.md` states the
    policy, and the checker is wired into `verify_all`, the CI workflows and
    `tools/test_checkers_bite.py`.
- **Wave 48 - effect call sites, weapon tail trackers, victory/badges entry,
  Doom/keys** (`be35e86`; four lanes A-D).
  - Effects (lane A): `Mob::defenseProc` spawns the real `Surprise`/`Wound`
    effect classes (Wound keeps Java's null-sprite guard headless);
    `ItemSprite::view` adopts `Item::emitter()` and erases the old emitter on
    a re-view; `ScrollingGridPane::GridItem` copies `ItemSprite` icons typed
    so the glow survives without RTTI
    (`tests/ui/test_wave48_effect_sites.cpp`).
  - Weapons (lane B): the `Sickle$HarvestBleedTracker` and
    `Kinetic$KineticTracker`/`$ConservedDamage` tail trackers, FloatingText's
    Statue weapon source, `TargetHealthIndicator`'s rounded-up fraction and
    `Explosive`'s pulse periods
    (`tests/items/test_wave48_weapon_tails.cpp`).
  - Victory (lane C): headless-safe `Badges::displayBadge`,
    `Amulet::execute(END)` entering `AmuletScene` with the afterCreate
    callback (`validateVictory`/`validateChampion`, `saveAll`, `saveGlobal`),
    `PixelScene::showBadge` banners, `Belongings::bundleRestoring`, and
    `WndRanking`'s ItemsTab quickslot row + EscapeCrystal vault button
    (`tests/scenes/test_wave48_victory_entry.cpp`).
  - Doom/keys (lane D): the `Doom` buff (+67% incoming damage,
    `BuffIndicator::CORRUPT`), Hero's recorded death cause driving `Hero::Doom`
    `onDeath` exactly once, and `GameScene`'s journal key display / pickup
    through `MenuPane` (`tests/actors/test_wave48_doom.cpp`).
- **Wave 49 - quickslot restore, combat proc tails, Trinity flow, rankings
  tier** (`37ac6f1`; four lanes A-D).
  - Quickslots (lane A): `Item::restoreFromBundle` stashes a saved
    "quickslotpos" while `Belongings::bundleRestoring`, and
    `Belongings::restoreFromBundle` applies it through
    `Dungeon::quickslot.setSlot()` after the backpack and the six equipped
    slots adopt their items (the registry restores an item before any `Ref`
    owns it). `Dungeon::loadGame` resets the quickslot and restores
    placeholders before the hero, so a saved real item replaces a used-up
    stack's placeholder; `WndJournal::badgesTabGlobal` forwards the badge
    tab's local/global toggle
    (`tests/scenes/test_wave49_quickslot_restore.cpp`).
  - Combat proc tails (lane B): `Mob::defenseProc`'s surprise tail
    (sneak-attack counter, `Badges::validateRogueUnlock`, the `HIT_STRONG`
    sample - delayed 0.125s for a SpiritArrow, which also credits the thrown
    attack), the `SHIELD_OF_LIGHT` clause of `Char::defenseProc` with the
    `TargetHealthIndicator` singleton, `Sickle::harvestAbility` through
    `Hero::attack`, the per-item `emitter()` overrides (Tengu's bomb/shocker
    items, SpiritBow's SpiritArrow) and `Weapon`'s encumbrance hero factors
    (`tests/mobs/test_wave49_proc_tails.cpp`).
  - Trinity (lane C): `Trinity::activate` and the BODY/MIND/SPIRIT buttons -
    body enchantment, mind targeting, spirit ring - plus the Body Form round
    trip through `WndItemtypeSelect`/`WndItemConfirm`
    (`tests/hero/test_wave49_trinity_flow.cpp`).
  - Rankings (lane D): `Rankings::submit` pins `Record::armorTier` from
    `Hero::tier()` at submit time (ClassArmor counts as 6)
    (`tests/dungeon/test_wave49_rankings_tier.cpp`).
- **Wave 50 - weapon info tails, melee ability hooks, item extras, docs
  sweep** (`7b202fe`; fix `f139dde`; 42 files, +2433/-611 in the main commit).
  - Weapons/armor: `KindOfWeapon`/`MeleeWeapon` `damageRoll(Hero)`,
    `Weapon::reachFactor`/`hasEnchant`,
    `Enchantment::genericProcChanceMultiplier`, `MeleeWeapon::info` and
    `Armor::speedFactor`/`info` - every source of those methods ported
    (`tests/items/test_wave50_weapon_info.cpp`).
  - Melee hooks: `beforeAbilityUsed`/`afterAbilityUsed`/`onAbilityKill` are
    real (ability weapon borrow, Charger, Barrier, trackers, Greater Haste);
    `Sickle` harvest and `Sai` combo strike run through them; the last id-0
    sounds (`Sai` HIT_STRONG, `MissileWeapon` ITEM) migrated to named
    `Assets::Sounds` ids (`tests/items/test_wave50_melee_abilities.cpp`).
  - Items: read-only `Item::image()`, `MagesStaff`/`CeremonialCandle`
    emitters, `HeroDisguise` avatar roll/restore + icon and `WndUseTrinity`
    button icons (`tests/items/test_wave50_item_extras.cpp`; `test_item.cpp`
    restructured, the wave47/48/49 tests reconciled).
  - Docs: this file through Wave 49 at `37ac6f1`, the BUFFS status note, the
    README playable state and the named stale comments.
  - Fix `f139dde`: `BuffIndicator::DISGUISE` is a real constant now, so
    `tests/buffs/test_wave32_buffs.cpp` asserts it instead of the old
    placeholder.
- **Wave 51 - proc completions, staff particles, disguise avatar, quickslot
  display** (`c1dd6f9`; four lanes A-D).
  - Proc paths (lane A): `Weapon::Enchantment::genericProcChanceMultiplier`
    reads `RunicBlade::RunicSlashTracker::boost` (now exposed from
    `RunicBlade.h`) and detaches the tracker exactly like Java;
    `EnchantmentProc::enchantProcChanceMultiplier` delegates instead of
    refusing; `Armor::Glyph::genericProcChanceMultiplier` gained the Aura of
    Protection source (hero alignment, aura buff, distance <= 2, talent
    scaling); and `Armor::evasionFactor`'s Hero branch is real
    (1.5^encumbrance, the Momentum lookup, the augment tail)
    (`tests/items/test_wave51_proc.cpp`).
  - Staff/avatar (lane B): `Wand::staffFx(MagesStaff::StaffParticle&)` and
    the `MagesStaff::StaffParticle`/factory - the emitter pours at 0.1f and
    the factory's light-mode blacklist covers five wands - plus
    `HeroSprite::avatar(Hero&)` consulting `HeroDisguise`'s saved disguise
    class, `HeroDisguise::updateAvatar(StatusPane&)` refreshing the HUD (the
    one-line `GameScene` hook stays documented in `HeroDisguise.cpp`), and
    `WndUseTrinity`'s BODY icon copying the equipped image through
    `Item::setImage` (`tests/ui/test_wave51_staff_avatar.cpp`).
  - Quickslot display (lane C): `Item::setImage`, `Item::detach`
    converting a stackable quantity-1 item to its `Dungeon::quickslot`
    placeholder before detaching, `GameScene::updateItemDisplays` consumed at
    the top of `GameScene::update` before the hero guard, and a real
    `Item::updateQuickslot()` called from the upgrade/identify/detach paths;
    placeholders round-trip through the save bundle
    (`tests/hero/test_wave51_quickslot.cpp`).
  - Docs (lane D): this file through Wave 50 at `f139dde` and the named stale
    comments.
- **Wave 52 - cast/evoke/proc, wand staff fx, glyph tails** (`e5355a5`; three
  lanes A-C plus the docs sweep D).
  - Cast/proc (lane A): `Item::cast` (backpack detach, heap drop, cast-delay
    turn spend, the Improvised Projectiles blindness/cooldown/HIT sample) and
    `Item::evoke` (the hero emitter's EVOKE burst, headless no-op without a
    sprite); `Weapon::proc`'s full body (MagicImmune gate, BodyForm trinity
    enchantment, HolyWeapon branch, Smite bonus, missile-weapon ID handoff and
    the ID-progress tail); and `Hero::attackProc`'s HolyWeapon branch (2
    damage, 6 as a Paladin) (`tests/items/test_wave52_cast_proc.cpp`).
  - Wand fx (lane B): real `staffFx(MagesStaff::StaffParticle&)` overrides in
    12 concrete wands, removing the parameterless hiding (each with Java's own
    particle styling); `MagesStaff::ItemSelector`,
    the named port of Java's anonymous `WndBag.ItemSelector` (prompt,
    MagicalHolster preferred bag, Wand-only filter, the WndOptions confirm and
    `applyWand`); and `RunicBlade::duelistAbility` (attaches
    `RunicSlashTracker` with `boost = 3 + 0.5*buffedLvl()`, attacks with
    infinite accuracy, detaches and returns the ability weapon)
    (`tests/items/test_wave52_wand_fx.cpp`).
  - Glyph tails (lane C): `Stone::testingEvasion` and the
    `Armor::evasionFactor` Stone branch (evasion forced to 0 unless Stone is
    measuring it), `GlyphCurseSupport::procChanceMultiplier` delegating to
    `Armor::Glyph::genericProcChanceMultiplier`, and the stale glyph/curses
    header notes corrected (`tests/items/test_wave52_glyph_tails.cpp`).
  - Docs (lane D): this file through Wave 51 at `c1dd6f9` and the named stale
    comments.
- **Wave 53 - throw path, identify tails, gameplay soak, runner-disk CI fix**
  (`badba95`; three lanes A-C plus the docs/CI lane D).
  - Throw path (lane A): `Item`'s static `thrower` listener (the
    `CellSelector.Listener` prompt and Java's null-target rejection) and
    `Item::doThrow` -> `GameScene::selectCell(thrower)`; `MissileSprite`'s
    real flight (centre-adjusted source/destination, the distance/SPEED
    interval, the dart + crossbow 3x speed branch, and onComplete's kill +
    callback) (`tests/items/test_wave53_throw.cpp`).
  - Identify tails (lane B): `Item::identify(bool)` (a live hero records the
    item class in Catalog and Statistics; the known flags are set either
    way), `Weapon::identify(bool)` (an attached enchantment is recorded and a
    curse's name revealed) and `Armor::identify(bool)` (the glyph)
    (`tests/items/test_wave53_identify.cpp`).
  - Gameplay soak (lane C): `tests/scenes/test_wave53_soak.cpp` plays a
    deterministic run for hundreds of real actor turns - walk, search, rest,
    fight, inventory/identify/quickslot/heap, descend through
    `InterlevelScene`, `saveAll` + CONTINUE, a scripted death and a fresh-run
    win record - printing `[soak]` markers so a CI abort names its step. It
    documents its seams: pickup/execute are still loud stubs,
    `Mob::destroy()` refuses an ENEMY death beside a live hero, and
    `Level::spawnMob()` is a stub.
  - CI (lane D): the Debug noexcept leg's 384 test executables had filled the
    ubuntu runner's disk (the final links died with `No space left on device`
    while the other legs passed), so `pc.yml` now removes preinstalled SDKs
    (dotnet, Android, ghc, CodeQL) and prunes docker images before installing
    its toolchain (`docs/CI.md`).
- **Wave 54 - pickup/throw/drop, collect/known tails, mob lifecycle, armor
  proc** (`e724626`; three lanes A-C plus the docs lane D).
  - Pickup/throw/drop (lane A): `Item::doPickUp` both overloads (hero hand,
    collect into the backpack, the ITEM sample and
    `spendAndNext(pickupDelay())`), the `EquipableItem` pickup half
    (guide-page flash), the `MissileWeapon::doThrow`, `Potion::doThrow` and
    `Brew::doThrow` tails, and `Item::execute`'s THROW/DROP gates with
    `Item::doDrop` (`tests/items/test_wave54_pickup.cpp`; the
    `GameScene::pickUp` toolbar animation stays a named TODO in `Item.cpp`).
  - Collect/known tails (lane B): the Catalog/Statistics halves of
    `Item::collect`, `Weapon::collect`/`enchant`, `Armor::collect`,
    `Potion::setKnown` and `Scroll::setKnown`; a real
    `Bag::restoreFromBundle` (contents rebuilt through `collect`, Java's
    force-add fallback when the bag is full) and `EscapeCrystal`'s vault
    belongings store/restore (`tests/items/test_wave54_collect.cpp`).
  - Mob lifecycle (lane C): the real `Mob::destroy()` body (level removal, the
    MindVision reveal and the ENEMY tail: Statistics, Badges, Bestiary,
    AscensionChallenge, `Hero::earnExp`, vault ring-ID progress, Monk energy),
    the real `Level::spawnMob()` (respawn tables, champion roll, cell choice,
    `GameScene::add`) and `Armor::proc`
    (`tests/actors/test_wave54_mob_lifecycle.cpp`).
  - Docs (lane D): this file through Wave 53 at `badba95` and the named stale
    comments.
- **Wave 55 - pickup animation, boss drops, doom causes, RP2350 board layer**
  (`7397dc4`).
  - Pickup (lane A): `GameScene::pickUp` with the toolbar's flying-item
    `Toolbar::PickedUpItem` - the start anchor from the picked cell's raised
    tile centre through the main/ui cameras, the end anchor at the inventory
    button, and the 0.5 s interpolation (`sqrt(p)` scaling, hide and
    deactivate when the clock ends) - started by `Item::doPickUp` (the Wave 54
    TODO is gone) (`tests/scenes/test_wave55_pickup_anim.cpp`).
  - Boss drops and death cause (lane B): `Goo::die` drops the depth's
    `WornKey` and 2-4 `GooBlob`s, `DM300::die` drops 2-4 `MetalShard`s,
    `Tengu::die` drops the `TengusMask` only when the hero has no subclass,
    `DwarfKing::die` dumps the throne heap one row below and drops the
    `KingsCrown` into it, and `PrisonBossLevel::createItems` places its
    `IronKey(10)`; `Hero::die(const Char::DamageSource&)` carries an explicit
    cause into Java's `cause instanceof Hero.Doom` test-and-call exactly once
    (`tests/mobs/test_wave55_boss_drops.cpp`). The bones-remains branch stays
    a documented TODO seam in the five boss levels.
  - RP2350 board layer: `src/hal/rp2350/board_pins.h` holds the pin table,
    the `0xFF` sentinel policy, the group helpers and constexpr checks, and
    `boards/spd_rp2350.h` applies them at compile time (all-or-none groups,
    no shared GPIO, pin range, SPI instance, LRCK = BCLK + 1); the host test
    pins the same rules (`tests/hal/test_wave55_pico_board.cpp`), and
    `docs/RP2350.md` is the bring-up manual (pin policy, schematic worksheet,
    bring-up order, memory budget).
- **Wave 56 - consumable use, weapon/wand tails with death causes, level
  tails, registry anchors** (`b3eb83e`; three lanes A-C plus the docs lane D,
  then the fixes `8951c2c`, `db18746`, `5f028f7`, `b2ac31f`).
  - Consumables (lane A): `Potion::drink`, `shatter` and
    `splashColor`/`splash` are real (backpack detach, turn spend, the
    DRINK/SHATTER samples, Fire clearing, ally Burning/Ooze detach, the Splash
    particles), `Potion::execute`'s CHOOSE/harmful-drink branches and
    `onThrow`'s Catalog/talent tail are wired, and `InventoryScroll::doRead`
    is real, so `ScrollOfIdentify` derives from it exactly like Java
    (`tests/items/test_wave56_consumables.cpp`). `PotionOfPurity::shatter`'s
    blob sweep stays a documented TODO.
  - Weapons/wands and death causes (lane B): `Weapon::random()`,
    `Weapon::enchant(...)`/`enchant()`, the Enchantment content factories,
    `Wand::buffedLvl()` and the true/false upgrade tails are real, and
    `Char::die` gained the `DamageSource` cause token (`deathCause()`) so a
    Chasm death skips the sprite block like Java while a subclass override
    can reproduce Java's cause tests
    (`tests/items/test_wave56_weapon_wand_tails.cpp`).
  - Level tails (lane C): the bones-remains drop in all five Boss Levels, the
    `MetalShard`/`GooBlob` drops of `DM201`/`CausticSlime`, `SacrificeRoom`'s
    prize and `Level::occupyCell`'s SacrificialFire Marked branch
    (`tests/levels/test_wave56_level_tails.cpp`; the boss-level suites now set
    FileUtils' default root).
  - Registry anchors (fixes `5f028f7`, `db18746`, `b2ac31f`): every
    `SPD_REGISTER_CLASS` TU carries a weak `ClassAnchor<hash>`
    (`src/compat/Bundle.h`) that the generated registry
    (`tools/gen_class_registry.py`) references through `extern template`, so
    the linker must keep every hand-registration TU; the
    enchantment/curse/glyph families instantiated by name from random tables
    keep strong never-invoked factories in `test_wave56_level_tails.cpp`
    (`docs/SAVES.md`).
  - CI (`b3eb83e`): the Debug noexcept leg links with `-Wl,--strip-debug` so
    the 393 test executables fit the runner disk (`docs/CI.md`).
- **Wave 57 - wand tails, consumable selectors and scroll tails, hero tier
  film** (`fc16c70`; three lanes A-C plus the docs lane D, then the immunity
  test fix, CI green at `e25360c`).
  - Wands (lane A): `Wand::onZap(const Ballistica&)` is Java's signature now,
    threaded through the base, `Wand::PlaceHolder` and all 13 concrete wand
    overrides (each duplicated no-arg refusal body is gone); `Wand::Charger`
    gained its `-fno-rtti` class identity
    (`javaClassName`/`isInstanceOf`/`messageClass`); `Wand::wandProc`
    (Arcane Vision, Warlock `SoulMark`, Priest `Illuminated`, Searing Light,
    Sunray), `DamageWand::damageRoll(int)` and
    `WandOfMagicMissile::onZap`/`onHit` are real; `WandOfWarding`'s charger
    budget uses Java's `buffs(Wand.Charger.class)` loop and
    `CursedWand`'s `RandomWand::effect` calls `wand_->onZap(bolt)`
    (`tests/items/test_wave57_wand_tails.cpp`).
  - Consumables (lane B): `BlobImmunity::immunities()` (a fresh set copy)
    with every blob Java names (17, now including `MagicalFireRoom$EternalFire`,
    `Tengu$FireAbility$FireBlob` and `VaultFlameTraps`) feeds
    `PotionOfPurity::shatter`'s distance-map sweep; the `PotionOfMastery`,
    `PotionOfDivineInspiration` and `PotionOfDragonsBreath` drink selectors
    are real; and the scroll tails: `ScrollOfUpgrade` now derives from the
    real `InventoryScroll` (the `WndUpgrade` selector,
    `reShowSelector`/`getSelector`, Degrade detach), `ScrollOfRemoveCurse`
    cleanses a TormentedSpirit and detaches an attached Degrade,
    `ScrollOfTransmutation`'s `onItemSelected` is complete,
    `ScrollOfEnchantment`/`ScrollOfMetamorphosis` have their cancel windows,
    `ScrollOfSirensSong` its targeter and `ScrollOfTeleportation` its
    `VaultTreasureRoom` branches
    (`tests/items/test_wave57_consumable_tails.cpp`). `ScrollOfTransmutation`'s
    EQUIPPED branch still refuses at `EquipableItem::doUnequip`/`doEquip` and
    `KindOfWeapon::equipSecondary`, and the enchant/glyph and
    metamorph choose/replace windows remain unported (documented seams).
  - Hero/combat texts (lane C): `HeroSprite::updateArmor` slices
    `Hero::tier()` (6 for class armor, 0 with none) for every animation film
    and `avatar()` forwards the same tier; `Char`/`CharSprite` were audited
    against Java and the status-text/icon tails were already complete, so
    the new test pins the tier slice, the Preparation "assassinated" status
    and a Burning hit's icon plus damage
    (`tests/ui/test_wave57_combat_texts.cpp`).
  - Docs (lane D): this file through Wave 56 at `b3eb83e`, the README test
    count, the BUFFS status note, and the stale headers of
    `tests/mobs/test_dm200.cpp`, `tests/mobs/test_caustic_slime.cpp` and
    `tests/levels/test_level_blobs.cpp` (plus `levels/CityBossLevel.h`).
  - CI (`e25360c`): the only failure after `fc16c70` was `buffs.wave24_buffs`
    asserting 14 immunity names; it now derives its count from the expected
    table (17) and checks every name resolves through `spd::findClass()`.
    396/396 on all three legs.
- **Wave 58 - equip paths, selector windows, wand fx leftovers**
  (`791ab12`; three lanes A-C plus the docs lane D, then the fixes
  `9171962`, `0ca5dc5`, `791ab12`).
  - Equip paths (lane A): `EquipableItem::doUnequip` is real (the
    cursed/lost-inventory gate with the `keptThroughLostInventory` escape,
    the time spend, quickslot bookkeeping and the collect-or-drop tail), as
    are `execute()`'s EQUIP quickslot reassignment and `equipCursed()`;
    `KindOfWeapon::doEquip`/`equipSecondary`/`doUnequip` (the swift-equip
    head, old-weapon collect, the cursed tail, the dual-wield slot rules);
    `Armor::doEquip`/`doUnequip` (the Warrior seal-transfer `WndOptions`,
    `WarriorShield`, the guarded sprite refresh); `MissileWeapon::random()`;
    and `ScrollOfTransmutation`'s EQUIPPED branch (unequip + re-equip, the
    artifact->ring fallback, the second-weapon swap and the equip-time
    cancel) (`tests/items/test_wave58_equip.cpp`).
  - Selector windows (lane B): `WndEnchantSelect`/`WndGlyphSelect` with the
    shared `WndConfirmCancel`, `WndMetamorphChoose`/`WndMetamorphReplace`,
    and `WndUpgrade`'s Cancel/Back path + `getItemSelector()`;
    `ScrollOfEnchantment`/`ScrollOfMetamorphosis` wired to them, and
    `WndUpgrade`'s moved-from upgrader icon fixed
    (`tests/ui/test_wave58_selector_windows.cpp`).
  - Wand leftovers (lane C): `Wand::fx(Ballistica, Callback)` (+`fxBolt`),
    the full zapper listener for `execute(ZAP)`, `collect(Bag)` with the
    MagicalHolster scale factor; the 12 concrete wand fx overrides
    (`BlastWave`, `Corrosion`, `Corruption`, `Disintegration`, `Fireblast`,
    `Frost`, `Lightning`, `LivingEarth`, `PrismaticLight`, `Regrowth`,
    `Transfusion`, `Warding`) migrated, `CursedWand`'s FX, `MindForm`'s
    callback (`onZap` + resin roll + ClassArmor charge + `wandUsed`),
    `GameScene::updateAvatar()` and `DM201::Hunting`'s real `sprite.zap`
    branch (`tests/items/test_wave58_wand_leftovers.cpp`).
  - Docs (lane D): this file through Wave 57 at `e25360c`, `README.md` and
    `docs/CI.md` test counts 393 -> 396, the `docs/BUFFS.md` status note,
    and 10 comment-only fixes (`ui/StatusPane.cpp`, `GamesInProgress.h`,
    `MirrorImage`/`PrismaticImage`, `MirrorSprite`/`PrismaticSprite`,
    `LostBackpack.cpp`).
  - CI (`791ab12`): 399/399 on all three legs.
- **Wave 59 - real tilemap rendering, HUD polish, entity visuals**
  (`3289c80`; three lanes A-C plus the docs lane D, then the fixes
  `5da8a4b`, `3289c80`).
  - Tilemaps (lane A): `GameScene` now builds the real terrain stack as live
    members of its terrain group - `DungeonTerrainTilemap`,
    `TerrainFeaturesTilemap`, `DungeonWallsTilemap` and `FogOfWar` (the
    placeholder Image is gone), scaled by `TILE_PX / DungeonTilemap::SIZE`
    with `DungeonTileSheet` floor/raised-wall/overhang stitching;
    `DungeonTerrainTilemap::instance` is the scene's layer (the cell selector
    wraps it and destroy() unregisters it), and
    `updateMap()`/`updateMap(cell)`/`updateFog()`/`afterObserve()` drive the
    real layers instead of the mirror helpers
    (`tests/tiles/test_wave59_tilemap_scene.cpp`).
  - HUD, chrome and title (lane B): `TitleScene` builds the real title stack
    (`TitleBackground`, the `BannerSprites` logo with its pulsing glow and
    the two `Fireball` torches at Java's hot spots); `StatusPane` slices the
    real `interfaces/status_pane.png` bar rects (small 50x4 HP/shield, 17x4
    exp, 12x9 HP cutout; large 128x9 bars, 128x7 exp) and exposes them through
    the port-only `bars()` view; `Toolbar` lays out all 6 quickslots;
    `Window` derives its camera from the chrome nine-patch margins (WINDOW
    6 px, GEM 13 px); and `PixelScene::renderTextBlock` keeps Java's text zoom
    (`tests/ui/test_wave59_hud.cpp`).
  - Entity and effect visuals (lane C): real sprite film geometry
    (`GooSprite` 20x14 over `sprites/goo.png`, `FetidRatSprite`'s multi-row
    frame ids), real `Effects` atlas frames (WOUND), particle colours and
    blend modes (`FlameParticle` additive 0xEE7722, `ShadowParticle` normal),
    `Fireball`'s tall/short split sheets resolved by manifest name, and
    `TargetedCell`'s real `Icons.TARGET` reticle
    (`tests/ui/test_wave59_entity_visuals.cpp`).
  - Fixes (`5da8a4b`, `3289c80`): the dropped item sprite needs a level, the
    Rat King frames follow the holiday, and the item sprite's landing ends on
    `place()`'s shadow offset.
  - Docs (lane D): this file through Wave 58 at `791ab12`, and the
    `README.md`/`docs/CI.md` test counts 396 -> 399.
  - CI (`3289c80`): 402/402 on all three legs.
- **Wave 60 - world scale and wall blocking, UI tails, entity leftovers**
  (`8d717aa7`; three lanes A-C plus the docs lane D, then the fixes
  `1c94910`, `8d717aa7`).
  - World scale and tilemaps (lane A): `GameScene::TILE_PX` is now **16**
    (a `static_assert` ties it to `tiles::DungeonTilemap::SIZE`), so sprites,
    effects and tilemaps share one world unit; `WallBlockingTilemap` is fully
    ported (`tiles/WallBlockingTilemap.{h,cpp}`: Java's map/area updates,
    visual stitching and fog/visited/mapped queries) and driven by
    `updateFog()`; `RaisedTerrainTilemap` and `WallOcclusionTilemap` are live
    members of the terrain group in Java's paint order; and
    `GameScene::plantSeed` grows plants through
    `TerrainFeaturesTilemap::growPlant` (the fog layer's scale bug is fixed).
    `tests/tiles/test_wave60_tilemap_wiring.cpp` pins the world scale, a
    wall-blocked cell, raised terrain over a plant and occlusion; the
    `test_game_scene` TILE_PX probe and the Wave 59 fog pin moved to 16 px.
  - UI tails (lane B): `TalentButton`'s METAMORPH_CHOOSE/METAMORPH_REPLACE
    click branches rewrite the hero's talent maps through the ported
    choose/replace windows; `PixelScene::saveWindows`/`restoreWindows` with a
    no-RTTI window factory (`SPD_REGISTER_WINDOW`); the `TitleScene` version
    label (`Game.version` stood in by `GAME_VERSION`); `DangerIndicator`'s
    camera `panFollow` through an owning `Ref`; and the real
    `interfaces/shadow.png` ShadowBox in `InterlevelScene`
    (`tests/ui/test_wave60_ui_tails.cpp`).
  - Entity leftovers (lane C): `GooParticle` is ported
    (`effects/GooParticle.{h,cpp}`, Java's `GooSprite$GooParticle`) and
    Goo's spray/pump emitters and `GooWarn` pour it; `WildMagic` calls
    `Wand::fx(bolt, callback)` and the legacy no-arg overload is deleted
    (`items/wands/Wand.*`); `KindofMisc`'s artifact/ring slot equip and the
    cursed tails are real (`tests/ui/test_wave60_entity_tails.cpp`).
  - Fixes (`1c94910`, `8d717aa7`): the goo particle's two `Random` draws are
    sequenced like Java, and the pickup-animation test pins the 16 px world.
  - Docs (lane D): this file through Wave 59 at `3289c80`, the
    `README.md`/`docs/CI.md` test counts 399 -> 402, and the stale tilemap
    comments corrected.
  - CI (`8d717aa7`): 405/405 on all three legs.
- **Wave 61 - window restore wiring, `Level::plant`, misc-slot tails**
  (`778ab29c`; three lanes A-C plus the docs lane D).
  - Window restore (lane A): every zero-arg window (15: `WndGame`,
    `WndHero`, `WndJournal`, `WndSettings`, `WndTabbed`, `WndDailies`,
    `WndScoreBreakdown`, `WndSupportPrompt`, `WndVictoryCongrats`,
    `WndEnchantSelect`, `WndConfirmCancel`, `WndGlyphSelect`,
    `WndMetamorphChoose`, `WndMetamorphReplace`,
    `WndAndroidLocalBackupRestore`) registers with `SPD_REGISTER_WINDOW`, so
    `PixelScene::makeRestorableWindow` rebuilds them by Java name (not every
    creation site routes through it yet).
    `ShatteredPixelDungeon::switchNoFade` installs the restore callback
    (`WindowRestoreCallback::afterCreate`), while `resize()` and
    `seamlessResetScene()` save and request a deferred restore consumed by the
    new scene's first `update()` (noosa's `Game::resetScene` carries no
    callback slot); the `inGameScene` scene-kind token stands in for Java's
    `getClass()` guard without RTTI
    (`tests/ui/test_wave61_window_restore.cpp`).
  - `Level::plant` (lane B): the real Java body - the grass rewrite for the
    whitelisted terrains through `Level::set` (so the cell flags follow), the
    pre-existing plant withered first, the `NO_HERBALISM` early return after
    the grass placement (Java's RNG-order note in levelgen), `seed.couch()`
    into the plants map, the `GameScene::plantSeed` hook and the Lotus
    immediate-trigger loop. `SecretGardenRoom::paint`,
    `SecretLarderRoom::paint` and `WandOfRegrowth::plantSeed` now call it
    instead of their local workarounds
    (`tests/levels/test_wave61_plant.cpp`).
  - Misc-slot tails (lane C): `Artifact::doEquip` (the cannot-wear-two check
    across the artifact and misc slots, the `VaultLevel` gate for non-unique
    artifacts, identify on success); `KindofMisc::doEquip`'s three-slot swap
    window as the named `KindofMisc::SwapWindow` (`WndOptions` with the
    enabled rows, the forced-swap rules and `onSelect`'s
    unequip/re-arrange/re-equip/quickslot dance); and
    `ArcaneBombFuse::ignite`/`snuff` pouring and stopping
    `GooParticle::FACTORY` over the reachable cells
    (`tests/items/test_wave61_slots.cpp`).
  - Docs (lane D): this file through Wave 60 at `8d717aa7`, the
    `README.md`/`docs/CI.md` test counts 402 -> 405, and the named stale
    comments.
  - CI (`778ab29c`): 408/408 on all three legs.
- **Wave 62 - plant family completion, bomb fuse virtualisation, restorable
  window sites** (`b3a601d6`; three lanes A-C plus the docs lane D).
  - Plants (lane A): the real `Plant::trigger` (hero `interrupt()`, the
    Barkskin/Nature's Aid talent branches, Bestiary `setSeen`/
    `countEncounter`), the real `wither()` tail (leaf burst, the Lotus/
    `seedPreservation` scan, the seed re-drop through `spd::newInstance` with
    the Rotberry seed excluded), the real `Seed::onThrow` (Catalog,
    `Level::plant`, the Warden furrow ring, the ALCHEMY/NO_HERBALISM
    fallbacks), `Seed::execute(PLANT)` (busy, detach, `onThrow`, spend, the
    sprite operate), the `Seed::couch` PLANT sample and the Warden `desc()`
    tails; `Level::pressCell`'s plant branch (trigger plus the TimeBubble/
    timeFreeze delayed press with TRAMPLE); `CursedWand$RandomPlant` on
    `Level::plant`; and `PlantsRoom`/`GardenRoom` planting through
    `Level::plant` (`tests/items/test_wave62_plants.cpp`).
  - Bombs (lane B): `Bomb::Fuse::ignite`/`freeze`/`snuff`/`trigger` and
    `Bomb::explode` are virtual (`NoisemakerFuse` overrides trigger/freeze,
    the 9 specialised bombs override explode), so `ArcaneBombFuse`'s Java
    overrides run in the live path and the goo warning pours on ignite and
    stops on snuff (`tests/items/test_wave62_bombs.cpp`, 14 checks).
  - Window sites (lane C): the 18 remaining creation sites in 7 files
    (`GameScene` 4, `MenuPane` 5, `StatusPane` 2, `CustomNoteButton` 2,
    `RankingsScene` 3, `HeroSelectScene` 1, `ScrollOfMetamorphosis` 1) go
    through `PixelScene::makeRestorableWindow<T>()`; the three
    argument-taking windows keep their sites in `TalentButton.cpp` and
    `ScrollOfEnchantment.cpp` as documented TODOs (`WndMetamorphReplace`,
    `WndEnchantSelect`, `WndGlyphSelect`)
    (`tests/ui/test_wave62_window_sites.cpp`).
  - Docs (lane D): this file through Wave 61 at `778ab29c`, the
    `README.md`/`docs/CI.md` test counts 405 -> 408, and the named stale
    comments (the artifact headers' false `isEquipped` claim,
    `ScrollOfTransmutation.h`, `AlchemistsToolkit`). The follow-up made
    `AlchemistsToolkit::doEquip` call `Artifact::doEquip` (Java's super)
    instead of `KindofMisc::doEquip`, restoring the cannot-wear-two /
    VaultLevel gates and `identify()`.
  - CI (`b3a601d6`): 411/411 on all three legs.
- **Wave 63 - press tails and plant activation, argument window factories,
  effects sweep** (`aa966fdd`; three lanes A-C plus the docs lane D).
  - Press/plants (lane A): `Level::pressCell`'s map switch per Java - the
    SECRET_TRAP reveal with the `Messages` hidden-trap GLog line, the
    TimeBubble/timeFreeze delayed press (TRAP sample, discover,
    `setDelayedPress`), the hero interrupt + `Trap::trigger`, the
    HIGH_GRASS/FURROWED_GRASS `HighGrass::trample` and the WELL
    `WellWater::affectCell`; the `BlandfruitBush::activate` override drops a
    fresh `Blandfruit`; and `Fadeleaf`'s Warden inter-floor branch runs
    `Level::beforeTransition` and sets the InterlevelScene RETURN statics
    (`returnDepth` clamped to 1). `Trap::trigger`'s Bestiary guard stays a
    documented TODO in `Level.cpp`
    (`tests/levels/test_wave63_press_plants.cpp`).
  - Windows (lane B): the argument-taking
    `PixelScene::makeRestorableWindow<T>(args...)` builds the window with its
    constructor arguments and records it under T's zero-arg factory entry, so
    `saveWindows()` saves it exactly like a zero-arg creation.
    `WndEnchantSelect`, `WndGlyphSelect` and `WndMetamorphReplace` (and their
    sites in `ScrollOfEnchantment`, `ScrollOfMetamorphosis` and
    `TalentButton`) now round-trip a scene-switch save/restore, with the
    argument constructors snapshotting the static restore state
    (`tests/ui/test_wave63_arg_windows.cpp`).
  - Effects/noosa (lane C): the refusal sweep closed `ShadowBox`'s Java no-arg
    constructor (Assets.Interfaces.SHADOW through `Texture::get`, keeping the
    explicit-texture host seam), `Pushing`'s `Camera.main.panFollow` to the
    hero sprite (the owning Ref recovered from the sprite's parent group),
    `Halo`'s glow texture filtering LINEAR like Java's TextureCache, and
    `IceBlock::melt` (the ported Splash, then the SHATTER sample); the
    `Enchanting::show` refusal stays pinned because the items sheet is not
    initialised headless (`tests/ui/test_wave63_effects_sweep.cpp`).
  - Docs (lane D): this file through Wave 62 at `b3a601d6`.
  - CI (`aa966fdd`): 414/414 on all three legs.
- **Wave 64 - combat effect seams, occupancy/trap tails, audio playlist and
  cursor** (`6524bf87`; three lanes A-C plus the docs lane D, then the fixes
  `99910a52`, `21300350`).
  - Combat/effects (lane A): `Char::asMob()` - the `-fno-rtti`
    `instanceof Mob` + cast seam, answered by membership in `Level::mobs`
    (an exact class name cannot work: Mob has dozens of subclasses and test
    doubles derive from Char) - and `FloatingText`'s surprise branch using
    it; the `GameScene::targetedCell` overloads (Java's color overload
    included) with the `targetedCells` group, the `Actor::setTargetedCellFixTime`
    seam Java's `Actor.fixTime` needs, and `GameScene::destroy` dropping the
    group's entries from `TargetedCell::cells`; the public static
    `GameScene::sortMobSprites` (the instance pass split out as
    `sortMobSpritesInScene`) called by `Pushing`'s completion hook; and
    `HeroSprite`'s `Camera.main.panFollow` through an owning `Ref` recovered
    from the parent group (`place`/`move`/`jump`). `Level`'s `targeted_cells`
    save round-trip stays a documented seam (Level.cpp refuses it);
    `tests/ui/test_wave64_combat_effects.cpp`.
  - Occupancy/traps (lane B): `Level::occupyCell` in full - the
    Burning/Ooze `act()` calls when a non-flying char enters water (Java does
    not detach, so the debuff deals its damage) and the hero
    `RejuvenatingSteps` talent branch (cooldown buff, furrow count, the
    FURROWED/HIGH_GRASS rewrite, `GameScene::updateMap`);
    `Trap::trigger`'s Bestiary `setSeen`/`countEncounter` through the class
    registry plus the TRAP sample (the hero gate is gone, so the
    `Level::pressCell` TODO is closed); and `HighGrass::trample`'s seed loot
    (`PetrifiedSeed::grassLootMultiplier`, the VaultLevel /3 divisor, the
    seed-or-stone drop) and dew drop
    (`tests/levels/test_wave64_occupancy.cpp`).
  - Audio/UI (lane C): the full Java `Music` playlist API - `playTracks`
    (list identity modulo rotation, per-track chance rolls in order),
    `playNextTrack` on completion, `fadeOut`/`volumeWithFade`, `end`, the
    `pause`/`resume`/`enable` replay paths and a HAL completion probe
    (`audio_mix.h` stream completion state) - plus `Sample::load`, the
    `Cursor` scaled pixmap (Java's pow2 texture size and per-pixel zoom
    draw; the HAL has no cursor-install entry, so the prepared image is
    kept), LINEAR filtering at the remaining Java texture sites
    (`SurfaceScene`, `InterlevelScene`, `HeroSelectScene`, `AlchemyScene`,
    `FogOfWar`) and the real alchemy gradient
    (`tests/noosa/test_wave64_audio_cursor.cpp`).
  - Fixes (`99910a52`, `21300350`): Feint's free `(Mob)` cast helper became
    `mobOf()` because `AfterImage` members would hide the new `Char::asMob`
    member (C++ name lookup stops at class scope); and `Music::play` copies
    its argument before `reset()` clears `path_`, so `enable(true)` can
    replay the remembered track.
  - Docs (lane D): this file through Wave 63 at `aa966fdd`, the
    `README.md`/`docs/CI.md` test counts 411 -> 414, and the verified stale
    comments.
  - CI (`21300350`): 417/417 on all three legs.
- **Wave 65 - targeted-cell wiring and save round-trip, misc source tails,
  audio stream completion** (`e85857df`; three lanes A-C plus the docs lane D).
  - Targeted cells (lane A): every remaining Java `GameScene.targetedCell`
    call site is wired - YogDzewa, RipperDemon, Elemental, DM300,
    CrystalSpire, VaultBossElemental, VaultSentry, VaultLaser, GnollSapper,
    GnollGeomancer, SuperNovaTracker and ChaoticCenser (18 calls). Level's
    `targeted_cells` save round-trip is real: `storeInBundle` writes
    `TargetedCell::cells`' value list under `"targeted_cells"` even when
    empty (:506), `restoreFromBundle` clears the table (:469), rebuilds every
    saved reticle and re-indexes it by cell while keeping it alive as a
    Level-owned `Ref`, and `GameScene::create()` adopts those Refs into its
    `targetedCells` group (Java :351-356) so they expire in the scene as
    usual. `tests/levels/test_wave65_targeted_cells.cpp` pins the
    store/restore/expire cycle and the scene adoption.
  - Misc tails (lane B): HornOfPlenty's food table now uses the real ported
    food classes (Pasty, MeatPie), its Blandfruit selector branch feeds a
    cooked Blandfruit and rejects a raw one without feeding, and its
    MagicImmune gate uses the real buff; Ghoul's Pushing tail schedules a
    `Pushing` actor when the sprite is visible instead of refusing a ported
    class; HighGrass's Sandals of Nature naturalism branch charges an
    uncursed pair (`level()+1` scaling) and not a cursed one; and
    `CharSprite::onComplete(motion)` calls the public
    `GameScene::sortMobSprites()`. `tests/items/test_wave65_misc_tails.cpp`
    pins all five.
  - Audio stream (lane C): `MusicStream::setLooping` is driven by Music's
    looping state in both HALs (the PC mixer and RP2350's `mix_music`), a
    non-looping stream now reports a one-shot completion through
    `hal_audio_music_completed()` (consumed by reading it) and
    `noosa::Game`'s per-frame poll calls `Music::onTrackCompleted()` so the
    playlist advances, the per-source music gain
    (`hal_audio_music_set_volume()`) makes `fadeOut()` audible while
    `volumeWithFade()` follows the Java envelope, and `Sample`
    pause/resume/unload map onto the HAL voice-pool pause and sample unload
    (the remaining per-instance limits are documented in `Sample.h`).
    `tests/hal/test_wave65_audio_stream.cpp` pins the stream completion,
    the poll, the fade gain and the Sample mappings.
  - Docs (lane D): this file through Wave 64 at `21300350`, the
    `README.md`/`docs/CI.md` test counts to 417, and the verified stale
    comments.
  - CI (`e85857df`): 420/420 on all three legs.
- **Wave 66 - level music, sprite add, restore edges, frontend atlas audit**
  (`a4a567c9`; four lanes A-D plus the frontend lane E, first integrated at
  `33863186` and fixed after the CI round).
  - Music (lane A): every region level implements Java's `playLevelMusic()`
    with its track list/chances (`SewerLevel` keeps the depth-1 Ghost finale
    branch) and the tense/amulet overrides; every Boss Level implements its
    locked/finale track, Goo-alive scan, Prison state, custom-decoration/
    top-door/exit-porch and amulet branches, and the previously commented
    seal/unseal callbacks run through `Music::instance()`; `MiningLevel`,
    `VaultLevel` and `LastLevel` have their overrides and
    `PrisonLevel::updateWandmakerQuestMusic()` fades and replays inline.
    `GameScene::create()` calls `Dungeon.level.playLevelMusic()` at Java's
    site (GameScene.java:228) (`tests/levels/test_wave66_music.cpp`).
  - Sprite add (lane B): `GameScene::addSprite(Mob)` and the closed
    `GhoulLifeLink::fx` (the `GhoulSprite` cast + `crumple()`), with a
    port-only `MobSpriteEntry::keepWhenAbsent` pin so a downed, life-linked
    Ghoul's sprite survives `syncMobSprites()` until revival;
    `Ghoul::act()` spawns its child through the real `GameScene::add(Mob)`
    (`tests/scenes/test_wave66_sprite_add.cpp`; `test_ghoul.cpp`'s bogus
    `(CharSprite*)1` case is replaced by real sprite expectations).
  - Restore edges (lane C): `Hero::earnExp`'s horn tail was already Java's
    (comments corrected, now pinned); `ShadowBox` forces LINEAR on the shared
    shadow texture as Java's first-use filter does; `WndEnchantSelect`/
    `WndGlyphSelect` register nullable restore factories that log and restore
    nothing when the saved static state is missing - Java's caught NPE without
    exceptions (`tests/ui/test_wave66_restore_edges.cpp`).
  - Frontend audit (lane E): new `ui/UiAtlas.{h,cpp}` registers all 22 UI
    atlases (exact manifest names and real Java dimensions) behind the
    retrying `uiAtlas()` resolver with one documented neutral-grey fallback
    (never magenta); 18 consumer `.cpp` files migrated (`CheckBox` keys its
    wrapper by bitmap so it upgrades too) and three wrong-geometry fallbacks
    fixed
    (`Archs` 32x32, `RadialMenu` 512x256, `ChangeIcons` 128x1024)
    (`tests/ui/test_frontend_placeholders.cpp`, 271 checks staged / 134
    headless). The PC HAL read path now searches the working directory before
    the writable root for `assets/generated` (writes stay root-only),
    documented in `src/hal/asset_io.h` and pinned by
    `tests/hal/test_wave37_hal_pc_pico.cpp`.
  - Docs (lane D): this file through Wave 65 at `e85857df`, the
    `README.md`/`docs/CI.md` test counts 417 -> 420, and the verified stale
    comments (`effects/TargetedCell.h`, the Piranha sprite headers,
    `sprites/TenguSprite.cpp`).
  - CI (`a4a567c9`): 424/424 on all three legs.
- **Wave 67 - retrying atlases everywhere, sprite film audit, refusal sweep**
  (`ad35e0b8`; three frontend lanes A-C plus the refusal lane D, then the fix
  `43636e64`).
  - Windows (lane A): `interfaces/chrome.png` is registered in `UiAtlas` at
    the real 128x64, and `WndJournal`'s item-icon lookup goes through
    `ui::uiAtlas()` (the extracted `catalogSecondIcon` helper, with a TODO for
    the sprites-owned film) (`tests/ui/test_wave67_window_atlases.cpp`, 89
    checks).
  - Sprite films (lane B): `HeroSprite::tiers()` caches its `TextureFilm`
    only once sliced from the real sheet and retries after a miss; the audit
    found exactly one function-local static texture/film cache in
    `sprites/**`, verified all 78 `Assets::Sprites` constants against
    `asset_manifest.h` and all 82 direct film geometries against Java, and
    found no wrong-geometry fallback
    (`tests/ui/test_wave67_sprite_films.cpp`).
  - Effect textures (lane C): `Speck`, `SpellSprite` and `BadgeBanner` retry
    their sheet resolution (a recycled instance adopts a late sheet), the
    effects/particle texture names, real PNG dimensions and UV geometry were
    checked against Java, and all 24 SPD plus 3 noosa particle classes were
    diffed with no constant deviation (`tests/ui/test_wave67_effect_textures.cpp`;
    its BloodParticle check was corrected at `43636e64` to assert Java's
    additive `color()` semantics).
  - Refusals (lane D): 17 loud refusals closed across six files -
    `Mob` (`notice`, `yell`, `updateSpriteState`, `die`, Investigating/
    Hunting, stealth wandering/sleeping), `Level` (`reset`, `seal`/`unseal`
    through `LockedFloor`), `Weapon`/`Armor` (`onHeroGainExp` ID progress with
    `Talent::itemIDSpeedFactor`), `CursingTrap::curse(weapon)` and
    `Item::onThrow`'s heap sprite drop - with the header notes updated
    (`tests/misc/test_wave67_refusals.cpp` pins three closed refusals and one
    that stays, `Armor::Glyph::randomCurse`, naming its
    `CursingTrap::curse(armor)` caller).
  - CI (`43636e64`): 428/428 on all three legs.
- **Wave 68 - frontend last mile, seal virtualisation and preserve list, armor
  random family** (`ce32c703`; three lanes A-C plus the docs lane D, then the
  fix `a4134964`).
  - Frontend (lane A): `Chrome::get()` samples `uiAtlas(chrome.png)` on every
    call and upgrades from the cached procedural fallback as soon as real art
    appears (`Chrome::resetCache()` drops the fallback textures);
    `ItemSpriteSheet::Icons::ensureFilm()` is the retrying accessor over Java's
    `film` field - null while headless, sliced once the item-icon sheet
    appears, rebuilt when a cache clear changes the sheet's identity;
    `ShadowBox` samples `interfaces/shadow.png` at construction (a headless box
    keeps Java's null texture); recycled `Wound`/`Surprise` instances re-copy
    the effects sheet, hardlight tint and origin on `reset()`; and the
    fireball assets are the two staged split sheets
    (`Assets::Effects::FIREBALL_TALL`/`FIREBALL_SHORT`, the combined Java sheet
    retired) (`tests/ui/test_wave68_frontend_last_mile.cpp`).
  - Seal/preserve (lane B): `Level::seal()`/`unseal()` are virtual like every
    Java method, so a call through `Level&` (Goo's seal, DM300::die's unseal)
    reaches all five Boss Levels' overrides - SewerBossLevel's entrance
    WATER flip, boss-challenge badge flag and LockedFloor attach/detach
    (`tests/levels/test_wave68_seal.cpp`; before Wave 68 the base declaration
    was non-virtual, so the same call ran Level's body only and none of the
    boss extras happened). `Level::getItemsToPreserveFromSealedResurrect()` is
    the full Java body - HEAP items with a Bomb's fuse cleared, non-HEAP heaps
    skipped, every mob's PinCushion stuck missiles, and the hero's
    HeavyBoomerang$CircleBack cancelled into the list only when its
    `activeDepth()` matches `Dungeon.depth` - with PrisonBossLevel's override
    calling through `Level&`.
  - Armor random family (lane C): `Armor::random()` (the +0/+1/+2 level roll,
    then a pushed generator for the 30% curse / 15% inscribe roll),
    `Armor::inscribe()` (rolls `Glyph::random(oldGlyphClass)`),
    `Armor::Glyph::random()`/`randomCommon`/`randomUncommon`/`randomRare`/
    `randomCurse` (the 50/40/10 type roll, the ignore list, and Java's
    empty-list fallback to `random()` without ignores), and
    `CursingTrap::curse(Armor)`/`curse(Hero)` (a glyph-less armor is inscribed
    with `Glyph::randomCurse()`, cursed/cursedKnown set, then `equipCursed` +
    GLog) (`tests/items/test_wave68_armor_random.cpp`).
  - Fix (`a4134964`): the armor glyph/curse family anchors are duplicated in
    the four random-generating tests (`test_brute`, `test_wave24_traps`,
    `test_wave67_refusals`, `test_wave68_armor_random`) because clang gives the
    generated `ClassAnchor` variables internal linkage and discards them as
    unused - the same reason the weapon family anchors live beside their users
    (`docs/SAVES.md`).
  - Docs (lane D): this file through Wave 67 at `43636e64`, the
    `README.md`/`docs/CI.md` test counts 428 -> 431, and the verified stale
    notes (`docs/SAVES.md`'s anchor paragraph).
  - CI (`a4134964`): 431/431 on all three legs.
- **Wave 69 - boss level overrides, armor emitters and the welcome torch**
  (`e2a6c479`; merged into main at `f37ccd8d`).
  - Boss levels: `Level::occupyCell`, `Level::invalidHeroPos` and
    `Level::addRespawner` are virtual like Java's overridable methods, and the
    five Boss Levels' plus VaultLevel's overrides are marked `override`, so a
    call through a `Level&` reaches them (the same fix Wave 68 made for
    seal/unseal). `PrisonBossLevel::clearEntities()` gets Java's
    `HeavyBoomerang$CircleBack` loop: a buff active on this depth and outside
    the safe area is cancelled into `storedItems`.
  - Armor seal emitter (lane B): `Armor::emitter()` is real - a seal-less
    armor returns Item's null emitter without consuming RNG, and a sealed one
    returns a fresh `Emitter` at the film's centre (+2 on x, /3 on y,
    `fillTarget` false) pouring `Speck.RED_LIGHT`. `ItemSprite::view(Item)`
    adopts it into the parent group (`emitterOwned_`) and a later seal-less
    view kills and erases it.
  - Glyph visuals (lane B): `Affection`/`AntiEntropy`/`Bulk` run their sprite
    effects instead of refusing - with a `CharSprite` attached they reach the
    ported emitter hooks, and without a live `GameScene` the burst is skipped
    while the gameplay result (Charm, Burning, the 1/3 door slowdown) is still
    produced. `Swiftness`/`Flow` draw their particle count only when the
    owner's sprite is visible (Java's `&&` short-circuit: one `Random.Float`
    before the emitter lookup, none when invisible).
  - Frontend: `WelcomeScene` places real `Fireball` torches beside the title,
    and the banner placeholder is built at the real atlas size **512x256**, so
    every `BannerSprites` rect fits (the frame geometry was already
    Java-exact; only the pixels are placeholders).
  - Docs (lane D): 20+ verified-stale UI comments corrected.
  - Tests: new `tests/items/test_wave69_glyph_visuals.cpp` (the seal emitter,
    its adoption, the glyph call sites and the RNG draw order) plus extended
    boss-level (virtual dispatch) and frontend (`WelcomeScene` torch) suites.
  - CI (`e2a6c479`): 432/432 on all three legs.
- **Wave 70 - plant VFX, consumable semantics and the frontend bestiary**
  (`d2bc9a13`; merged into main at `9aaca5d0`).
  - Plants: 12 `unportedMethod` VFX sites closed across `Blindweed`,
    `Fadeleaf`, `Earthroot`, `Firebloom`, `Rotberry`, `Sorrowmoss`,
    `Starflower`, `Sungrass` and `Swiftthistle` - the `CellEmitter` bursts,
    `Flare`, `SpellSprite`, the health status line and `TimeBubble`'s
    freeze/paralyse - with the headless guards keeping the gameplay.
  - Consumables: `PotionOfPurity::apply` now runs `GLog.w`, `BlobImmunity`'s
    prolong through the hero's shared owner and `SpellSprite::show`;
    `ScrollOfRemoveCurse` derives from the real `InventoryScroll` with the
    real selector path, the READ sample, the GLog tails and `preferredBag`
    (`cleanseBelongings` removed).
  - Frontend: `TerrainFeaturesTilemap::growPlant` runs Java's `ScaleTweener`
    growth (origin/scale/point) with a completion that kills the image and
    updates the map; `HeroDisguise::fx` calls `GameScene::updateAvatar()`;
    `WndJournal`'s catalog bestiary Mob branch is ported - registry
    instantiate, the `sprite->Image` copy, the 17x17 clip, `Mimic`/`Pylon`/
    `CrystalSpire` alignment, the `Ward` tier pre-tint and `enemy_count`, with
    a `Messages.get(mob,key)` superclass fallback and bestiary entries without
    a C++ sprite left as documented seams.
  - Docs (lane D): verified-stale emitter-pool/Pushing/detachAll comments
    corrected across 13 sprite headers, 3 level/mob files and 14 item headers.
  - Tests: new `test_wave70_plant_vfx`, `test_wave70_consumables` and
    `test_wave70_frontend`; `test_potion_of_purity`/`test_scroll_of_remove_curse`
    updated to the real semantics, and `test_wave60_tilemap_wiring` ticks the
    grow tween.
  - CI (`d2bc9a13`): 435/435 on all three legs.
- **Wave 73 - refusal sweep across mobs, items and UI, plus a fatal-test
  refresh** (`cd692191`; lanes `feat/w73-actors`, `feat/w73-items`,
  `feat/w73-ui`, `feat/w73-fatal`). 207 refusal sites closed across the three
  content lanes.
  - Mob refusals (lane A, 66 sites): the `Mob` core is real - `onAdd`'s
    AscensionChallenge stat modifier, `act`'s PowerBuff fog update,
    swarm-intel tracking, ChampionEnemy reach in `canAttack`, GuidingLight in
    `defenseSkill`, the SoulMark restoration in `defenseProc`, Ascension
    speed, Wand/ClericSpell/ArmorAbility aggro in `damage`, `die`'s
    hazard-assist badges, Lethal Momentum/Haste and Wraith tail, exotic loot
    conversion, `description()`/`info()` through the new
    `Mob::messageClass()` chain, and the Hunting/Fleeing sprite tails;
    `Goo` is fully closed; `Elemental` (zap/Splash branches, the Newborn
    act/die/description, the Shock kill tail, Chaos `CursedWand`), `Mimic`
    (stealth query, sprite, reveals, heap drop, Ebony dispatch) and `YogFist`
    (fist zap, status/defense verbs, Rotting heal/burst, Rusted Viscosity)
    got their sprite/status tails.
  - Item refusals (lane B, 84 sites): `Heap` down to one seam (the tomb,
    remains, haunted and bonus-drop opens, sprite refreshes, every
    burn/freeze/explode content family, `burnFX`/`evaporateFX`, `destroy`,
    the FOR_SALE title, crystal-chest info and Guidebook pruning);
    `MissileWeapon`, `Dart`, `RingOfForce` and `RingOfWealth` are closed to
    0; `SpiritBow` and `CursedWand` are down to 2 each and `WandOfWarding`
    to 2.
  - UI refusals (lane C, 57 sites): `AlchemyScene` on its real components
    (water, `IconTitle`, `ExitButton`, journal tabs, bubbles, the item
    selectors, `WndEnergizeItem`, save calls), the window bodies (`WndStory`,
    `WndSadGhost`, `WndWandmaker`, `WndResurrect`, `WndMonkAbilities`,
    `WndHeroInfo`, `WndChooseAbility`, `WndQuest`, `WndInfoCell`,
    `WndKeyBindings`, `WndTradeItem`, `WndEnergizeItem`, `WndJournal`),
    `PixelScene::MIN_WIDTH_FULL`/`MIN_HEIGHT_FULL`, `SentryRoom`'s
    act/zap/sprite and `RegularLevel`'s DARKNESS torches and trap-safe drop
    cells.
  - Fatal-test refresh (lane D): 11 `SURVIVED` expectations across 7 suites
    were stale (a refusal closed in an earlier wave, the test never
    updated). 8 became positive checks of the ported behaviour (wells' heap
    drop, dungeon's detached dummy heap, hero attack skill and visible
    enemies, runestone pit/throw drops, generator's tier-1 weapon and level
    reset) and 3 were deleted because the behaviour is already asserted
    elsewhere (armor-ability targeting, the enchantment and siren
    selectors).
  - Integration fixes: `mobs.wave55_boss_drops` loads an empty Badges global
    before the bosses die, and `scenes.wave46_transitions` wipes its stub
    filesystem scratch directory first (a leftover save/ranking record from
    a previous run failed it).
  - Verification: CI at `2b46f7ec` passed **440/440 on all three legs**. The
    full suite also runs locally from an ASCII source path (the `E:\` checkout's
    non-ASCII path breaks the tests' narrow-char golden-file reads).
- **Wave 74 - refusal sweep across actors, items, world and frontend**
  (`04de0a59`; lanes `feat/w74-actors`, `feat/w74-items`, `feat/w74-world`,
  `feat/w74-ui`). 113 refusal sites closed.
  - Actors (lane A, 37 sites): `Shaman` (zap sprite branch, Ascension
    modifier, bolt-kill tail, miss status), `Succubus` (canonical
    `ScrollOfTeleportation::appear`, heal/shield statuses, heart Speck),
    `Golem` (appear, Imp quest loot, teleParticles/zap branches),
    `RipperDemon` (hunting sprite/leap/lost tails), `CrystalGuardian`
    (defense status, Bestiary + crumple), `Skeleton` (`die`'s armor/shield/
    talent tails - zero refusals left), `Mimic` (`spawnAt` plain Mimic),
    `YogFist` (bleeding status, bright/dark zap kill tails, invuln GLog).
  - Items (lane B, 34 sites): `SpiritBow::proc` (the VFX-priority Actor with
    the plant procs and Wild Momentum), Tomahawk bleed rings, `Food`
    execute/satisfy/eatSFX with MeatPie/SupplyRation/Berry, MysteryMeat/
    FrozenCarpaccio/PhantomMeat effects, `Wondrous` proc, Shuriken tint,
    `TippedDart` durability/rangedHit/CLEAN, CleansingDart branches,
    `CursedWand`'s SpawnGoldenMimic, `WandOfWarding`'s `Ward::interact` and
    `BrokenSeal`'s selector/affix/WarriorShield.
  - World (lane C, 13 sites): the dart/rockfall/grim/disintegration/
    explosive trap hero-death tails and reclaimed badges, Alarm/Guardian
    alarm GLog, TeleportationTrap's heap branch, `Level`'s level-feeling
    draws with the trinket overrides, `VaultLevel::createMob`'s full rotation
    (exact RNG order) and CavesBossLevel's `PylonEnergy` death.
  - Frontend (lane D, 29 sites): ScrollPane key actions, Button hover key
    name, LootIndicator click, ActionIndicator icon and BitmapText baseline
    through the new no-RTTI `Visual::isBitmapText` tag, CustomNoteButton's
    note selector, QuickRecipe's AlchemyScene wiring, WndCombo titles,
    WndHero's disguised name, WndJournal notes tab + catalog scroll restore,
    WndInfoMob/WndBlacksmith owning title sprites, DM200/201 vent logs,
    `PixelScene` landscape/shake settings, JournalScene/WelcomeScene/
    SurfaceScene music and controller paths, NewsScene article icons.
  - Tests: new `test_wave74_world`, `test_wave74_item_refusals` and
    `test_wave74_frontend`; `test_golem`, `test_skeleton`, `test_scroll_pane`
    updated - **443 tests registered**. CI for this wave: pushed, not
    recorded yet.
- **Wave 75 - refusal sweep continued across actors, items, world and
  frontend** (`70f519d9`; lanes `feat/w75-actors`, `feat/w75-items`,
  `feat/w75-world`, `feat/w75-ui`). 205 refusal sites closed.
  - Actors (lane A, 83 sites): `Pylon` (alert/lost sprites, the lightning
    ring, the hero shock, DM300 death, `CavesBossLevel::eliminatePylon`),
    `Eye` (idle/turn, charge/zap, dew loot), `Necromancer` and
    `SpectralNecromancer` (cancel/finish summoning, zap branches, Pushing,
    death tails), `DM300` (pylon energy, zap/slam branches, supercharge
    visuals, gate carving), `Tengu` (both jump phases, missile/fire/
    lightning/blob attacks, bomb blobs), `YogDzewa`, `VaultBossElemental`
    (form switch, zap, defense proc, death tails), `GnollGeomancer`
    (interact, armor), `CrystalSpire` and `Electricity`'s death.
  - Items (lane B, 76 sites): the wand family's remaining effect tails,
    the melee duelist abilities (`Greataxe`, `Whip`, `Rapier`) and
    `MeleeWeapon`'s action/execute core, missile procs, bomb hero-death
    tails, Food/Blandfruit/Pasty, the journal `DocumentPage` family and
    `RegionLorePage::pageForDoc`, remains items, stone selectors,
    `ScrollOfUpgrade` and the exotic scrolls, `Waterskin`, `Key`,
    `KingsCrown`, `TengusMask`.
  - World (lane C, 27 sites): `Chasm::heroJump`/`heroFall` (the options
    prompt, the alive fall through `InterlevelScene`, the dead sprite),
    `HighGrass::trample(fungi)`, `MiningLevel`'s mobs/textures/painter,
    `VaultLevel`'s solve-item shuffles, `SewerLevel`'s SURFACE ascent and
    `HallsBossLevel`'s amulet prompt, `RegularLevel`'s dried rose and
    cached rations, the Summoning/Disarming/Gateway/Distortion/Flock traps
    and the Mine large/giant/treasury rooms.
  - Frontend (lane D): `WndDocument`'s page icons, the bestiary text
    through `Mob::messageClass()`, HeroSelect's hero sheet slice and splash
    art, `WndChangesTabbed` adopted onto `WndTabbed`, `WndTradeItem`'s
    steal button, and `ui::ExitButton` adopted in five scenes.
  - Tests: new `test_wave75_actor_closures` and `test_wave75_frontend`;
    the necromancer, runestone, regrowth, remains-journal, stones and
    exotic-scroll suites updated - **445 tests registered**. CI: pushed,
    not recorded yet.
- **Wave 76 - actor/hero refusals, item selectors, the GridTileMap port,
  frontend seams** (`d55c47df`; lanes `feat/w76-actors`, `feat/w76-items`,
  `feat/w76-world`, `feat/w76-ui`).
  - Actors (lane A, 135 sites): `Statue`, `RotHeart`/`RotLasher`, `Thief`,
    `CrystalMimic`/`GoldenMimic`, `Warlock`, `DM100`, the ShockElemental
    melee arcs, `Spinner`, `CrystalWisp`, `Guard`, Ghoul's host accept,
    `Brute`/`ArmoredBrute`, `FungalCore`/`FungalSentry`, `GnollExile`/
    `HermitCrab`, `GnollGuard`, `DwarfKing`, `DemonSpawner`, `Swarm`,
    `Wraith`, `Bat`, `Slime`, `TormentedSpirit`, `PrismaticImage`/
    `PrismaticGuard`, `PowerOfMany`, `Feint`, `ShadowClone`, `Ratmogrify`,
    the `Talent` hooks (UNENCUMBERED_SPIRIT, HEARTY_MEAL), `WaterOfHealth`,
    `SacrificialFire`, and `Belongings::charge`/`randomUnequipped`.
  - Items (lane B, 40 sites): the consumable and inventory selectors
    (`ArcaneResin`, `LiquidMetal`, `Stylus`, `InventorySpell`,
    `MagicalInfusion`, `SummonElemental`, `Alchemize`, `TargetedSpell`,
    `BeaconOfReturning`), the glyph tails (`Potential`, `Entanglement`,
    `Stone`, `Viscosity`), `Armor`/`ClassArmor`, `KindOfWeapon`'s champion
    equip, `KingsCrown::upgradeArmor`, `Pickaxe`, `SpiritBow`'s flurry,
    `WandOfLightning::onHit`, Pasty's winter branch, `BrokenStaff` and
    `StoneOfShock`.
  - World (lane C): `RegularLevel`'s lore pages and ebony mimic,
    `VaultLevel`'s equipment/consumable batches and build preamble,
    CavesBossLevel's PylonSprite seam documented as always-false in the
    port, and dead refusal helpers removed. **`GridTileMap` is ported** -
    the last unported tilemap class (rendering-only; the source list is
    now 1324 files) with `tests/tiles/test_grid_tilemap.cpp`.
  - Frontend (lane D, 11 sites): the reward slots of `WndSadGhost`,
    `WndWandmaker` and `WndResurrect` are Java's `ItemButton`s,
    `Game::currentSceneFactory` adds the no-RTTI scene-kind tag so
    `ExitButton` routes exactly (quit on title, switch otherwise),
    `TitleScene` gains the desktop exit and settings buttons, SurfaceScene/
    AmuletScene/InterlevelScene/WelcomeScene resolve their real splash
    textures, and BadgeBanner seeds from the named badge. No
    `unportedMethod` body remains in the frontend trees.
  - CI fix (`d55c47df`): the run at `2b1768ab` found 2 incomplete-type
    errors in `CrystalSpire.cpp`; the fix includes `CharSprite.h` there and
    in 12 more files that access `Char`'s sprite members.
  - Tests: new `test_wave76_world`, `test_grid_tilemap`,
    `test_wave76_item_closures`, `test_wave76_frontend`; the statue,
    rot-plants, necromancer, ghoul, mimic-variant and abilities suites
    updated - **449 tests registered**. CI: pushed, not recorded yet.
- **Wave 77 - the last refusal call sites, GridTileMap wiring, real HUD
  atlases** (`a81fc85a`; lanes `feat/w77-actors`, `feat/w77-items`,
  `feat/w77-world`, `feat/w77-art`).
  - Actors (lane A, 19 sites): the cleric spell selectors,
    `ElementalBlast::activate`'s full MagicMissile callback, `WarpBeacon`
    (tracker fx and the beacon window), `WildMagic`'s ZapActor, `Wraith`'s
    subclass spawns, `Piranha`/`PhantomPiranha`, `RipperDemon`'s leap,
    `Ghoul`'s Marked tail, `WellWater`'s sprite calls, GnollGeomancer/
    CrystalSpire interact, and the port-only `Hero::preview(Bundle)`
    overload removed - it also fixed a latent compile break in
    `RipperDemon.cpp` from Wave 74.
  - Items (lane B, 7 sites): `Bomb::random` owning its rolled DoubleBomb,
    `ArcaneBombFuse`, `SheepPolymorph`'s killAndErase, and `DriedRose`'s
    summon/direct/findGhost (the ghost field is a weak pointer now).
  - World (lane C, 6 sites): `PitfallTrap`'s heap sprite through the new
    `GameScene::discard`, `WellWater`'s sprite link/drop,
    `journal/Notes` landmark title/desc, and `Dungeon::preview()`'s
    port-only no-arg overload removed. **`GridTileMap` is wired into
    `GameScene`** in Java's paint order (scale, remap, updateMap(cell),
    destroy) with tests.
  - Art (lane D): item overlay icons (`sprites/item_icons.png`), buff icons
    (`interfaces/buffs.png`/`large_buffs.png`, late-adopting atlas) and the
    BossHealthBar frame table pinned. Audit: every asset referenced from
    ui/, sprites/ and effects/ is now wired; only two staged sheets stay
    unreferenced because their owning classes live in actors/ (ninja_log,
    spirit_hawk).
  - Tests: new `test_wave77_actor_closures`, `test_wave77_item_closures`,
    `test_wave77_grid_wiring`, `test_wave77_discard`,
    `test_wave77_notes_text`, `test_wave77_hud_art`; the ghoul,
    necromancer, hero-fatal, bombs and dungeon-fatal suites updated -
    **455 tests registered**. CI: pushed, not recorded yet.
- **Wave 78 - the replay harness: scriptable input, cheats and screenshots**
  (`701258cf`; lanes `feat/w78-capture`, `feat/w78-replay`).
  - Capture (lane A): `compat/png_write.{h,cpp}` is a deterministic 8-bit
    RGBA PNG encoder (filter-0 rows, one IDAT from `mz_compress`,
    `mz_crc32`, written through the HAL file API), and the PC HAL gained
    `hal_pc_capture_argb` (`SDL_RenderReadPixels` at ARGB8888,
    pitch-aware, `HAL_ERR_IO` when headless).
    `tests/hal/test_wave78_png_write.cpp` round-trips a 4x3 image through
    the existing decoder, plus determinism and bad-argument cases.
  - Replay driver (lane B): `src/debug/Replay.{h,cpp}` - a frame-stamped
    script (`click`, `key`, `shot`, `give`, `upgrade`, `heal`, `god`,
    `reveal`, `teleport`, `dump`) that injects real PointerEvent/KeyEvent
    input at frame start, runs the cheats against the live hero and
    captures frames to PNG at frame end. `spd_pc` gains `--replay FILE`,
    `--shots DIR` and `--shot-every N`, driven from `GameMain`'s frame
    loop; `tests/scenes/test_wave78_replay_parse.cpp` pins the parser.
  - This is the shell for an agent-driven playthrough: run a few frames,
    read the PNG, decide the next clicks, repeat. The source list is now
    1325 files.
- **Batch item generation.** `tools/gen_items.py` grew `--family NAME` and
  `--all` over the committed families (12 configured; `potions` and `scrolls`
  are fully hand-ported now and emit no files). The Wave 18 batch generated
  22 classes - 7 missiles, 8 exotic potions, 7 exotic scrolls - with 3 new
  test suites (`test_generated_missiles`, `test_generated_exotic_potions`,
  `test_generated_exotic_scrolls`) and `tools/test_gen_items.py` (160 checks
  then; 176 after the Wave 20 stones family).

### Generated families (pilot-then-converter, see `docs/PORTING.md`)

Converters live in `tools/` and are deterministic with `--check`:
`gen_items.py` (12 configured families: melee weapons, armour, plants + nested
seeds, potions including `Potion` static helpers, scrolls, wands, rings, food,
missiles, exotic potions, exotic scrolls, stones; pick one with `--family NAME`
or check them all with `--all`). `potions` and `scrolls` are fully hand-ported
now and emit no files; the empty `generated_wands` umbrella is the last wand
leftover and should be deleted. `gen_rooms.py` (standard rooms, extended),
`gen_class_registry.py`, `gen_source_list.py`, `bake_messages.py`.
Coverage report: `tools/item_conversion_report.txt`.

## What is not ported yet

Everything below is a loud stub or a documented seam, never a silent no-op:

- **UI / scenes / sprites / effects**: the scene and window shell is ported
  (all scenes including `InterlevelScene`, and the concrete `Window`
  subclasses), but individual windows keep documented TODO seams where a
  Java sub-window or helper is missing (each names the missing class at its
  call site), and `windows.WndBag$Placeholder` is still a registry stub (its
  C++ class exists in `WndBag.cpp`; the stub is a no-no-arg-ctor exclusion).
  Sprites (`CharSprite`, `ItemSprite`, `MobSprite`, `HeroSprite`) are ported
  and live in `GameScene` (Waves 39/42/43), and the main sprite/UI atlases
  load through the HAL asset loader; some HUD/buff art and particle sheets
  remain partial.
- **Hero subclasses and abilities**: armour abilities now complete their
  charge flow for all six classes (Wave 39) and the cleric spells are wired,
  but many talents' gameplay effects remain incomplete (each gap is a
  documented seam in the owning file). `initHero()` and the new-game flow are
  ported (`Dungeon::newGame()` + `TitleScene` PLAY).
- **Remaining registry stubs**: 8 of the 1106 restorable bundlable classes
  are still aborting stubs: `effects.Pushing`, `effects.Swap`,
  `items.KindOfWeapon`, `items.armor.Armor`, `items.armor.ClassArmor`,
  `items.weapon.Weapon`, `items.weapon.missiles.MissileWeapon` and
  `windows.WndBag$Placeholder`. They are permanent Java-semantics exclusions
  (abstract classes or classes with no no-arg constructor), pinned by
  `tests/bundle/test_wave37_registry_parity.cpp`. Unported Java dependencies
  elsewhere keep loud `UnsupportedOperationException` guards or documented
  seams.
- **GL layer (`glwrap`/`glscripts`)**: replaced by design, not ported - the
  noosa renderer plus the HAL cover it. The registry-parity test records
  `glwrap.Texture` -> `noosa/Texture.h`, `Matrix` -> `noosa/Transform2D.h`,
  `glscripts.Script`/`Program`/`Shader` -> `noosa/NoosaScript.h`,
  `Attribute`/`Blending`/`Quad`/`Vertexbuffer` -> `noosa/Renderer.h`,
  `Uniform` -> `noosa/Visual.h`, and `Framebuffer`/`Renderbuffer` ->
  `hal/hal.h`. The tilemap class `GridTileMap` is rendering-only and
  genuinely unported (`TerrainFeaturesTilemap` landed in Wave 59,
  `WallBlockingTilemap` in Wave 60).
- **Blob persistence and cell flags**: all six real seams are wired.
  `Level::storeInBundle(blobs)`/`restoreFromBundle(blobs)` round-trip the blob
  map, `buildFlagMaps()`/`updateCellFlags()` dispatch to
  `Blob::onBuildFlagMaps()`/`onUpdateCellFlags()` for active blobs, and
  `destroy()` -> `Web::clear` / `occupyCell()` -> `Web::affectChar` handle the
  Web blob (as does `pressCell()`), and `occupyCell()` also prolongs
  `SacrificialFire$Marked` on a sacrificial-fire cell (Wave 56; the heroFOV
  particle burst is VFX-only).
- **Audio**: the PC HAL decodes OGG (stb_vorbis, Wave 41) and MP3 (dr_mp3,
  Wave 42) in addition to RIFF/WAVE, preferring the original OGG/MP3 over the
  staged WAV; the RP2350 HAL keeps the WAV-only decode path with a documented
  memory rationale but now has an I2S output sink (`pico_i2s.cpp`, PIO + DMA
  ring) fed by `hal_audio_pump`, idle until the board pins are assigned. The
  PIO program's shape is host-modelled (`tests/hal/test_pico_i2s_program.cpp`:
  32 bits per slot, exact 3-cycle bit clock, LRCK one bit early, 192 cycles per
  frame), and the DMA ring arithmetic is host-tested
  (`tests/hal/test_pico_audio_ring.cpp`).
  `tools/convert_audio.py`'s WAV staging remains the portable fallback,
  `hal_audio_load_sample()` loads the sample bank, `Sample` maps
  `Assets.Sounds` ids and `WavStream` retries `.ogg` as `.wav`.
- **RP2350 board**: the pin table in `src/hal/rp2350/board_pins.h` (the
  `0xFF` sentinel policy and group helpers) still has LCD/touch/SD/I2S/PSRAM
  pins unassigned, and `boards/spd_rp2350.h` has never been compiled against a
  real pico-sdk; it models a 480x320 panel with 16 MB flash and 8 MB PSRAM.
  The board header #errors on a half-filled group, a duplicate GPIO, an
  out-of-range pin, an invalid SPI instance or LRCK != BCLK + 1; the host test
  pins the same rules (`tests/hal/test_wave55_pico_board.cpp`), and
  `docs/RP2350.md` is the bring-up manual. The I2S sink is implemented but
  unverified on hardware.
- **Assets**: the real pipeline is installed - `tools/stage_assets.py` stages
  the Java asset tree (JPEG splashes re-encoded as PNG while keeping the Java
  `.jpg` names) and writes the manifest, `pngDecode` handles 1/2/4-bit grey
  and palette PNGs, the `BitmapCache` HAL loader is installed at boot,
  `BitmapText` uses the real 8x8 `pixel_font.png`, and the sprite/UI atlases
  load through `Texture::get` (Wave 39 wired 19 UI atlases; Wave 41 added the
  real Chrome nine-patch). Some HUD/buff art and particle sheets remain
  partial. All game sound call sites now use named `Assets::Sounds` ids (Wave
  50 migrated the last two).

`docs/SAVES.md` documents the save-compatibility contract, `docs/BUFFS.md`
the buff inventory, `docs/DETERMINISM.md` the float rules, `docs/PORTING.md`
the porting policy.

## Known risks / open decisions

1. Static-library pruning of registrations: a TU that only registers classes at
   static-init time can be dropped unless something references it. Since Wave
   56 every `SPD_REGISTER_CLASS` TU instantiates a weak `ClassAnchor` that the
   generated registry references (`extern template`); the anchors are weak, and
   neither GNU ld (no extraction for a weak undefined reference) nor clang
   (it discards the generated internal-linkage `kAnchor_*` variables as unused
   - Wave 68) is a reliable extraction root, so the name-instantiated
   enchantment/curse/glyph families keep strong anchors in
   `tests/levels/test_wave56_level_tails.cpp` and, for armor, in the four
   random-generating tests that instantiate them (`docs/SAVES.md`).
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
   `5f55962` and never reproduced (green runs since, including 435/435 in CI
   at `d2bc9a13`). Watch for flakes.
7. The RP2350 pinout is unassigned and `boards/spd_rp2350.h` is unverified
   against the real pico-sdk; hardware bring-up is untested.
8. The RP2350 HAL is still WAV-only for decoding (no OGG/MP3) and its I2S
   output sink is unverified on hardware; the PC HAL decodes OGG/MP3 and
   prefers the original assets, while `tools/convert_audio.py`'s WAV staging
   remains the portable fallback.
9. 8 bundlable registry classes are still aborting stubs (permanent
   Java-semantics exclusions); a save that references one cannot load.

### C++17 conventions / pitfalls

- Inside `Mob` subclasses, never name file-local helpers `fovAt` or
  `requireLevel`: `Mob::fovAt(int)` and `Mob::requireLevel()` are private
  members that hide namespace helpers. Use `fieldOfViewAt` and
  `levelOrThrow` instead.
- Always include `compat/java_string.h` and `compat/java_list.h` before
  `compat/java_math.h`.
- Never treat `spd::findClass(name) != nullptr` as "ported":
  `bundle_class_registry.generated.cpp` installs aborting stubs for unported
  Java classes.
- `spd::String` supports `operator+`, not `operator+=`: build descriptions as
  `desc = desc + ...`.
- `MeleeWeapon` lives in `items::weapon::melee::MeleeWeapon`.
- In unit tests, direct calls to `Mob::defenseSkill`/`surprisedBy` require an
  open `Dungeon::level`, and direct calls to
  `getCloser`/`getFurther`/`findPath` require
  `mob->fieldOfView.assign(level->length(), ...)` beforehand.
- Out-of-class nested subclasses: forward-declare `class Sub;` inside
  `class Base { ... };`, then define
  `class Base::Sub : public Base { ... };` after `class Base`'s closing
  `};` (never inside `class Base`).
- `Item` ref ownership in tests: construct `Item` instances via
  `spd::makeRef<T>()` rather than stack allocation whenever
  `Item::selfRef()` (`setCurrent`, etc.) may run.
- `SPD_REGISTER_CLASS` literal syntax: always pass a literal string
  `"com.shatteredpixel..."` directly as the first arg so
  `tools/gen_class_registry.py` recognizes it and omits the unported stub.
- `Char::javaClassName()` vs `isInstanceOf`: `Bundlable`/`Char` exposes
  `javaClassName()`; check runtime Java type names with
  `std::strcmp(ch->javaClassName(), ...) == 0`.

## How to work

```powershell
. D:\temp\toolchain\env.ps1      # portable llvm-mingw + CMake + Ninja
cmake --preset windows-ninja
cmake --build build/windows-ninja --target spd_core spd_pc spd_tests -j8
ctest --test-dir build/windows-ninja -j8 --output-on-failure
build\windows-ninja\bin\spd_pc.exe --selftest   # HAL smoke test
build\windows-ninja\bin\spd_pc.exe --frames 2   # two headless frames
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

1. **Remaining UI seams and art** - the documented per-window TODOs (the
   bestiary entries without a C++ sprite plus the `Messages.get(mob,key)`
   superclass fallback, `WndBag$Placeholder` registry exclusion) and the last
   placeholder HUD/buff art and particle sheets. The
   retrying-atlas tails named in Wave 67 (the lazy
   `ItemSpriteSheet::Icons::film` accessor, the recycled
   `Wound`/`Surprise`/`Ripple` re-texturing and `Chrome`'s pre-install
   nine-patches) are closed.
2. **Remaining tilemap seams** - `GridTileMap` is the only unported tilemap
   class (rendering-only).
3. **RP2350 hardware bring-up** - settle the schematic pinout, compile
   `boards/spd_rp2350.h` against the real SDK, validate the PIO I2S sink on a
   board and validate the Pico HAL (`docs/RP2350.md` walks the pin worksheet
   and the bring-up order).
4. **Remaining loud refusals inside ported classes** - the long-tail
   refusals in actors/mobs, items/artifacts, items/wands and melee, plus the
   tracker hooks each name at its call site.
5. **RP2350 audio** - the Pico HAL stays WAV-only: OGG/MP3 decode is deferred
   by the documented memory budget (`docs/RP2350.md`), so the offline WAV
   staging remains the portable path while the I2S sink waits for hardware.
6. **Docs** - keep this file, `docs/CI.md`, `docs/ASSETS.md`, `docs/SAVES.md`,
   `docs/RP2350.md` and `docs/PORTING.md` current as the tree moves. The
   comment sweep is done: the "emitter pool is unported" notes in the sprite
   headers, the "Pushing is unported" notes
   (`HallsBossLevel.cpp`, `Swarm.cpp`, `GnollGeomancer.h`) and the
   "detachAll is a stub" claims in the item headers were re-checked against
   the code and corrected (the headless absence guards stay); Wave 70 extended
   the sweep to 13 sprite headers, 3 level/mob files and 14 item headers.

Java reference tree (read-only): `E:\整合\项目\spn\shattered-pixel-dungeon`.
