// Headless test for Wave 42 lane D: the world/meta tails.
//
// WHAT THIS PINS
//  1. The four region trap tables, exactly as Java declares them: counts,
//     first and last entries, chances length and a non-null class per entry
//     (City 17, Prison 14, Caves 14, Halls 18).
//  2. Mob::rollToDropLoot()'s tail: the heap drop of createLoot()'s item with a
//     fixed seed (exactly one Random.Float() draw), and the Soul Eater talent
//     branch (SoulMark attached + a seed whose Random.Int(10) is below the
//     talent points runs Talent.onFoodEaten, observed through HEARTY_MEAL's
//     heal; exactly two draws).
//  3. A bones.dat round trip through the real FileUtils/HAL file layer:
//     write a bundle with a Gold item, Bones::get() reads it, drops the item
//     back through the registry and rewrites the cleared bundle (level 0); a
//     missing bones.dat is Java's IOException -> null.
//  4. One real WndJournal tab construction through the JournalScene factory
//     (GuideTab), on a live noosa Game.
//
// No gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/SoulMark.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CavesLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/CityLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/HallsLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace levels = spdn::levels;
namespace actors = spdn::actors;
namespace hero = actors::hero;
namespace mobs = actors::mobs;
namespace items = spdn::items;
namespace buffs = actors::buffs;
namespace windows = spdn::windows;
namespace watabou = spd::game::com::watabou::utils;
namespace noosa = spd::game::com::watabou::noosa;
namespace ui = spd::game::com::watabou::noosa::ui;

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

// ---------------------------------------------------------------------------
// 1. Region trap tables
// ---------------------------------------------------------------------------

// Exposes the Java-protected trap tables of a region level.
template <class LevelT>
class TrapTableProbe : public LevelT {
public:
	std::vector<const spd::Class*> trapClassesForTest() {
		return this->trapClasses();
	}
	std::vector<float> trapChancesForTest() { return this->trapChances(); }
};

void checkTrapTable(const std::vector<const spd::Class*>& classes,
                    const std::vector<float>& chances, size_t count,
                    const char* firstName, float firstChance,
                    const char* lastName, float lastChance,
                    const char* region) {
	const std::string tag = std::string(region) + " trap table";

	++g_checks;
	if (classes.size() != count || chances.size() != count) {
		std::fprintf(stderr,
		             "FAIL: %s: sizes classes=%d chances=%d want=%d\n",
		             tag.c_str(), static_cast<int>(classes.size()),
		             static_cast<int>(chances.size()),
		             static_cast<int>(count));
		++g_failures;
		return;
	}

	for (size_t i = 0; i < classes.size(); ++i) {
		++g_checks;
		if (classes[i] == nullptr) {
			std::fprintf(stderr, "FAIL: %s: entry %d is null\n", tag.c_str(),
			             static_cast<int>(i));
			++g_failures;
			return;
		}
	}

	auto nameAt = [&](size_t i, const char* what, const char* want) {
		++g_checks;
		if (std::strcmp(classes[i]->name, want) != 0) {
			std::fprintf(stderr, "FAIL: %s: %s is %s, want %s\n", tag.c_str(),
			             what, classes[i]->name, want);
			++g_failures;
		}
	};
	auto chanceAt = [&](size_t i, const char* what, float want) {
		++g_checks;
		if (chances[i] != want) {
			std::fprintf(stderr,
			             "FAIL: %s: %s is %f, want %f\n", tag.c_str(), what,
			             static_cast<double>(chances[i]),
			             static_cast<double>(want));
			++g_failures;
		}
	};

	nameAt(0, "first class", firstName);
	chanceAt(0, "first chance", firstChance);
	nameAt(count - 1, "last class", lastName);
	chanceAt(count - 1, "last chance", lastChance);
}

