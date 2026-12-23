// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.levels.Level
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/levels/Level.java
//   (1691 lines)
// for the world-state core this batch owns: the tile map and its derived
// arrays, the flag maps, transitions, containers, the save format, and the
// pure geometry/query helpers.
//
// WHAT THIS IS
//   * setSize() (:328-354): every boolean[] map (visited/mapped/heroFOV,
//     passable/losBlocking/flamable/secret/solid/avoid/water/pit, openSpace),
//     the int[] map, and PathFinder.setMapSize.
//   * buildFlagMaps() (:865-913), cleanWalls() (:949-968), updateOpenSpace()
//     (:916-934), updateCellFlags() (:984-1008), set() (:970-982).
//   * transitions: getTransition(Type/int), entrance(), exit() (:553-594).
//   * containers: mobs, heaps, blobs, plants, traps, custom tilemaps,
//     respawner (:184-193, :743).
//   * findMob() (:734-741), randomRespawnCell() (:802-818),
//     randomDestination() (:820-827), fallCell() (:1159-1167).
//   * storeInBundle()/restoreFromBundle() (:370-507) with Java's exact keys.
//   * geometry/query helpers: distance/adjacent/trueDistance (:1541-1560),
//     invalidHeroPos/insideMap (:1562-1576), cellToPoint/pointToCell
//     (:1578-1584), tileName/tileDesc (:1586-1690), levelExplorePercent.
//
// NAME DEVIATIONS (C++ cannot express Java's field/method pairs):
//   * `protected int width/height/length` become width_/height_/length_; the
//     METHODS width()/height()/length() keep Java's names. Same rule Actor.h
//     applied to `time`. `public int entrance/exit` (:176-177) are DROPPED:
//     nothing in the reference tree reads or writes them (every use is a
//     local variable or the same-named methods), and they would collide with
//     entrance()/exit().
//
// REPRESENTATION DECISIONS
//   * Java boolean[] -> spd::game::com::watabou::utils::BoolArray
//     (std::vector<uint8_t>), the port-wide choice (BArray.h): std::vector<bool>
//     is a bit proxy and several of these arrays are handed to BArray.
//   * Java int[] -> std::vector<int32_t>; the Bundle adapters in Level.cpp
//     convert to/from Bundle's std::vector<int> and boolean[] spellings.
//   * Containers hold spd::Ref<T> (Mob, Heap, Blob, Plant, Trap,
//     CustomTilemap, Item, MobSpawner) exactly like Java's references. The
//     save code writes them with Java's exact keys and restores each entry
//     through the class registry; a non-empty container of an unported class
//     still aborts through the registry stub
//     (src/compat/bundle_class_registry.generated.cpp).
//   * transitions is ArrayList<Ref<LevelTransition>> -- LevelTransition IS
//     ported, and the bundle round-trip adopts the registry-created objects
//     into Refs exactly like Char's buffs.
//   * Dungeon::level is Ref<Level>; `Dungeon.level == this` is spelled
//     Dungeon::level.get() == this.
//   * Nullable enums: none here (Feeling is a plain enum), but LevelTransition
//     documents its own optional<Type> fields.
//
// SEAMS for unported dependencies (function pointers installed via set*(),
// Random::setErrorHandler style; nullptr restores the default):
//   * Char.hasProp(ch, Char.Property.LARGE) -- Char.h does not port
//     properties(). Used by randomRespawnCell()/randomDestination(). Default
//     false, which is Java's answer for a null char and for every char that
//     does not carry LARGE (no LARGE mob is ported).
//
// NOT PORTED (each entry says why, and what to do when its batch lands):
//   * create()'s item/feeling prelude is now IMPLEMENTED (Generator landed),
//     but most of the items it names are not: it aborts at the first `new`
//     or Generator selection whose class has no C++ port, after exactly the
//     RNG draws Java makes before that point. The MossyClump/TrapMechanism
//     branch draws both Random.Float() values first and then aborts, because
//     Java pre-generates them. See Level.cpp.
//   * RegularLevel::createItems() is ported end to end (Torch, dried-rose
//     petals, cached rations, lore pages and ebony mimics included). The
//     remaining loud guards are Java's own exceptions (an empty mimic
//     candidate list is an AIOOBE there).
//   * visuals (Group visuals/wallVisuals, addVisuals/addWallVisuals
//     :690-717) -- effects are unported and return no game state.
//   * setTrap() (:1100-1109), uproot()/disarmTrap()/discover() ARE ported (the
//     visual GameScene.updateMap calls are omitted with a comment).
//     plant() (:1057-1093) is ported too: the grass rewrite, the NO_HERBALISM
//     early return, Seed::couch through the registry, the GameScene.updateMap/
//     plantSeed hooks (real statics that no-op without a scene) and the
//     in-range Lotus trigger.
//   * occupyCell()/pressCell() (:1169-1315) -- fully ported: Web,
//     SacrificialFire, Burning/Ooze on water, the Hero talent branch
//     (RejuvenatingSteps furrow/cooldown), Chasm, Door, Piranha, and the full
//     pressCell (traps, high grass, wells, plants, the TimeBubble/timeFreeze
//     delayed presses).
//   * updateFieldOfView() (:1321-1535) -- fully ported, hero sight family
//     included (see the method's note).
//   * activateTransition()/beforeTransition() (:596-649) -- ported (Hero,
//     InterlevelScene, the buffs and the Actor loop all exist). seal()/unseal()
//     (:651-665) are ported too and VIRTUAL: the boss levels override them, so
//     a call through Level& reaches the override.
//   * spawnMob() (:776-800) -- ported: the distance map, createMob/
//     rollForChampion, the wandering state, the random cell retries, the
//     GameScene.add placement and the champion warning. respawnCooldown()/
//     addRespawner() are ported too (DimensionalSundial, MobSpawner,
//     Actor::add( Delayed)).
//   * drop() (:1010-1055) -- the headless state is ported; the ItemSprite and
//     GameScene.add/discard side effects go through the documented
//     GameSceneCheck seam (Level.h) until the scene layer installs it.
//   The 15 concrete Level subclasses -- SewerLevel, SewerBossLevel,
//   PrisonLevel, PrisonBossLevel, CavesLevel, CavesBossLevel, CityLevel,
//   CityBossLevel, HallsLevel, HallsBossLevel, LastLevel, LastShopLevel,
//   MiningLevel, VaultLevel, DeadEndLevel -- each live in their own
//   levels/<Name>.cpp with their own registry entry.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/Point.h"
#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// Unported dependencies of Level.java's full surface. Every one is only ever
// named through a pointer/Ref in this header; the .cpp supplies the loud
// refusals. They are forward-declared in their real Java packages so the
// eventual ports drop in without moving anything.
namespace actors {
class Actor;
class Char;
namespace blobs {
class Blob;
}  // namespace blobs
namespace hero {
class Hero;
}  // namespace hero
namespace mobs {
class Mob;
class MobSpawner;
}  // namespace mobs
}  // namespace actors
namespace effects {
class TargetedCell;
}  // namespace effects
namespace items {
class Heap;
class Item;
}  // namespace items
namespace plants {
class Plant;
}  // namespace plants
namespace tiles {
class CustomTilemap;
}  // namespace tiles
namespace levels {
namespace traps {
class Trap;
}  // namespace traps
}  // namespace levels

