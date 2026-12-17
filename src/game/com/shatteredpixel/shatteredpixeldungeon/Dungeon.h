// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.Dungeon
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/Dungeon.java
//   (1096 lines)
// for the world state this batch owns:
//
//   * the run statics: challenges, hero, level, quickslot, depth, branch, gold,
//     energy, generatedLevels, droppedItems, seed (:182-214);
//   * LimitedDrops (:104-180) -- the mutable count per limited drop, with
//     Java's exact enum-constant names as the save keys;
//   * isChallenged() (:289-291), levelHasBeenGenerated() (:293-295);
//   * the depth/branch helpers: shopOnLevel/bossLevel/scalingDepth
//     (:433-453), posNeeded/souNeeded/asNeeded/enchStoneNeeded/
//     intStoneNeeded/trinketCataNeeded/labRoomNeeded (:529-599);
//   * seedCurDepth/seedForDepth (:414-431);
//   * newLevel()'s depth/branch -> level class table (:297-404), with every
//     level class going through the save registry's unportedClass() stub;
//   * dropToChasm() (:520-527).
//
// NEW GAME
//   newGame() is the headless new-game entry: the representable subset of
//   init() (:233-287), the hero creation (:281-286) and the depth-1 level
//   InterlevelScene builds afterwards (newLevel() + switchLevel(level, -1)).
//   The concrete SewerLevel is still a registry stub, so the starter floor is
//   a RegularLevel built directly (see Dungeon.cpp). resetRun() drops the run
//   again; it is a port addition, not a Java method.
//
// WHAT IS STILL A STUB (loud, documented, naming the missing classes):
//   The save/load stack (saveGame/saveLevel/saveAll/loadGame/loadLevel/
//   deleteGame/preview) is now ported on top of Bundle/FileUtils; the few
//   bundle members whose owning system is unported are skipped with a TODO
//   at the call site (scroll/potion/ring identification handlers).
//   Items' identification tables (the Scroll/Potion/Ring handlers),
//   QuickSlotButton and the Toolbar are unported; a silent no-op
//   would look like a working save/observe, which is exactly the failure mode
//   the stubs exist to prevent. See each declaration.
//
// FIELD TYPES
//   * hero: Ref<Hero> (actors are Ref-owned, compat.h). It is installed by
//     newGame() and null outside a run; the full Hero port lives in
//     actors/hero/Hero.h.
//   * level: Ref<Level>. Java's `Dungeon.level == this` comparisons become
//     Dungeon::level.get() == this.
//   * droppedItems: SparseArray<ArrayList<Ref<Item>>> -- Java is
//     SparseArray<ArrayList<Item>>; Item is forward-declared, so only the
//     container shape and dropToChasm() are usable today.
//   * chapters: HashSet<int32_t> (Java HashSet<Integer>; the ints are never
//     null). customSeedText: spd::String (Java String).
//
// NOT PORTED (no ported caller and every one needs unported classes):
//   QuickSlotButton/Toolbar state (:259-261).
//   updateLevelExplored() (:890-894) is ported except the
//   RegularLevel::levelExplorePercent() call (a loud stub outside this file).
//   fail()/win() (:872-888) ARE ported now (the cause is reduced to its Class);
//   their many Java call sites in other files still refuse.
//   findPassable()/findPath()/findStep()/flee() (:1034-1094) ARE ported now
//   (the Mob batch landed): they need Char.modifyPassable(), Char.hasProp(),
//   the Amok/Terror/Dread name queries and PathFinder, all of which exist.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/QuickSlot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/SparseArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

// Unported dependencies, forward-declared in their Java packages.
namespace actors {
class Char;
namespace hero {
class Hero;
}  // namespace hero
}  // namespace actors
namespace items {
class Item;
}  // namespace items
namespace levels {
class Level;
class RegularLevel;
}  // namespace levels