void testRegionTrapTables() {
	const int32_t oldDepth = spdn::Dungeon::depth;
	const char* const pkg =
		"com.shatteredpixel.shatteredpixeldungeon.levels.traps.";

	{
		spdn::Dungeon::depth = 13;
		TrapTableProbe<levels::CityLevel> city;
		checkTrapTable(city.trapClassesForTest(), city.trapChancesForTest(), 17,
		               (std::string(pkg) + "FrostTrap").c_str(), 4.0f,
		               (std::string(pkg) + "GeyserTrap").c_str(), 1.0f, "city");
	}
	{
		spdn::Dungeon::depth = 8;
		TrapTableProbe<levels::PrisonLevel> prison;
		checkTrapTable(prison.trapClassesForTest(),
		               prison.trapChancesForTest(), 14,
		               (std::string(pkg) + "ChillingTrap").c_str(), 4.0f,
		               (std::string(pkg) + "GeyserTrap").c_str(), 1.0f,
		               "prison");
	}
	{
		spdn::Dungeon::depth = 18;
		TrapTableProbe<levels::CavesLevel> caves;
		checkTrapTable(caves.trapClassesForTest(), caves.trapChancesForTest(),
		               14, (std::string(pkg) + "BurningTrap").c_str(), 4.0f,
		               (std::string(pkg) + "GeyserTrap").c_str(), 1.0f,
		               "caves");
	}
	{
		spdn::Dungeon::depth = 23;
		TrapTableProbe<levels::HallsLevel> halls;
		checkTrapTable(halls.trapClassesForTest(), halls.trapChancesForTest(),
		               18, (std::string(pkg) + "FrostTrap").c_str(), 4.0f,
		               (std::string(pkg) + "GeyserTrap").c_str(), 1.0f,
		               "halls");
	}

	spdn::Dungeon::depth = oldDepth;
}

// ---------------------------------------------------------------------------
// World scope and level fixture for the loot tail
// ---------------------------------------------------------------------------

struct WorldScope {
	spd::Ref<Level> oldLevel;
	spd::Ref<hero::Hero> oldHero;
	int32_t oldDepth;

	WorldScope()
	    : oldLevel(spdn::Dungeon::level), oldHero(spdn::Dungeon::hero),
	      oldDepth(spdn::Dungeon::depth) {
		actors::Actor::clear();
		spdn::Dungeon::level = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::depth = 1;
	}

	~WorldScope() {
		actors::Actor::clear();
		spdn::Dungeon::level = oldLevel;
		spdn::Dungeon::hero = oldHero;
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::depth = oldDepth;
	}
};

// The smallest concrete Level: Level itself is abstract (build/createMobs/
// createItems), exactly like Java.
class TestLevel : public Level {
public:
	const char* javaClassName() const override { return kName; }

	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}

	static constexpr const char* kName =
		"com.shatteredpixel.shatteredpixeldungeon.levels."
		"TestWave42WorldTailsLevel";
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

// A Mob whose loot roll is observable: lootChance()/createLoot() are the two
// virtual hooks rollToDropLoot() calls.
class LootProbeMob : public mobs::Mob {
public:
	const char* javaClassName() const override {
		return "com.testwave42.LootProbeMob";
	}

	float lootChance() override { return chance; }
	spd::Ref<items::Item> createLoot() override {
		++createCalls;
		return nextLoot;
	}

	float chance = 0.0f;
	int createCalls = 0;
	spd::Ref<items::Item> nextLoot;
};

// Static-archive linkage anchor (the codebase's kLink* pattern):
// Buff::affect<T> resolves T through the registry by name, so it never names
// SoulMark's constructor; this thunk keeps SoulMark's TU (and its
// SPD_REGISTER_CLASS initialiser) in the test binary.
spd::Ref<buffs::SoulMark> (*volatile const kLinkSoulMark)() = []() {
	return spd::makeRef<buffs::SoulMark>();
};

// ---------------------------------------------------------------------------
// 2. rollToDropLoot tail
// ---------------------------------------------------------------------------