namespace levels {

class RegularLevel;

class Level : public spd::Bundlable {
public:
	// Java: public static enum Feeling { NONE, CHASM, WATER, GRASS, DARK,
	//                                  LARGE, TRAPS, SECRETS; } (:127-144)
	// ORDER is the save format (Bundle.getEnum falls back to the first).
	enum class Feeling {
		NONE = 0,
		CHASM = 1,
		WATER = 2,
		GRASS = 3,
		DARK = 4,
		LARGE = 5,
		TRAPS = 6,
		SECRETS = 7,
	};

	// Java's Feeling.values() names, declaration order.
	static const std::array<const char*, 8> FEELING_NAMES;

	// Java: Feeling.title() (:137-139) / Feeling.desc() (:141-143). A scoped
	// enum has no methods, so they become statics taking the constant.
	// NAME DEVIATION: title/desc -> feelingTitle/feelingDesc.
	static spd::String feelingTitle(Feeling feeling);
	static spd::String feelingDesc(Feeling feeling);

	// Java: protected static final float TIME_TO_RESPAWN = 50; (:150).
	// Public: a compile-time constant that tests and subclasses need.
	static constexpr float TIME_TO_RESPAWN = 50.0f;

	// Java: Game.versionCode, the value storeInBundle() writes and
	// restoreFromBundle() gates on. Game (noosa) is not ported; the SPD
	// v4.0.3 build number is fixed here (build.gradle appVersionCode).
	static constexpr int32_t GAME_VERSION_CODE = 932;
	// Java: ShatteredPixelDungeon.v3_1_1 (:376) -- saves older than this are
	// refused ("old save").
	static constexpr int32_t V3_1_1 = 850;

