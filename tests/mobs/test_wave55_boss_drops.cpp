// SPD-MCU -- Wave 55 lane B: boss quest-item drops and the hero's death cause.
//
// WHAT THIS PINS
//  1. Goo::die drops the WornKey(Dungeon.depth) and 2-4 GooBlobs at the Java
//     site, through the real death path (Mob::die included) on a fixed seed.
//     The weight table is {0,0,6,3,1}, so the count is always 2..4.
//  2. DM300::die drops 2-4 MetalShards (the same weight table).
//  3. Tengu::die drops exactly one TengusMask when the hero has no subclass,
//     and none when it does (Java's HeroSubClass.NONE gate).
//  4. DwarfKing::die dumps the throne heap one row below and drops the
//     KingsCrown there (pos == throne branch), merging into that heap.
//  5. PrisonBossLevel::createItems places its IronKey(10).
//  6. Hero::die(const Char::DamageSource&) carries an explicit cause into the
//     real Hero.Doom test-and-call: an unattributed direct die() has no cause,
//     but a cause-carrying one runs the Doom's onDeath exactly once (pinned
//     through the unblessed-ankh branch so reallyDie is not entered).
//
// The bosses are Lootless subclasses (lootChance 0) so Mob::die's loot roll
// cannot add unrelated heaps; the loot roll itself still runs, exactly like the
// Tengu suite's LootStub convention.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Poison.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM300.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DwarfKing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Goo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Tengu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Ankh.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndResurrect.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace hero_ns = actors::hero;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace items = game::items;
namespace levels = game::levels;
namespace windows = game::windows;
namespace scenes = game::scenes;
namespace noosa = spd::game::com::watabou::noosa;
namespace watabou = spd::game::com::watabou::utils;

using hero_ns::Hero;
using hero_ns::HeroSubClass;

constexpr const char* kGooBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.GooBlob";
constexpr const char* kMetalShardName =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.MetalShard";
constexpr const char* kTengusMaskName =
	"com.shatteredpixel.shatteredpixeldungeon.items.TengusMask";
constexpr const char* kKingsCrownName =
	"com.shatteredpixel.shatteredpixeldungeon.items.KingsCrown";
constexpr const char* kWornKeyName =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey";
constexpr const char* kIronKeyName =
	"com.shatteredpixel.shatteredpixeldungeon.items.keys.IronKey";
constexpr const char* kGoldName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Gold";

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

// Counts every item of one exact Java class over the level's heaps.
int countItems(const levels::Level& level, const char* className) {
	int count = 0;
	for (const spd::Ref<items::Heap>& heap : level.heaps.valueList()) {
		if (heap == nullptr) continue;
		for (const spd::Ref<items::Item>& item : heap->items) {
			if (item != nullptr && item->isInstanceOf(className)) ++count;
		}
	}
	return count;
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, no challenges, a fresh scoreboard, the default
// RNG stack, no installed boss arena and no pending resurrect window.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	game::Dungeon::challenges = 0;
	game::Dungeon::depth = 5;
	game::Dungeon::branch = 0;
	game::Statistics::reset();
	watabou::Random::resetGenerators();
	mobs::DwarfKing::clearBossArenaForTest();
	windows::WndResurrect::instance = nullptr;
}

spd::Ref<testmobs::TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

actors::Char* realHeroProvider() {
	return game::Dungeon::hero.get();
}

// A real Hero with 0 HP: Mob's loot roll reads Dungeon.hero, while the
// enemy-kill tail in Mob::destroy() is skipped for a dead heroChar (Java returns
// early there). The bosses' own die() tails then run unchanged.
spd::Ref<Hero> installDeadHero(int pos) {
	const spd::Ref<Hero> hero = spd::makeRef<Hero>();
	hero->pos = pos;
	hero->HP = 0;
	hero->HT = 100;
	hero->lvl = 1;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&realHeroProvider);
	return hero;
}

template <class Boss>
spd::Ref<Boss> installBoss(const spd::Ref<levels::Level>& level, int pos) {
	const spd::Ref<Boss> boss = spd::makeRef<Boss>();
	boss->pos = pos;
	boss->HT = 300;
	boss->HP = 1;
	boss->state = boss->HUNTING;
	level->mobs.add(boss);
	actors::Actor::add(boss);
	return boss;
}