class Dungeon {
public:
	// Java: public static enum LimitedDrops { ... } (Dungeon.java:104-180).
	//
	// REPRESENTATION DECISION: Java's enum constants are objects carrying a
	// mutable `public int count`, and the game reads/writes
	// `LimitedDrops.STRENGTH_POTIONS.count` directly. A C++ enum class has no
	// per-constant state, so each Java constant becomes a static instance of
	// this class -- `Dungeon::LimitedDrops::STRENGTH_POTIONS.count++` keeps
	// the Java spelling, and values() is an array of pointers in declaration
	// order (Java's values() order, which is also the save key order).
	class LimitedDrops {
	public:
		// Java: the enum constant's own name(); the save keys.
		const char* name = "";
		// Java: public int count = 0;
		int count = 0;

		// Java: public boolean dropped() { return count != 0; } (:150-152)
		bool dropped() const;
		// Java: public void drop() { count = 1; } (:153-155)
		void drop();

		// The 29 constants, declaration order (:106-145). Every one is a
		// distinct static object, exactly like the Java enum instances.
		static LimitedDrops STRENGTH_POTIONS;
		static LimitedDrops UPGRADE_SCROLLS;
		static LimitedDrops ARCANE_STYLI;
		static LimitedDrops ENCH_STONE;
		static LimitedDrops INT_STONE;
		static LimitedDrops TRINKET_CATA;
		static LimitedDrops LAB_ROOM;
		static LimitedDrops SWARM_HP;
		static LimitedDrops NECRO_HP;
		static LimitedDrops BAT_HP;
		static LimitedDrops WARLOCK_HP;
		static LimitedDrops COOKING_HP;
		static LimitedDrops BLANDFRUIT_SEED;
		static LimitedDrops SLIME_WEP;
		static LimitedDrops SKELE_WEP;
		static LimitedDrops THEIF_MISC;
		static LimitedDrops GUARD_ARM;
		static LimitedDrops SHAMAN_WAND;
		static LimitedDrops DM200_EQUIP;
		static LimitedDrops GOLEM_EQUIP;
		static LimitedDrops VELVET_POUCH;
		static LimitedDrops SCROLL_HOLDER;
		static LimitedDrops POTION_BANDOLIER;
		static LimitedDrops MAGICAL_HOLSTER;
		static LimitedDrops LORE_SEWERS;
		static LimitedDrops LORE_PRISON;
		static LimitedDrops LORE_CAVES;
		static LimitedDrops LORE_CITY;
		static LimitedDrops LORE_HALLS;

		// Java: values(), declaration order, as stable pointers.
		static const std::array<LimitedDrops*, 29>& values();

		// Java: public static void reset() (:157-161)
		static void reset();
		// Java: public static void store(Bundle) (:163-167)
		static void store(spd::Bundle& bundle);
		// Java: public static void restore(Bundle) (:169-178)
		static void restore(spd::Bundle& bundle);
	};

	// ------------------------------------------------------------- statics
	// Java: public static int challenges; (:182)
	static int32_t challenges;
	// Java: public static float mobsToChampion; (:183)
	static float mobsToChampion;

	// Java: public static Hero hero; (:185)
	static spd::Ref<actors::hero::Hero> hero;
	// Java: public static Level level; (:186)
	static spd::Ref<levels::Level> level;

	// Java: public static QuickSlot quickslot = new QuickSlot(); (:188)
	// Ported: QuickSlot is a plain value type, so the Java object reference is
	// the static object itself.
	static QuickSlot quickslot;

	// Java: public static int depth; (:190)
	static int32_t depth;
	// Java: public static int branch; (:194)
	static int32_t branch;

	// Java: public static ArrayList<Integer> generatedLevels (:197)
	static spd::ArrayList<int32_t> generatedLevels;

	// Java: public static int gold; (:199) / public static int energy; (:200)
	static int32_t gold;
	static int32_t energy;

	// Java: public static HashSet<Integer> chapters; (:202)
	static spd::HashSet<int32_t> chapters;

	// Java: public static SparseArray<ArrayList<Item>> droppedItems; (:204)
	static spd::game::com::watabou::utils::SparseArray<
		spd::ArrayList<spd::Ref<items::Item>>>
		droppedItems;

	// Java: public static int initialVersion; (:208) / public static int
	// version; (:209)
	static int32_t initialVersion;
	static int32_t version;

	// Java: public static boolean daily/dailyReplay; (:210-211)
	static bool daily;
	static bool dailyReplay;
	// Java: public static String customSeedText = ""; (:212)
	static spd::String customSeedText;
	// Java: public static long seed; (:213) / public static long lastPlayed;
	// (:214)
	static int64_t seed;
	static int64_t lastPlayed;