	Level();
	~Level() override = default;

	// ------------------------------------------------------------- fields
	// Java: public int version; (:152)
	int32_t version = 0;

	// Java: public int[] map; (:154) and the boolean[] arrays (:155-161).
	// discoverable is allocated lazily by cleanWalls(), exactly like Java
	// (there is no null here: an empty BoolArray is Java's null).
	std::vector<int32_t> map;
	spd::game::com::watabou::utils::BoolArray visited;
	spd::game::com::watabou::utils::BoolArray mapped;
	spd::game::com::watabou::utils::BoolArray discoverable;

	// Java: public int viewDistance = Dungeon.isChallenged(DARKNESS) ? 2 : 8;
	// (:159). The initial value is set by the constructor (Level.cpp) because
	// Dungeon.h is not visible here.
	int32_t viewDistance = 8;

	// Java: public boolean[] heroFOV; (:161)
	spd::game::com::watabou::utils::BoolArray heroFOV;

	// Java: public boolean[] passable/losBlocking/flamable/secret/solid/
	// avoid/water/pit; (:163-170)
	spd::game::com::watabou::utils::BoolArray passable;
	spd::game::com::watabou::utils::BoolArray losBlocking;
	spd::game::com::watabou::utils::BoolArray flamable;
	spd::game::com::watabou::utils::BoolArray secret;
	spd::game::com::watabou::utils::BoolArray solid;
	spd::game::com::watabou::utils::BoolArray avoid;
	spd::game::com::watabou::utils::BoolArray water;
	spd::game::com::watabou::utils::BoolArray pit;

	// Java: public boolean[] openSpace; (:172)
	spd::game::com::watabou::utils::BoolArray openSpace;

	// Java: public Feeling feeling = Feeling.NONE; (:174)
	Feeling feeling = Feeling::NONE;

	// Java: public ArrayList<LevelTransition> transitions; (:179)
	spd::ArrayList<spd::Ref<features::LevelTransition>> transitions;

	// Java: public boolean locked = false; (:182) -- set when a boss level
	// locks.
	bool locked = false;

	// Java: public HashSet<Mob> mobs; (:184)
	spd::HashSet<spd::Ref<actors::mobs::Mob>> mobs;
	// Java: public SparseArray<Heap> heaps; (:185)
	spd::game::com::watabou::utils::SparseArray<spd::Ref<items::Heap>> heaps;
	// Java: public HashMap<Class<? extends Blob>,Blob> blobs; (:186)
	// The Java Class key is the registry entry (spd::Class), like
	// Statistics.itemTypesDiscovered.
	spd::HashMap<const spd::Class*, spd::Ref<actors::blobs::Blob>> blobs;
	// Java: public SparseArray<Plant> plants; (:187)
	spd::game::com::watabou::utils::SparseArray<spd::Ref<plants::Plant>> plants;
	// Java: public SparseArray<Trap> traps; (:188)
	spd::game::com::watabou::utils::SparseArray<spd::Ref<traps::Trap>> traps;
	// Java: public ArrayList<CustomTilemap> customTiles/customTerrain/
	// customWalls; (:189-191)
	spd::ArrayList<spd::Ref<tiles::CustomTilemap>> customTiles;
	spd::ArrayList<spd::Ref<tiles::CustomTilemap>> customTerrain;
	spd::ArrayList<spd::Ref<tiles::CustomTilemap>> customWalls;

	// Port-only ownership for the saved reticles. Java has no Level field:
	// TargetedCell.cells (a static SparseArray) owns them there. The port's
	// table is a non-owning index (TargetedCell.h), so restoreFromBundle()
	// keeps the Refs here and GameScene::create() adopts them into its
	// targetedCells group. Empty outside load/restore.
	std::vector<spd::Ref<effects::TargetedCell>> targetedCells;

	// Java: public int color1 = 0x004400; public int color2 = 0x88CC44;
	// (:198-199)
	int32_t color1 = 0x004400;
	int32_t color2 = 0x88CC44;

	// -------------------------------------------------------- level setup
	// Java: public void create() (:219-326). PARTIAL -- see the header note.
	virtual void create();

	// Java: public void setSize(int w, int h) (:328-354)
	void setSize(int w, int h);

	// Java: public void reset() (:356-364)
	virtual void reset();

	// Java: public void playLevelMusic() (:366-368) -- no-op by default.
	virtual void playLevelMusic();