void testLootTailHeapDrop() {
	WorldScope world;
	const spd::Ref<TestLevel> level = openLevel();
	spdn::Dungeon::level = level;
	spdn::Dungeon::hero = spd::makeRef<hero::Hero>();
	spdn::Dungeon::hero->lvl = 1;

	const spd::Ref<LootProbeMob> mob = spd::makeRef<LootProbeMob>();
	mob->pos = 30;
	mob->maxLvl = 29;
	mob->chance = 1.0f;
	mob->nextLoot = spd::makeRef<items::Gold>();

	const int64_t seed = 424242;
	watabou::Random::pushGenerator(seed);
	mob->rollToDropLoot();
	const float after = watabou::Random::Float();
	watabou::Random::popGenerator();

	// Replay the single Random.Float() the loot chance consumes.
	watabou::Random::pushGenerator(seed);
	watabou::Random::Float();
	const float want = watabou::Random::Float();
	watabou::Random::popGenerator();

	checkEq(mob->createCalls, 1, "loot tail: createLoot runs once");
	check(after == want,
	      "loot tail: exactly one Random.Float() draw for the loot chance");

	const spd::Ref<items::Heap> heap = level->heaps.get(30);
	check(heap != nullptr, "loot tail: the created loot lands in a heap");
	if (heap != nullptr) {
		checkEq(heap->items.size(), 1, "loot tail: the heap holds the loot");
	}
}

void testLootTailSoulEater() {
	WorldScope world;
	const spd::Ref<TestLevel> level = openLevel();
	spdn::Dungeon::level = level;

	const spd::Ref<hero::Hero> h = spd::makeRef<hero::Hero>();
	h->HP = 1;
	h->HT = 30;
	spd::LinkedHashMap<hero::Talent, int32_t> tier;
	tier.put(hero::Talent::HEARTY_MEAL, 1);
	tier.put(hero::Talent::SOUL_EATER, 3);
	h->talents.add(tier);
	spdn::Dungeon::hero = h;

	const spd::Ref<LootProbeMob> mob = spd::makeRef<LootProbeMob>();
	mob->pos = 30;
	mob->maxLvl = 29;
	mob->chance = 0.0f;

	const char* const kSoulMarkName =
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.SoulMark";
	check(buffs::Buff::affect<buffs::SoulMark>(mob, kSoulMarkName) != nullptr,
	      "soul eater: SoulMark attaches");
	check(mob->buff(kSoulMarkName) != nullptr,
	      "soul eater: the buff answers by name");

	// The draw order in rollToDropLoot: Random.Float() (loot chance), then
	// Random.Int(10) (Soul Eater). Find the first seed whose Int(10) is below
	// the three talent points.
	int64_t soulSeed = -1;
	for (int64_t s = 1; s <= 100; ++s) {
		watabou::Random::pushGenerator(s);
		watabou::Random::Float();
		const int roll = watabou::Random::Int(10);
		watabou::Random::popGenerator();
		if (roll < 3) {
			soulSeed = s;
			break;
		}
	}
	check(soulSeed != -1, "soul eater: a seed with Int(10) < 3 exists");

	if (soulSeed != -1) {
		watabou::Random::pushGenerator(soulSeed);
		mob->rollToDropLoot();
		const float after = watabou::Random::Float();
		watabou::Random::popGenerator();

		watabou::Random::pushGenerator(soulSeed);
		watabou::Random::Float();
		watabou::Random::Int(10);
		const float want = watabou::Random::Float();
		watabou::Random::popGenerator();

		checkEq(h->HP, 5,
		        "soul eater: onFoodEaten runs HEARTY_MEAL's 4 HP heal");
		check(after == want,
		      "soul eater: exactly two draws (loot chance + Int(10))");

		// The 1/30 HP fraction is the heal gate; the heal is 2 + 2*points.
		h->HP = 20;
		watabou::Random::pushGenerator(soulSeed);
		mob->rollToDropLoot();
		watabou::Random::popGenerator();
		checkEq(h->HP, 20,
		        "soul eater: HEARTY_MEAL does not heal above 33% HP");
	}
}

// ---------------------------------------------------------------------------
// 3. Bones bundle round trip
// ---------------------------------------------------------------------------