	// --------------------------------------------------------------- setup
	// Java: public static void initSeed() (:217-231). Ported: the daily seed
	// (with its UTC date text), the custom seed text and a random seed.
	static void initSeed();

	// Java: public static void init() (:233-287). Ported including the
	// identification tables (Scroll.initLabels/Potion.initColors/Ring.initGems)
	// and the hero creation: Hero::live() runs, the hero-as-Char provider is
	// installed (Dungeon.h heroChar()) and GamesInProgress.selectedClass
	// initialises the hero. The quickslot/toolbar UI part is a seam.
	static void init();

	// ------------------------------------------------------------- new game
	// Headless new-game entry: the representable subset of init()
	// (:233-287), the hero creation (:281-286) and the depth-1 level that
	// InterlevelScene would build next (newLevel() :297-404 then
	// switchLevel(level, -1) :464-518).
	//
	// A daily run derives its seed through initSeed(); a custom seed text is
	// converted with DungeonSeed. Otherwise the caller's Dungeon::seed is
	// used. The starter floor is still built directly (RegularLevel) rather
	// than through newLevel(), because full level generation still aborts on
	// unported steps (Level::findPrizeItem); its save identity is the real
	// SewerLevel class name, so a saved floor 1 restores through the
	// registered SewerLevel. See Dungeon.cpp for every deviation.
	//
	// Returns the built starter level, the same object as Dungeon::level.
	static spd::Ref<levels::RegularLevel> newGame(
		actors::hero::HeroClass heroClass);
	// Java's GamesInProgress.selectedClass is unported; this overload picks
	// HeroClass::WARRIOR.
	static spd::Ref<levels::RegularLevel> newGame();

	// Drops the current run (hero, level, quickslot, limited drops, generated
	// levels, dropped items, chapters) and the hero-char seam. A port
	// addition, not a Java method: Java relies on GC and on init()
	// overwriting the statics. Shell and tests call it to re-enter a run.
	static void resetRun();

	// The RegularLevel newGame() built (the same object as level while that
	// run is current), or null. A -fno-rtti way to inspect the concrete type.
	static spd::Ref<levels::RegularLevel> starterLevel();

	// Java: public static boolean isChallenged(int mask) (:289-291)
	static bool isChallenged(int32_t mask);

	// Java: public static boolean levelHasBeenGenerated(int depth, int branch)
	// (:293-295)
	static bool levelHasBeenGenerated(int depth, int branch);

	// Java: public static Level newLevel() (:297-404).
	//
	// Returns Ref<Level> (Java's GC owned it; the caller adopts it). The
	// class selection goes through spd::newInstance(), i.e. the generated
	// save registry: every concrete level class is still an unportedClass()
	// stub that aborts with its Java name, so no half-ported level can ever
	// be returned. When a class is ported and registered, the rest of the
	// Java body (generatedLevels, Statistics, create()) is already here and
	// runs.
	static spd::Ref<levels::Level> newLevel();

	// The depth/branch -> Java class name switch extracted VERBATIM from
	// newLevel() (:303-375) so the table is testable without porting a level.
	// Behaviour is identical: branch 0 has the ten-region ladder, branch 1
	// the Mining/Vault floors, everything else DeadEndLevel.
	static const char* levelClassName(int depth, int branch);

	// Java: public static void resetLevel() (:406-412)
	static void resetLevel();

	// Java: public static long seedCurDepth() (:414-416)
	static int64_t seedCurDepth();

	// Java: public static long seedForDepth(int depth, int branch)
	// (:418-431) -- pushes the run seed, walks depth+30*branch draws, takes
	// one more, pops. Fully ported and pinned by test_dungeon.cpp.
	static int64_t seedForDepth(int depth, int branch);

	// Java: public static boolean shopOnLevel() (:433-435)
	static bool shopOnLevel();

	// Java: public static boolean bossLevel() (:437-439) /
	// public static boolean bossLevel(int depth) (:441-443)
	static bool bossLevel();
	static bool bossLevel(int depth);

	// Java: public static int scalingDepth() (:447-453). 26 while the hero has
	// an AscensionChallenge buff, otherwise the current depth.
	static int32_t scalingDepth();

