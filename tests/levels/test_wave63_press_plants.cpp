// SPD-MCU -- Wave 63 lane A test for Level::pressCell's trap/grass/well tails
// and the plant activate family.
//
// WHAT THIS PINS
//   1. Level.pressCell (Level.java:1239-1315):
//      - a hard press of a SECRET_TRAP cell reveals the hidden trap, logs
//        Messages.get(Level.class, "hidden_trap", trap.name()) through GLog,
//        and -- with a Swiftthistle.TimeBubble on the hero -- queues the press
//        on the bubble instead of triggering the trap;
//      - FURROWED_GRASS tramples down to GRASS through HighGrass::trample;
//      - a WELL cell with a live WaterOfHealth blob heals the hero standing on
//        it, clears the blob and turns the tile into EMPTY_WELL.
//      (HIGH_GRASS with a char still refuses inside HighGrass::trample at the
//      unported PetrifiedSeed loot, so only the furrowed path is pinned.)
//   2. BlandfruitBush.activate (BlandfruitBush.java:35-37) drops a Blandfruit
//      heap on the bush's cell.
//   3. Fadeleaf.activate's Warden interfloor branch (Fadeleaf.java:53-61):
//      beforeTransition() runs and the InterlevelScene RETURN statics are set.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "compat/compat.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/BlandfruitBush.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Fadeleaf.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Swiftthistle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace traps = levels::traps;
namespace actors = spdn::actors;
namespace hero = actors::hero;
namespace plants = spdn::plants;
namespace items = spdn::items;
namespace scenes = spdn::scenes;
namespace utils = spdn::utils;
namespace watabou = spd::game::com::watabou::utils;

constexpr const char* kTimeBubble =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble";
constexpr const char* kWaterOfHealth =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.WaterOfHealth";
constexpr const char* kBlandfruit =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit";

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

void checkStr(const char* got, const char* want, const char* what) {
	++g_checks;
	if (got == nullptr || std::strcmp(got, want) != 0) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got == nullptr ? "(null)" : got, want);
		++g_failures;
	}
}

// Dungeon.hero as a Char (the provider a live run installs).
spdn::actors::Char* heroAsChar() {
	return spdn::Dungeon::hero.get();
}

// The smallest concrete Level: Level is abstract in Java too.
class PressTestLevel : public levels::Level {
public:
	const char* javaClassName() const override {
		return "com.spdtest.levels.Wave63PressLevel";
	}

	void open(int w, int h) {
		setSize(w, h);
		for (int32_t& tile : map) {
			tile = levels::Terrain::EMPTY;
		}
		buildFlagMaps();
	}

protected:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
};

// A concrete trap: Trap.activate() is abstract in Java and pure virtual here.
// name() is overridden so the hidden-trap log line is exact.
class ProbeTrap : public traps::Trap {
public:
	int activations = 0;

	void activate() override { ++activations; }

	spd::String name() override { return spd::String("Probe Trap"); }
};

// Captures the lines GLog dispatches on the static update signal.
class LogCapture : public watabou::Signal<spd::String>::Listener {
public:
	spd::String last;
	int count = 0;

	bool onSignal(const spd::String& line) override {
		last = line;
		++count;
		return false;
	}
};

void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::depth = 0;
	spdn::Dungeon::challenges = 0;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	spdn::Dungeon::setObserveHookForTest(nullptr);
	watabou::Random::resetGenerators();
	scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::NONE;
	scenes::InterlevelScene::returnDepth = 0;
	scenes::InterlevelScene::returnBranch = 0;
	scenes::InterlevelScene::returnPos = 0;
}

spd::Ref<PressTestLevel> makeOpenLevel(int w, int h) {
	const spd::Ref<PressTestLevel> level = spd::makeRef<PressTestLevel>();
	level->open(w, h);
	spdn::Dungeon::level = level;
	return level;
}

int cell(int x, int y) { return x + y * 9; }

// ---------------------------------------------------------------------------
// 1. A hidden trap: discovered + logged, then delayed by the TimeBubble
// ---------------------------------------------------------------------------

void testHiddenTrapDelayedByTimeBubble() {
	resetWorld();
	const spd::Ref<PressTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<hero::Hero> theHero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero = theHero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	theHero->pos = cell(1, 1);
	actors::Actor::add(theHero);

	const spd::Ref<plants::Swiftthistle::TimeBubble> bubble =
		actors::buffs::Buff::affect<plants::Swiftthistle::TimeBubble>(
			theHero, kTimeBubble);
	check(bubble != nullptr, "the hero gets a TimeBubble");

	const int pos = cell(4, 4);
	levels::Level::set(pos, levels::Terrain::SECRET_TRAP, level.get());
	const spd::Ref<ProbeTrap> trap = spd::makeRef<ProbeTrap>();
	trap->set(pos);
	level->traps.put(pos, trap);

	const spd::Ref<LogCapture> capture = spd::makeRef<LogCapture>();
	utils::GLog::update.add(capture);

	level->pressCell(pos);

	utils::GLog::update.remove(capture);

	checkEq(level->map[static_cast<size_t>(pos)], levels::Terrain::TRAP,
	        "the secret trap is discovered");
	check(trap->visible, "the trap is revealed");
	checkEq(trap->activations, 0, "the trap did not trigger yet");
	checkEq(bubble->presses.size(), 1, "the press is queued on the bubble");
	if (bubble->presses.size() == 1) {
		checkEq(bubble->presses.get(0), pos, "the queued cell is the trap's");
	}
	checkEq(capture->count, 1, "one GLog line is dispatched");
	checkStr(capture->last.c_str(), "A hidden Probe Trap activates!",
	         "the hidden-trap message");
}