// Zero loot chance keeps Mob::die's loot roll deterministic (it still runs).
class LootlessGoo : public mobs::Goo {
public:
	float lootChance() override { return 0.0f; }
};
class LootlessDM300 : public mobs::DM300 {
public:
	float lootChance() override { return 0.0f; }
};
class LootlessTengu : public mobs::Tengu {
public:
	float lootChance() override { return 0.0f; }
};
class LootlessDwarfKing : public mobs::DwarfKing {
public:
	float lootChance() override { return 0.0f; }
};

// ---------------------------------------------------------------------------
// 1. Goo -> WornKey + GooBlob
// ---------------------------------------------------------------------------

void testGooDrops() {
	const auto level = openLevel();
	game::Dungeon::depth = 5;
	installDeadHero(40);
	const auto goo = installBoss<LootlessGoo>(level, 40);

	watabou::Random::pushGenerator(0x55B0);
	goo->die();
	watabou::Random::popGenerator();

	checkEq(countItems(*level, kWornKeyName), 1,
	        "Goo drops exactly one WornKey");
	const int blobs = countItems(*level, kGooBlobName);
	check(blobs >= 2, "Goo drops at least two GooBlobs");
	check(blobs <= 4, "Goo drops at most four GooBlobs");
	checkEq(game::Statistics::bossScores[0], 1000,
	        "defeating Goo adds 1000 boss score");
}

// ---------------------------------------------------------------------------
// 2. DM300 -> MetalShard
// ---------------------------------------------------------------------------

void testDM300Drops() {
	const auto level = openLevel();
	installDeadHero(40);
	const auto dm = installBoss<LootlessDM300>(level, 40);

	watabou::Random::pushGenerator(0x55B1);
	dm->die();
	watabou::Random::popGenerator();

	const int shards = countItems(*level, kMetalShardName);
	check(shards >= 2, "DM300 drops at least two MetalShards");
	check(shards <= 4, "DM300 drops at most four MetalShards");
	checkEq(game::Statistics::bossScores[2], 3000,
	        "defeating DM300 adds 3000 boss score");
}

// ---------------------------------------------------------------------------
// 3. Tengu -> TengusMask (only without a subclass)
// ---------------------------------------------------------------------------

void testTenguDrops() {
	{
		const auto level = openLevel();
		const auto hero = installDeadHero(40);
		hero->subClass = HeroSubClass::NONE;
		const auto tengu = installBoss<LootlessTengu>(level, 40);

		watabou::Random::pushGenerator(0x55B2);
		tengu->die();
		watabou::Random::popGenerator();

		checkEq(countItems(*level, kTengusMaskName), 1,
		        "Tengu drops one TengusMask with no subclass");
	}

	{
		const auto level = openLevel();
		const auto hero = installDeadHero(40);
		hero->subClass = HeroSubClass::ASSASSIN;
		const auto tengu = installBoss<LootlessTengu>(level, 40);

		watabou::Random::pushGenerator(0x55B2);
		tengu->die();
		watabou::Random::popGenerator();

		checkEq(countItems(*level, kTengusMaskName), 0,
		        "a subclassed hero gets no TengusMask");
	}
}

// ---------------------------------------------------------------------------
// 4. DwarfKing -> KingsCrown + the throne heap dump
// ---------------------------------------------------------------------------

void testDwarfKingDrops() {
	const auto level = openLevel();
	installDeadHero(40);
	const int32_t throne = 40;
	mobs::DwarfKing::setBossArenaForTest(throne, {});

	// A heap under the throne: die() must move its items one row below.
	const auto heap = spd::makeRef<items::Heap>();
	heap->pos = throne;
	heap->drop(spd::makeRef<items::Gold>());
	level->heaps.put(throne, heap);

	const auto king = installBoss<LootlessDwarfKing>(level, throne);

	watabou::Random::pushGenerator(0x55B3);
	king->die();
	watabou::Random::popGenerator();

	check(level->heaps.get(throne) == nullptr,
	      "the throne heap is destroyed");
	checkEq(countItems(*level, kKingsCrownName), 1,
	        "DwarfKing drops one KingsCrown");
	checkEq(countItems(*level, kGoldName), 1,
	        "the throne heap's item survives the move");

	const spd::Ref<items::Heap> moved =
		level->heaps.get(throne + level->width());
	check(moved != nullptr, "the throne items land one row below");
	if (moved != nullptr) {
		int crowns = 0;
		int golds = 0;
		for (const spd::Ref<items::Item>& item : moved->items) {
			if (item->isInstanceOf(kKingsCrownName)) ++crowns;
			if (item->isInstanceOf(kGoldName)) ++golds;
		}
		checkEq(crowns, 1, "the crown joins the moved heap");
		checkEq(golds, 1, "the moved gold joins the crown's heap");
	}
	checkEq(game::Statistics::bossScores[3], 4000,
	        "defeating DwarfKing adds 4000 boss score");
}

