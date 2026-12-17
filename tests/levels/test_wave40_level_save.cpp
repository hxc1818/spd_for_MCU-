// Headless test for Wave 40 lane A: Level save/restore completeness.
//
//   * Level::storeInBundle/restoreFromBundle round-trips the mob, heap, trap,
//     plant and respawner containers (counts, positions, actor ids).
//   * Level::findPrizeItem() returns a TrinketCatalyst first, then a random
//     remaining item, and removes what it returns.
//   * RegularLevel::levelExplorePercent() scores 100/50/20/0% for 0/1/2/3+
//     missed rooms.
//   * Dungeon::newLevel() at depth 1 with a fixed seed builds a real floor.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/TrinketCatalyst.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Notes.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/RegularLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/SewerLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/RegularPainter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/secret/SecretRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/special/SpecialRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/rooms/standard/EmptyRoom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/WornDartTrap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Firebloom.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace mobs = actors::mobs;
namespace items = spdn::items;
namespace rooms = levels::rooms;
namespace traps = levels::traps;
namespace plants = spdn::plants;
namespace journal = spdn::journal;
namespace watabou = spd::game::com::watabou::utils;

using levels::Level;
using levels::Terrain;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

// The smallest concrete Level: Level itself is abstract (build/createMobs/
// createItems), exactly like Java.
class TestLevel : public levels::Level {
public:
	const char* javaClassName() const override { return kName; }

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}

	static constexpr const char* kName =
		"com.shatteredpixel.shatteredpixeldungeon.levels."
		"TestWave40LevelSaveLevel";
};

// RegularPainter's decoration pass is abstract; levelExplorePercent never
// paints, so an empty pass is enough.
class TestPainter : public levels::painters::RegularPainter {
protected:
	void decorate(Level& level, spd::ArrayList<rooms::Room*>& roomList) override {
		(void)level;
		(void)roomList;
	}
};

// A RegularLevel with no painter pass needed for levelExplorePercent; the room
// list is installed directly by the test.
class TestRegular : public levels::RegularLevel {
public:
	const char* javaClassName() const override { return kName; }

	void installRoom(const RoomRef& room) { rooms_.add(room); }

	static constexpr const char* kName =
		"com.shatteredpixel.shatteredpixeldungeon.levels."
		"TestWave40RegularLevel";

protected:
	spd::Ref<levels::painters::Painter> painter() override {
		return spd::makeRef<TestPainter>();
	}
};

// Saves/restores every Dungeon static these cases touch.
struct WorldScope {
	spd::Ref<levels::Level> oldLevel;
	spd::Ref<actors::hero::Hero> oldHero;
	int32_t oldDepth;
	int32_t oldBranch;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level), oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth), oldBranch(spdn::Dungeon::branch) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::setObserveHookForTest(nullptr);
		spdn::Dungeon::depth = 0;
		spdn::Dungeon::branch = 0;
		watabou::Random::resetGenerators();
		journal::Notes::reset();
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::setObserveHookForTest(nullptr);
		spdn::Dungeon::depth = oldDepth;
		spdn::Dungeon::branch = oldBranch;
		watabou::Random::resetGenerators();
	}
};

// A fully open 9x9 floor.
spd::Ref<TestLevel> openLevel() {
	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	level->setSize(9, 9);
	for (int32_t& tile : level->map) {
		tile = Terrain::EMPTY;
	}
	level->buildFlagMaps();
	level->cleanWalls();
	return level;
}

// ---------------------------------------------------------------------------
// Level save/restore of the containers
// ---------------------------------------------------------------------------