// ---------------------------------------------------------------------------
// 2. Grass trample
// ---------------------------------------------------------------------------

void testFurrowedGrassTrample() {
	resetWorld();
	const spd::Ref<PressTestLevel> level = makeOpenLevel(9, 9);
	const int pos = cell(4, 4);
	levels::Level::set(pos, levels::Terrain::FURROWED_GRASS, level.get());
	checkEq(level->map[static_cast<size_t>(pos)],
	        levels::Terrain::FURROWED_GRASS, "the cell starts furrowed");

	level->pressCell(pos);

	checkEq(level->map[static_cast<size_t>(pos)], levels::Terrain::GRASS,
	        "pressCell tramples furrowed grass down to grass");
	// HIGH_GRASS with a char would refuse in HighGrass::trample at the
	// unported PetrifiedSeed loot, so it is deliberately not pressed here.
}

// ---------------------------------------------------------------------------
// 3. Well press
// ---------------------------------------------------------------------------

void testWellPress() {
	resetWorld();
	const spd::Ref<PressTestLevel> level = makeOpenLevel(9, 9);
	const spd::Ref<hero::Hero> theHero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero = theHero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	const int pos = cell(4, 4);
	theHero->pos = pos;
	theHero->HT = 20;
	theHero->HP = 3;
	actors::Actor::add(theHero);

	levels::Level::set(pos, levels::Terrain::WELL, level.get());

	const spd::Class* const waterType = spd::findClass(kWaterOfHealth);
	check(waterType != nullptr, "WaterOfHealth is registered");
	if (waterType == nullptr) return;
	const spd::Ref<actors::blobs::Blob> water =
		actors::blobs::Blob::seed(pos, 5, waterType, *level);
	check(water != nullptr, "a WaterOfHealth blob is seeded");
	if (water == nullptr) return;
	checkEq(water->cur[static_cast<size_t>(pos)], 5, "the blob covers the well");

	level->pressCell(pos);

	checkEq(theHero->HP, theHero->HT, "the well heals the hero to full");
	checkEq(level->map[static_cast<size_t>(pos)], levels::Terrain::EMPTY_WELL,
	        "the used well becomes EMPTY_WELL");
	checkEq(water->volume, 0, "the water is consumed");
	checkEq(water->cur[static_cast<size_t>(pos)], 0,
	        "the water cell is cleared");
}

// ---------------------------------------------------------------------------
// 4. BlandfruitBush.activate
// ---------------------------------------------------------------------------

void testBlandfruitBush() {
	resetWorld();
	const spd::Ref<PressTestLevel> level = makeOpenLevel(9, 9);
	const int pos = cell(4, 4);

	plants::BlandfruitBush bush;
	bush.pos = pos;
	bush.activate(nullptr);

	const spd::Ref<items::Heap> heap = level->heaps.get(pos);
	check(heap != nullptr, "the bush drops a heap at its cell");
	if (heap == nullptr) return;
	const spd::Ref<items::Item> item = heap->peek();
	check(item != nullptr, "the heap holds an item");
	if (item == nullptr) return;
	checkStr(item->javaClassName(), kBlandfruit,
	         "the dropped item is a Blandfruit");
}

// ---------------------------------------------------------------------------
// 5. Fadeleaf's Warden interfloor branch
// ---------------------------------------------------------------------------

void testFadeleafInterfloor() {
	resetWorld();
	const spd::Ref<PressTestLevel> level = makeOpenLevel(9, 9);
	spdn::Dungeon::depth = 3;
	const spd::Ref<hero::Hero> theHero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero = theHero;
	spdn::Dungeon::setHeroCharProvider(&heroAsChar);
	theHero->subClass = hero::HeroSubClass::WARDEN;
	theHero->pos = cell(1, 1);
	actors::Actor::add(theHero);

	scenes::InterlevelScene::mode = scenes::InterlevelScene::Mode::NONE;
	scenes::InterlevelScene::returnDepth = 0;
	scenes::InterlevelScene::returnBranch = 7;
	scenes::InterlevelScene::returnPos = 0;

	plants::Fadeleaf leaf;
	leaf.pos = cell(4, 4);  // outside the hero's FOV: the burst is not reached
	leaf.activate(theHero.get());

	check(scenes::InterlevelScene::mode ==
	          scenes::InterlevelScene::Mode::RETURN,
	      "the Warden fadeleaf returns upward");
	checkEq(scenes::InterlevelScene::returnDepth, 2,
	        "returnDepth is depth - 1");
	checkEq(scenes::InterlevelScene::returnBranch, 0, "returnBranch is 0");
	checkEq(scenes::InterlevelScene::returnPos, -2, "returnPos is -2");

	// Math.max(1, depth - 1) clamps at depth 1.
	spdn::Dungeon::depth = 1;
	leaf.activate(theHero.get());
	checkEq(scenes::InterlevelScene::returnDepth, 1,
	        "returnDepth clamps to 1 on the first floor");
}

}  // namespace

int main() {
	testHiddenTrapDelayedByTimeBubble();
	testFurrowedGrassTrample();
	testWellPress();
	testBlandfruitBush();
	testFadeleafInterfloor();

	resetWorld();

	if (g_failures == 0) {
		std::printf("test_wave63_press_plants: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave63_press_plants: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