	// ------------------------------------------------------------- save
	// Java: @Override public void restoreFromBundle(Bundle) (:370-483)
	void restoreFromBundle(spd::Bundle& bundle) override;
	// Java: @Override public void storeInBundle(Bundle) (:485-507)
	void storeInBundle(spd::Bundle& bundle) const override;

	// ---------------------------------------------------------- geometry
	// Java: public int tunnelTile() (:509-511)
	int tunnelTile() const;

	// Java: public int width()/height()/length() (:513-523)
	int width() const;
	int height() const;
	int length() const;

	// Java: public String tilesTex()/waterTex() (:525-531) -- null by default.
	// Virtual: concrete levels (SewerLevel) override them in Java.
	virtual const char* tilesTex() const;
	virtual const char* waterTex() const;

	// ------------------------------------------------------ subclass hooks
	// Java: abstract protected boolean build(); (:533)
	virtual bool build() = 0;

	// SEAM for `Dungeon.level instanceof RegularLevel` (RockfallTrap.java:65).
	// -fno-rtti has no downcast; RegularLevel overrides this to return itself,
	// exactly like Char::asHero(). nullptr is "not a RegularLevel".
	virtual RegularLevel* asRegularLevel() { return nullptr; }

	// Java: public Mob createMob() (:537-543). Fills mobsToSpawn from
	// MobSpawner::getMobRotation(Dungeon.depth) when empty, then builds the
	// first entry through the class registry (Java's Reflection.newInstance).
	spd::Ref<actors::mobs::Mob> createMob();

	// Java: public void rollForChampion(Mob m) (:545-547). Aborts:
	// ChampionEnemy is unported.
	void rollForChampion(spd::Ref<actors::mobs::Mob> m);

	// Java: abstract protected void createMobs(); (:549)
	virtual void createMobs() = 0;
	// Java: abstract protected void createItems(); (:551)
	virtual void createItems() = 0;

	// -------------------------------------------------------- transitions
	// Java: public int entrance() (:553-559)
	int entrance();
	// Java: public int exit() (:561-567)
	int exit();
	// Java: public LevelTransition getTransition(Type type) (:569-585).
	// Java passes null for "any entrance"; std::nullopt is that null.
	spd::Ref<features::LevelTransition> getTransition(
		std::optional<features::LevelTransition::Type> type);
	// Java: public LevelTransition getTransition(int cell) (:587-594)
	spd::Ref<features::LevelTransition> getTransition(int cell);

	// Java: public boolean activateTransition(Hero, LevelTransition)
	// (:596-612). Ported: the locked gate, beforeTransition(), the
	// InterlevelScene mode/curTransition setup and the scene switch. `hero` is
	// only used by the level subclasses (their SURFACE/branch branches).
	// Virtual: SewerLevel/CityLevel/CavesLevel/MiningLevel/HallsBossLevel/
	// VaultLevel override it in Java and in the port.
	virtual bool activateTransition(
		spd::Ref<actors::hero::Hero> hero,
		spd::Ref<features::LevelTransition> transition);

	// Java: public static void beforeTransition() (:614-649). Ported: the
	// time-freeze/time-bubble press disarm, the non-persistent buff detaches,
	// the immovable stasis ally, and spending every actor's partial turn.
	static void beforeTransition();

	// Java: public void seal()/unseal() (:651-665) -- the `locked` flag plus
	// LockedFloor on Dungeon.hero.
	// VIRTUAL, like every Java method: the boss levels @Override both, so a
	// call through Level& (Goo's Dungeon.level.seal(), DM300::die's unseal,
	// ...) must reach the subclass extras (entrance tiles, music, boss spawn).
	virtual void seal();
	virtual void unseal();

	// Java: public ArrayList<Item> getItemsToPreserveFromSealedResurrect()
	// (:667-688). Fully ported (Level.cpp): HEAP items with Bomb fuses
	// cleared, every mob PinCushion's stuck items, and the hero's active
	// HeavyBoomerang$CircleBack. Virtual: PrisonBossLevel @Overrides it and
	// InterlevelScene calls it through Level&.
	virtual spd::ArrayList<spd::Ref<items::Item>>
	getItemsToPreserveFromSealedResurrect();

	// ------------------------------------------------------ mob management
	// Java: public int mobLimit() (:720-722) -- 0 in the base class.
	virtual int mobLimit() const;

	// Java: public int mobCount() (:724-732). Sums spawningWeight() over the
	// enemy non-miniboss mobs of Dungeon.level (not this level), exactly like
	// Java.
	int mobCount();