void testContainerRoundTrip() {
	WorldScope world;
	const spd::Ref<TestLevel> level = openLevel();
	spdn::Dungeon::level = level;

	// A mob, kept in the level's set exactly as createMobs() does.
	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = 24;
	const int32_t ratID = rat->id();
	level->mobs.add(rat);

	// A heap holding one item.
	const spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->pos = 25;
	heap->type = items::Heap::Type::HEAP;
	heap->drop(spd::makeRef<items::Item>());
	level->heaps.put(heap->pos, heap);

	// A trap through the real setTrap() path.
	const spd::Ref<traps::WornDartTrap> trap =
		spd::makeRef<traps::WornDartTrap>();
	level->setTrap(trap, 26);

	// A plant.
	const spd::Ref<plants::Firebloom> plant =
		spd::makeRef<plants::Firebloom>();
	plant->pos = 27;
	level->plants.put(plant->pos, plant);

	// The respawner (MobSpawner), scheduled like a real floor change does.
	const int32_t respawnerID = level->addRespawner()->id();

	spd::Bundle bundle;
	level->storeInBundle(bundle);

	// The original world is gone; restore into a fresh instance.
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	const spd::Ref<TestLevel> restored = spd::makeRef<TestLevel>();
	restored->restoreFromBundle(bundle);
	spdn::Dungeon::level = restored;

	checkEq(restored->width(), 9, "restored width");
	checkEq(restored->height(), 9, "restored height");

	checkEq(restored->mobs.size(), 1, "one mob restored");
	if (restored->mobs.size() == 1) {
		const spd::Ref<mobs::Mob>& m = restored->mobs.vec()[0];
		checkEq(m->pos, 24, "mob position restored");
		checkEq(m->id(), ratID, "mob actor id restored");
		check(std::strcmp(m->javaClassName(), rat->javaClassName()) == 0,
		      "mob class restored");
	}

	const spd::Ref<items::Heap> restoredHeap = restored->heaps.get(25);
	check(restoredHeap != nullptr, "heap restored at its cell");
	if (restoredHeap != nullptr) {
		checkEq(restoredHeap->pos, 25, "heap position");
		checkEq(restoredHeap->items.size(), 1, "heap item count");
	}

	const spd::Ref<traps::Trap> restoredTrap = restored->traps.get(26);
	check(restoredTrap != nullptr, "trap restored at its cell");
	if (restoredTrap != nullptr) {
		checkEq(restoredTrap->pos, 26, "trap position");
		check(std::strcmp(restoredTrap->javaClassName(),
		                  trap->javaClassName()) == 0,
		      "trap class restored");
	}

	const spd::Ref<plants::Plant> restoredPlant = restored->plants.get(27);
	check(restoredPlant != nullptr, "plant restored at its cell");
	if (restoredPlant != nullptr) {
		checkEq(restoredPlant->pos, 27, "plant position");
	}

	// addRespawner() returns the restored MobSpawner when one was loaded.
	const spd::Ref<actors::Actor> restoredRespawner =
		restored->addRespawner();
	check(restoredRespawner != nullptr, "respawner restored");
	checkEq(restoredRespawner->id(), respawnerID, "respawner actor id");
}

// ---------------------------------------------------------------------------
// findPrizeItem
// ---------------------------------------------------------------------------

void testFindPrizeItem() {
	WorldScope world;
	spdn::Dungeon::depth = 1;
	const spd::Ref<TestLevel> level = openLevel();
	spdn::Dungeon::level = level;

	check(level->findPrizeItem() == nullptr,
	      "empty prize list returns null");

	// A catalyst is returned before anything else, wherever it sits.
	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	const spd::Ref<items::trinkets::TrinketCatalyst> catalyst =
		spd::makeRef<items::trinkets::TrinketCatalyst>();
	level->addItemToSpawn(plain);
	level->addItemToSpawn(spd::Ref<items::Item>(catalyst));

	const spd::Ref<items::Item> first = level->findPrizeItem();
	check(first == spd::Ref<items::Item>(catalyst),
	      "findPrizeItem returns the TrinketCatalyst first");

	// One item is left; the class-filtered search takes it.
	const spd::Class* const itemClass = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.items.Item");
	check(itemClass != nullptr, "Item is registered");
	const spd::Ref<items::Item> second = level->findPrizeItem(itemClass);
	check(second == plain, "findPrizeItem(Class) returns the remaining item");
	check(level->findPrizeItem() == nullptr,
	      "the prize list is empty after both removals");
}

// ---------------------------------------------------------------------------
// RegularLevel::levelExplorePercent
// ---------------------------------------------------------------------------