void testBonesRoundTrip() {
	hal_stub_files_reset("spd_wave42_world_tails");
	watabou::FileUtils::setDefaultFileProperties(
		watabou::FileUtils::FileType::Local, spd::String(""));

	const spd::Ref<Level> oldLevel = spdn::Dungeon::level;
	const int32_t oldDepth = spdn::Dungeon::depth;
	const int32_t oldBranch = spdn::Dungeon::branch;
	const bool oldDaily = spdn::Dungeon::daily;
	const int32_t oldChallenges = spdn::Dungeon::challenges;
	const spd::String oldSeed = spdn::Dungeon::customSeedText;

	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::depth = 5;
	spdn::Dungeon::branch = 0;
	spdn::Dungeon::daily = false;
	spdn::Dungeon::challenges = 0;
	spdn::Dungeon::customSeedText = spd::String();

	const spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>();

	spd::Bundle bones;
	bones.putInt(spdn::Bones::LEVEL, 5);
	bones.putInt(spdn::Bones::BRANCH, 0);
	bones.putBundlable(spdn::Bones::ITEM, gold.get());
	check(watabou::FileUtils::bundleToFile(spdn::Bones::BONES_FILE, bones),
	      "bones: the bundle is written through FileUtils");

	spdn::Bones::setLevelForTest(-1, -1);
	const auto loot = spdn::Bones::get();
	check(loot.has_value(), "bones: get() returns the remains list");
	if (loot.has_value()) {
		checkEq(loot->size(), 1, "bones: one item restored");
		if (loot->size() == 1) {
			check(std::strcmp(loot->get(0)->javaClassName(),
			                  "com.shatteredpixel.shatteredpixeldungeon.items."
			                  "Gold") == 0,
			      "bones: the restored item is the saved Gold");
		}
	}

	spd::Bundle cleared;
	check(watabou::FileUtils::bundleFromFile(spdn::Bones::BONES_FILE, cleared),
	      "bones: the cleared bundle is readable");
	checkEq(cleared.getInt(spdn::Bones::LEVEL), 0,
	        "bones: get() rewrote level 0");

	// A missing bones.dat is Java's IOException path -> null.
	check(watabou::FileUtils::deleteFile(spdn::Bones::BONES_FILE),
	      "bones: bones.dat deleted");
	spdn::Bones::setLevelForTest(-1, -1);
	check(!spdn::Bones::get().has_value(),
	      "bones: a missing file returns null");

	spdn::Bones::setLevelForTest(-1, -1);
	spdn::Dungeon::level = oldLevel;
	spdn::Dungeon::depth = oldDepth;
	spdn::Dungeon::branch = oldBranch;
	spdn::Dungeon::daily = oldDaily;
	spdn::Dungeon::challenges = oldChallenges;
	spdn::Dungeon::customSeedText = oldSeed;
}

// ---------------------------------------------------------------------------
// 4. Journal tab construction
// ---------------------------------------------------------------------------

spd::Ref<spdn::scenes::PixelScene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<spdn::scenes::PixelScene>();
	return g_scene;
}

void testJournalTabConstruction() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		++g_failures;
		return;
	}

	noosa::Game game(sceneFactory, 480, 320);
	game.create();
	game.render();
	check(g_scene != nullptr, "journal: the scene exists on the first frame");

	// The GuideTab: the real WndJournal tab, built through the factory
	// JournalScene uses (its class definition is private to WndJournal.cpp).
	// The tab is added to the scene before setRect(), exactly like Java's
	// JournalScene, so its ScrollPane inherits the scene camera.
	const spd::Ref<ui::Component> tab = windows::WndJournal::createSceneTab(
		*g_scene, 2, 0.0f, 0.0f, 200.0f, 150.0f);
	check(tab != nullptr, "journal: the guide tab is constructed");
	if (tab != nullptr) {
		check(tab->width() == 200.0f && tab->height() == 150.0f,
		      "journal: the guide tab takes the given rect");
	}

	game.destroy();
}

}  // namespace

int main() {
	(void)kLinkSoulMark;
	testRegionTrapTables();
	testLootTailHeapDrop();
	testLootTailSoulEater();
	testBonesRoundTrip();
	testJournalTabConstruction();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave42_world_tails: all %d checks passed\n", g_checks);
	return 0;
}