	// Java: public static boolean interfloorTeleportAllowed() (:455-462).
	// Level checks are ported (exact class-name compare for Mining/Vault, see
	// the .cpp); a non-null hero aborts, because belongings/Amulet are
	// unported.
	static bool interfloorTeleportAllowed();

	// Java: public static void switchLevel(Level, int pos) (:464-518).
	// Ported: the transition-based position resolution, map-size setup, hero
	// placement, AscensionChallenge and ally restore, Actor::init,
	// addRespawner, the mob displacement loop, Light's view distance, the
	// hero action reset and observe(). saveAll() stays a documented seam
	// (the save stack is unported). A null hero refuses loudly (Java NPEs).
	static void switchLevel(spd::Ref<levels::Level> level, int32_t pos);

	// Java: public static void dropToChasm(Item item) (:520-527).
	// Ported: the droppedItems map is keyed by depth and holds Refs.
	static void dropToChasm(spd::Ref<items::Item> item);

	// ------------------------------------------------- pathing (:1025-1094)
	// Java keeps one shared scratch `passable` array; findPassable returns it
	// and callers (Dungeon.flee) mutate it, so the port returns a reference
	// too.
	//
	// `vis` is any Java boolean[] (the char's fieldOfView): BoolArray.
	// Java: public static boolean[] findPassable(Char, boolean[] pass,
	//         boolean[] vis, boolean chars) (:1034-1036)
	static spd::game::com::watabou::utils::BoolArray& findPassable(
		actors::Char& ch, spd::game::com::watabou::utils::BoolArray& pass,
		spd::game::com::watabou::utils::BoolArray& vis, bool chars);
	// Java: findPassable(..., boolean considerLarge) (:1038-1061)
	static spd::game::com::watabou::utils::BoolArray& findPassable(
		actors::Char& ch, spd::game::com::watabou::utils::BoolArray& pass,
		spd::game::com::watabou::utils::BoolArray& vis, bool chars,
		bool considerLarge);
	// Java: public static PathFinder.Path findPath(Char, int, boolean[],
	//         boolean[], boolean) (:1063-1067). Java's null is an empty
	//         optional (PathFinder::find never yields an empty path on
	//         success).
	static std::optional<spd::game::com::watabou::utils::PathFinder::Path>
	findPath(actors::Char& ch, int to,
	         spd::game::com::watabou::utils::BoolArray& pass,
	         spd::game::com::watabou::utils::BoolArray& vis, bool chars);
	// Java: public static int findStep(Char, int, boolean[], boolean[],
	//         boolean) (:1069-1077)
	static int findStep(actors::Char& ch, int to,
	                    spd::game::com::watabou::utils::BoolArray& pass,
	                    spd::game::com::watabou::utils::BoolArray& visible,
	                    bool chars);
	// Java: public static int flee(Char, int, boolean[], boolean[],
	//         boolean) (:1079-1094)
	static int flee(actors::Char& ch, int from,
	                spd::game::com::watabou::utils::BoolArray& pass,
	                spd::game::com::watabou::utils::BoolArray& visible,
	                bool chars);

	// ------------------------------------------------------------------
	// SEAM: Dungeon.hero as a Char (Dungeon.java:185).
	//
	// Hero is only forward-declared in this header, so `Ref<Hero> hero`
	// cannot be read as a Char from a translation unit that does not include
	// Hero.h. Code that needs only Char-level access to the hero (Mob's AI,
	// Level's FOV) asks heroChar() instead. Default: nullptr, matching "no
	// hero". newGame() installs a provider returning its hero; tests may
	// install a stand-in Char. If `hero` is set while no provider is
	// installed, heroChar() refuses loudly (an unreadable hero is a wiring
	// bug, not "no hero").
	// ------------------------------------------------------------------
	typedef actors::Char* (*HeroCharProvider)();
	static void setHeroCharProvider(HeroCharProvider provider);
	static actors::Char* heroChar();