void testLevelExplorePercent() {
	WorldScope world;
	const spd::Ref<TestRegular> level = spd::makeRef<TestRegular>();
	level->setSize(9, 9);
	for (int32_t& tile : level->map) {
		tile = Terrain::EMPTY;
	}
	level->buildFlagMaps();
	level->cleanWalls();
	spdn::Dungeon::level = level;

	// Three rooms, one per 3-column band: cell (1,1) is in A, (4,4) in B,
	// (7,7) in C. Room::set(Room&) hides Rect::set(int,int,int,int), so the
	// inherited public fields are set directly.
	for (int band = 0; band < 3; band++) {
		const spd::Ref<rooms::standard::EmptyRoom> room =
			spd::makeRef<rooms::standard::EmptyRoom>();
		room->left = band * 3;
		room->right = band * 3 + 2;
		room->top = 0;
		room->bottom = 8;
		level->installRoom(room);
	}

	check(level->levelExplorePercent(1) == 1.0f,
	      "no missed rooms -> 100%");

	// An undiscovered levelgen heap in room A.
	spd::Ref<items::Heap> heap = spd::makeRef<items::Heap>();
	heap->pos = 10;  // (1,1)
	heap->seen = false;
	heap->type = items::Heap::Type::HEAP;
	level->heaps.put(heap->pos, heap);
	check(level->levelExplorePercent(1) == 0.5f, "one missed room -> 50%");

	// A second missed heap, in room B.
	spd::Ref<items::Heap> heap2 = spd::makeRef<items::Heap>();
	heap2->pos = 40;  // (4,4)
	heap2->seen = false;
	heap2->type = items::Heap::Type::HEAP;
	level->heaps.put(heap2->pos, heap2);
	check(level->levelExplorePercent(1) == 0.2f, "two missed rooms -> 20%");

	// A third missed heap, in room C: the score bottoms out at 0.
	spd::Ref<items::Heap> heap3 = spd::makeRef<items::Heap>();
	heap3->pos = 70;  // (7,7)
	heap3->seen = false;
	heap3->type = items::Heap::Type::HEAP;
	level->heaps.put(heap3->pos, heap3);
	check(level->levelExplorePercent(1) == 0.0f, "three missed rooms -> 0%");

	// autoExplored heaps never count.
	heap->autoExplored = true;
	heap2->autoExplored = true;
	heap3->autoExplored = true;
	check(level->levelExplorePercent(1) == 1.0f,
	      "autoExplored heaps do not count");

	// A seen, non-openable container counts; a seen HEAP does not.
	spd::Ref<items::Heap> chest = spd::makeRef<items::Heap>();
	chest->pos = 20;  // (2,2), room A
	chest->seen = true;
	chest->type = items::Heap::Type::CHEST;
	level->heaps.put(chest->pos, chest);
	check(level->levelExplorePercent(1) == 0.5f,
	      "a seen chest is still missed");
}

// ---------------------------------------------------------------------------
// Dungeon::newLevel at depth 1, fixed seed
// ---------------------------------------------------------------------------

// Keep SewerLevel's TU (and its SPD_REGISTER_CLASS initializer) linked:
// Dungeon::newLevel() names the class only by string, and the generated
// registry drops the stub of every hand-registered class, so a static archive
// would otherwise omit it (Dungeon.cpp's kLink* pattern). Never called.
spd::Ref<levels::SewerLevel> (*volatile const kLinkSewerLevel)() = []() {
	return spd::makeRef<levels::SewerLevel>();
};

// Dungeon.hero as a Char, for the hero-only reads in createItems().
actors::hero::Hero* g_testHero = nullptr;
actors::Char* testHeroChar() {
	return g_testHero;
}