	// Java: public Mob findMob(int pos) (:734-741)
	spd::Ref<actors::mobs::Mob> findMob(int pos);

	// Java: public Actor addRespawner() (:745-756). Ported.
	// Virtual like Java: the boss levels, the special end levels and the vault
	// override it to return null, and Dungeon::switchLevel calls it through
	// Level&.
	virtual spd::Ref<actors::Actor> addRespawner();

	// Java: public float respawnCooldown() (:758-774). Ported.
	float respawnCooldown();

	// Java: public boolean spawnMob(int disLimit) (:776-800). Ported: the
	// distance map, createMob/rollForChampion, the random cell retries and
	// the GameScene.add placement (scene sprites are a no-op headlessly).
	bool spawnMob(int disLimit);

	// Java: public int randomRespawnCell(Char ch) (:802-818). `ch` may be
	// null (fallCell passes null), exactly like Java.
	virtual int randomRespawnCell(actors::Char* ch);

	// Java: public int randomDestination(Char ch) (:820-827)
	virtual int randomDestination(actors::Char* ch);

	// Java: public void addItemToSpawn(Item item) (:829-833). Storing a Ref is
	// faithful; the list can only ever hold null-constructed entries today.
	void addItemToSpawn(spd::Ref<items::Item> item);

	// Java: public Item findPrizeItem()/findPrizeItem(Class) (:835-863).
	// Ported: a TrinketCatalyst is returned first, then a random element;
	// the class-filtered form uses Item::isInstanceOf. Removes what it returns.
	spd::Ref<items::Item> findPrizeItem();
	spd::Ref<items::Item> findPrizeItem(const spd::Class* match);

	// ------------------------------------------------------ map / flags
	// Java: public void buildFlagMaps() (:865-913). Virtual: SewerLevel marks
	// its region decorations flamable afterwards.
	virtual void buildFlagMaps();

	// Java: public void updateOpenSpace(int cell) (:916-934)
	void updateOpenSpace(int cell);

	// Java: public void destroy(int pos) (:936-947). Virtual: SewerLevel burns
	// its region decorations into water/floor first.
	virtual void destroy(int pos);

	// Java: public void cleanWalls() (:949-968)
	void cleanWalls();

	// Java: public static void set(int cell, int terrain)
	//       public static void set(int cell, int terrain, Level level)
	// (:970-982). Painter.set's one-line body is inlined (see Level.cpp).
	static void set(int cell, int terrain);
	static void set(int cell, int terrain, Level* level);

	// Java: public void updateCellFlags(int cell) (:984-1008)
	void updateCellFlags(int cell);

	// ------------------------------------------------------ items / traps
	// Java: public Heap drop(Item item, int cell) (:1010-1055).
	// Ported against the real Heap/Item; the sprite work is the scene layer.
	spd::Ref<items::Heap> drop(spd::Ref<items::Item> item, int cell);

	// Java: public Plant plant(Plant.Seed seed, int pos) (:1057-1093).
	// Nullable like Java: null on the NO_HERBALISM path and when an in-range
	// Lotus triggers a plant that lands on a char.
	spd::Ref<plants::Plant> plant(plants::Plant::Seed& seed, int pos);

	// Java: public void uproot(int pos) (:1095-1098)
	void uproot(int pos);

	// Java: public Trap setTrap(Trap trap, int pos) (:1100-1109)
	spd::Ref<traps::Trap> setTrap(spd::Ref<traps::Trap> trap, int pos);

	// Java: public void disarmTrap(int pos) (:1111-1114)
	void disarmTrap(int pos);

	// Java: public void discover(int cell) (:1116-1122)
	void discover(int cell);

	// Java: public boolean setCellToWater(boolean includeTraps, int cell)
	// (:1124-1157)
	bool setCellToWater(bool includeTraps, int cell);

	// Java: public int fallCell(boolean fallIntoPit) (:1159-1167).
	// NOTE: Java ignores the parameter; so does the port (kept for the
	// signature).
	virtual int fallCell(bool fallIntoPit);

	// Java: public void occupyCell(Char ch) (:1169-1230). Fully ported: Web,
	// SacrificialFire Marked, Burning/Ooze act() on water, the Hero
	// RejuvenatingSteps talent branch, Chasm (hero/mob fall), Door and the
	// Piranha dry-land death. See Level.cpp.
	// Virtual like Java: PrisonLevel, the boss levels and the vault override it
	// (Char::move and every item/actor call go through Level&).
	virtual void occupyCell(actors::Char& ch);