	// ------------------------------------------------- limited drop helpers
	// The five helpers below are fully ported: they depend only on
	// LimitedDrops' counts, depth and com.watabou.utils.Random.
	//
	// Java: public static boolean posNeeded() (:529-543)
	static bool posNeeded();
	// Java: public static boolean souNeeded() (:545-554)
	static bool souNeeded();
	// Java: public static boolean asNeeded() (:556-564)
	static bool asNeeded();
	// Java: public static boolean enchStoneNeeded() (:566-577)
	static bool enchStoneNeeded();
	// Java: public static boolean intStoneNeeded() (:579-582)
	static bool intStoneNeeded();
	// Java: public static boolean trinketCataNeeded() (:584-587)
	static bool trinketCataNeeded();
	// Java: public static boolean labRoomNeeded() (:589-599)
	static bool labRoomNeeded();

	// ------------------------------------------------------------ save/load
	// Ported from Dungeon.java:624-870 on top of the Bundle/FileUtils layer.
	// The slot layout is GamesInProgress' (game%d/game.dat,
	// depth%d[-branch%d].dat) and docs/SAVES.md documents the bundle format.
	//
	// Java throws IOException; this build has no exceptions, so a failing
	// read/write is recorded in saveLoadError (a port addition) and the
	// caller decides what to do -- InterlevelScene shows Java's error window.
	// Individual Bundle members whose owning system is still unported are
	// skipped with a TODO at the call site (scrolls/potions/rings
	// identification handlers today).

	// PORT ADDITION: the message of the last save/load failure ("" on
	// success). Java throws IOException; the no-exceptions port records it
	// here so InterlevelScene can show Java's WndError.
	static spd::String saveLoadError;

	// Java: public static void saveGame(int save) (:624-697)
	static void saveGame(int save);
	// Java: public static void saveLevel(int save) throws IOException
	// (:699-704)
	static void saveLevel(int save);
	// Java: public static void saveAll() throws IOException (:706-717)
	static void saveAll();
	// Java: public static void loadGame(int save) throws IOException (:719-721)
	static void loadGame(int save);
	// Java: public static void loadGame(int save, boolean fullLoad)
	// (:723-824)
	static void loadGame(int save, bool fullLoad);
	// Java: public static Level loadLevel(int save) throws IOException
	// (:826-840). Returns null when the file or the level member is missing
	// (Java throws IOException).
	static spd::Ref<levels::Level> loadLevel(int save);
	// Java: public static void deleteGame(int save, boolean deleteLevels)
	// (:842-856)
	static void deleteGame(int save, bool deleteLevels);

	// Java: public static void preview(GamesInProgress.Info, Bundle)
	// (:858-870).
	static void preview(GamesInProgress::Info& info, spd::Bundle& bundle);
	// PORT-ONLY reduced overload, pinned as a fatal path by tests/dungeon/
	// test_dungeon_fatal.cpp: the real preview needs a GamesInProgress::Info,
	// so this no-argument form keeps refusing loudly instead of silently
	// doing nothing.
	static void preview();

	// Java: public static void updateLevelExplored() (:890-894). Ported:
	// only the branch/RegularLevel/boss-level guard remains (levelExplorePercent
	// is implemented by RegularLevel).
	static void updateLevelExplored();

	// Java: public static void fail( Object cause ) (:872-878) /
	// public static void win( Object cause ) (:880-888). The Object cause is
	// reduced to its Class, which is all Rankings::Record keeps (the same
	// reduction Rankings::submit documents).
	static void fail(const spd::Class* cause);
	static void win(const spd::Class* cause);

	// -------------------------------------------------------------- observe
	// Java: public static void observe() (:897-906) and
	// public static void observe(int dist) (:908-1022). Ported: the sight
	// radius (FARSIGHT/MagicalSight), the field-of-view refresh (the base
	// sight cast is mirrored in the .cpp while Level's hero branch is a
	// seam), the visited union, adjacent cells and the Awareness heap
	// reveal. GameScene.updateFog and the remaining buff-driven reveals are
	// documented seams. A null hero refuses loudly (Java NPEs).
	static void observe();
	static void observe(int dist);

	// TEST SEAM: a caller that must not run the sight bookkeeping
	// (Light::attachTo/detach in a world without a hero) installs a recording
	// no-op here. nullptr (the default) runs the ported body. The same
	// pattern as setHeroCharProvider().
	typedef void (*ObserveHook)();
	static void setObserveHookForTest(ObserveHook hook);
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