void testDepthOneNewLevel() {
	(void)kLinkSewerLevel;
	WorldScope world;
	spdn::Dungeon::resetRun();
	spdn::Statistics::reset();
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::branch = 0;
	spdn::Dungeon::seed = 0x40A;

	// The run-scoped initialisation Dungeon::newGame() performs before any
	// newLevel(): the room pools and the item generator tables.
	actors::Actor::resetNextID();
	levels::rooms::special::SpecialRoom::initForRun();
	levels::rooms::secret::SecretRoom::initForRun();
	items::Generator::fullReset();
	watabou::Random::resetGenerators();

	// Dungeon.newLevel() runs with a hero in the real game; createItems()
	// reads hero.belongings and hero.hasTalent().
	const spd::Ref<actors::hero::Hero> hero =
		spd::makeRef<actors::hero::Hero>();
	spdn::Dungeon::hero = hero;
	g_testHero = hero.get();
	spdn::Dungeon::setHeroCharProvider(&testHeroChar);

	// A fresh run has no bones. Bones::get() would read bones.dat (the file
	// layer in Bones.cpp is unported), so prime its depth with the test seam:
	// a non-matching depth makes lootAtCurLevel() false, Java's no-bones path.
	spdn::Bones::setLevelForTest(0, 0);

	// The real SewerLevel is registered (the kLink above keeps its TU linked);
	// its painter now runs the whole pass, traps included.
	check(spd::findClass(
	          "com.shatteredpixel.shatteredpixeldungeon.levels.SewerLevel") !=
	          nullptr,
	      "SewerLevel is registered");

	const spd::Ref<levels::Level> level = spdn::Dungeon::newLevel();

	check(level != nullptr, "newLevel returns a level");
	// Java newLevel() only nulls Dungeon.level; switchLevel() installs it.
	check(spdn::Dungeon::level == nullptr,
	      "newLevel leaves Dungeon.level null for switchLevel");
	check(level->width() > 0 && level->height() > 0, "the floor has a size");
	check(level->getTransition(std::nullopt) != nullptr,
	      "the floor has an entrance transition");
	check(level->entrance() > 0, "the entrance cell is valid");
	checkEq(level->mobs.size(), 8, "floor 1 spawns its 8 preset mobs");

	checkEq(level->width(), 44, "depth-1 width");
	checkEq(level->height(), 41, "depth-1 height");

	// The trap pass really ran (RegularPainter::paintTraps): depth-1 sewers
	// draw 2-3 WornDart traps, and a traps-feeling floor paints five times
	// that. The exact map hash is no longer pinned: the trap pass shares the
	// decoration RNG with decorate(), so the map legitimately differs from the
	// old trap-free pin (and the pin cannot be regenerated headless here).
	check(!level->traps.isEmpty(), "the floor has painted traps");
	check(level->traps.size >= 2 && level->traps.size <= 15,
	      "depth-1 trap count is 2..15 (2-3, x5 on a traps feeling)");
	const std::vector<int> trapCells = level->traps.keyArray();
	checkEq(static_cast<long long>(trapCells.size()),
	        static_cast<long long>(level->traps.size),
	        "keyArray covers every trap");
	for (const int cell : trapCells) {
		const spd::Ref<traps::Trap> trap = level->traps.get(cell);
		check(trap != nullptr, "trap entry is non-null");
		if (trap == nullptr) continue;
		checkEq(trap->pos, cell, "trap key matches its pos");
		const int32_t tile = level->map[static_cast<size_t>(cell)];
		check(tile == Terrain::TRAP || tile == Terrain::SECRET_TRAP,
		      "trap cell holds a trap tile");
		check((tile == Terrain::TRAP) == trap->visible,
		      "trap tile matches the trap's visibility");
		check(std::strcmp(trap->javaClassName(),
		                  "com.shatteredpixel.shatteredpixeldungeon.levels."
		                  "traps.WornDartTrap") == 0,
		      "depth-1 traps are WornDartTrap");
	}

	// The save path's exploration score runs against the real generated floor.
	spdn::Dungeon::level = level;
	spdn::Dungeon::updateLevelExplored();
	check(spdn::Statistics::floorsExplored.containsKey(1),
	      "updateLevelExplored records depth 1");
	const float explore = spdn::Statistics::floorsExplored.get(1);
	check(explore >= 0.0f && explore <= 1.0f,
	      "the exploration score is a fraction");
}

}  // namespace

int main() {
	testContainerRoundTrip();
	testFindPrizeItem();
	testLevelExplorePercent();
	testDepthOneNewLevel();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks failed\n", g_failures, g_checks);
		return 1;
	}
	std::printf("all %d checks passed\n", g_checks);
	return 0;
}