	// Java: public void pressCell(int cell) (:1233-1235) -> the private
	// pressCell(cell, hard). Fully ported: traps, high grass, wells, doors,
	// the delayed TimeBubble/timeFreeze presses, the plant press and the
	// hard-press Web clearing.
	void pressCell(int cell);

	// Java: public void updateFieldOfView(Char c, boolean[] fieldOfView)
	// (:1321-1535). Fully ported: ShadowCaster, the grass-sight copy for
	// Hero/WARDEN, YogFist.SoiledFist and GnollGeomancer, SmokeScreen's fog,
	// the hero's FARSIGHT/EyeOfNewt range and MindVision/MagicalSight sense
	// radius, EAGLE_EYE, mind vision/awareness/heap-seen. See Level.cpp.
	void updateFieldOfView(actors::Char& c,
	                       spd::game::com::watabou::utils::BoolArray& fieldOfView);

	// Java: public float levelExplorePercent(int depth) (:1537-1539) -- 0 in
	// the base class.
	virtual float levelExplorePercent(int depth);

	// ----------------------------------------------------------- geometry
	// Java: public int distance(int a, int b) (:1541-1547)
	int distance(int a, int b) const;
	// Java: public boolean adjacent(int a, int b) (:1549-1551)
	bool adjacent(int a, int b) const;
	// Java: public float trueDistance(int a, int b) (:1553-1560)
	float trueDistance(int a, int b) const;

	// Java: public boolean invalidHeroPos(int tile) (:1562-1568).
	// Virtual like Java: CavesBossLevel, CityBossLevel and MiningLevel override
	// it, and Dungeon::switchLevel calls it through Level&.
	virtual bool invalidHeroPos(int tile) const;
	// Java: public boolean insideMap(int tile) (:1570-1576)
	bool insideMap(int tile) const;

	// Java: public Point cellToPoint(int cell) (:1578-1580)
	spd::game::com::watabou::utils::Point cellToPoint(int cell) const;
	// Java: public int pointToCell(Point p) (:1582-1584)
	int pointToCell(const spd::game::com::watabou::utils::Point& p) const;

	// -------------------------------------------------------- descriptive
	// Java: public String tileName(int tile) (:1586-1649). Virtual: SewerLevel
	// names its own region decoration.
	virtual spd::String tileName(int tile);
	// Java: public String tileDesc(int tile) (:1651-1690)
	virtual spd::String tileDesc(int tile);

	// ------------------------------------------------------------------
	// SEAM: Char.hasProp(ch, Char.Property.LARGE) (Char.java:1459).
	// Char.h does not port properties(); default false (Java for null and for
	// every non-LARGE char). The Char port installs the real predicate.
	// `ch` may be null (fallCell passes null), so the check must be
	// null-safe exactly like Java's hasProp.
	// ------------------------------------------------------------------
	typedef bool (*CharLargeCheck)(const actors::Char* ch);
	static void setCharLargeCheck(CharLargeCheck check);

	// ------------------------------------------------------------------
	// SEAM: `ShatteredPixelDungeon.scene() instanceof GameScene`
	// (Level.java:1050) and the GameScene.add(Heap) side effect
	// (heap.autoExplored, :1035). The scenes layer installs the real check
	// once it is wired; the default is false, which is Java's answer when no
	// GameScene exists (level generation runs while InterlevelScene is up,
	// so autoExplored stays false there too).
	// ------------------------------------------------------------------
	typedef bool (*GameSceneCheck)();
	static void setGameSceneCheck(GameSceneCheck check);

protected:
	// Java: protected int width/height/length (:146-148) -- renamed with a
	// trailing underscore because Java also has width()/height()/length().
	int32_t width_ = 0;
	int32_t height_ = 0;
	int32_t length_ = 0;

	// Java: protected ArrayList<Item> itemsToSpawn = new ArrayList<>(); (:193)
	spd::ArrayList<spd::Ref<items::Item>> itemsToSpawn;

private:
	// Java: private ArrayList<Class<?extends Mob>> mobsToSpawn (:535).
	spd::ArrayList<const spd::Class*> mobsToSpawn;

	// Java: private MobSpawner respawner; (:743)
	spd::Ref<actors::mobs::MobSpawner> respawner;

	// Java: private void pressCell(int cell, boolean hard) (:1239-1315).
	void pressCell(int cell, bool hard);
};

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