// ---------------------------------------------------------------------------
// 5. PrisonBossLevel -> IronKey(10)
// ---------------------------------------------------------------------------

void testPrisonBossLevelKey() {
	resetWorld();
	game::Dungeon::depth = 10;
	game::Dungeon::seed = 0x5EEDF00DLL;
	const auto level = spd::makeRef<levels::PrisonBossLevel>();
	game::Dungeon::level = level;
	watabou::Random::pushGenerator(0x5EED);
	level->create();
	watabou::Random::popGenerator();

	checkEq(countItems(*level, kIronKeyName), 1,
	        "PrisonBossLevel::createItems places one IronKey");
}

// ---------------------------------------------------------------------------
// 6. Hero death cause -- a direct die() can carry Java's cause
// ---------------------------------------------------------------------------

// A Poison that is a Hero.Doom with an observable onDeath body: the cause
// plumbing can be pinned without entering the real onDeath tail (Dungeon.fail,
// Badges, GLog).
class ProbePoison : public buffs::Poison {
public:
	int onDeathCalls = 0;
	void onDeath() override { ++onDeathCalls; }
};

spd::Ref<scenes::PixelScene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<scenes::PixelScene>();
	return g_scene;
}

spd::Ref<Hero> makeHero() {
	const spd::Ref<Hero> hero = spd::makeRef<Hero>();
	hero_ns::talent::initClassTalents(*hero);
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&realHeroProvider);
	return hero;
}

void testDoomCause() {
	openLevel();
	const spd::Ref<Hero> hero = makeHero();
	hero->pos = 14;
	hero->HT = 20;
	hero->HP = 20;
	// The unblessed-ankh branch owns the death (no reallyDie), and it is the
	// branch that runs the Doom's onDeath.
	hero->belongings.backpack.items.add(spd::makeRef<items::Ankh>());

	const spd::Ref<ProbePoison> probe = spd::makeRef<ProbePoison>();
	(void)probe->attachTo(*hero);

	hero->die(actors::Char::DamageSource(*probe));

	checkEq(probe->onDeathCalls, 1,
	        "a cause-carrying direct die() runs the Doom's onDeath once");
	check(windows::WndResurrect::instance != nullptr,
	      "the ankh branch owns the death");

	// The cause is consumed: a second bare die() has nothing left to resolve.
	hero->die();
	checkEq(probe->onDeathCalls, 1, "the cause is consumed by die()");

	windows::WndResurrect::instance = nullptr;
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}
	hal_stub_files_reset("spd_wave55_boss_drops");
	watabou::FileUtils::setDefaultFileProperties(
		watabou::FileUtils::FileType::Local, spd::String(""));
	// Mob::die's badge tail reads Badges.global; in the game it is loaded at
	// boot, so the test installs an empty badge set (an empty bundle keeps it
	// off the filesystem), the same convention as test_wave49_proc_tails.
	{
		spd::Bundle emptyBadges;
		emptyBadges.putStringArray("badges", std::vector<std::string>());
		game::Badges::loadGlobal(emptyBadges);
	}

	testGooDrops();
	testDM300Drops();
	testTenguDrops();
	testDwarfKingDrops();
	testPrisonBossLevelKey();

	// A headless Game gives the Window widgets WndResurrect builds a camera and
	// a screen size (the Wave 46 hero-HUD convention).
	{
		noosa::Game game(sceneFactory, 480, 320);
		game.create();
		game.setFrameDelta(1.0f / 60.0f);
		game.render();

		testDoomCause();

		windows::WndResurrect::instance = nullptr;
		game.destroy();
	}

	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	game::Dungeon::level = nullptr;

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
