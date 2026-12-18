// SPD-MCU -- Wave 54 lane C: the mob lifecycle.
//
// WHAT THIS PINS
//  1. Mob::destroy() for an ENEMY killed beside a live hero: the mob leaves
//     level.mobs, the enemy-kill bookkeeping runs (Statistics.enemiesSlain,
//     the Bestiary encounter), the hero earns the mob's EXP and the loot roll
//     (Mob::die -> rollToDropLoot) drops its item on the level.
//  2. One MobSpawner::act() cycle through the real Level::spawnMob seam: a mob
//     is created, placed at least disLimit away from the hero and added to the
//     level (GameScene.add's headless half).
//  3. Armor::proc with a seeded Random: the Thorns glyph's proc chance decides
//     whether Bleeding lands on the attacker, and the damage is returned
//     unchanged; MagicImmune gates the whole glyph block.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/MagicImmune.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/MobSpawner.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/LeatherArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace items_ns = game::items;
namespace levels = game::levels;
namespace mobs = actors::mobs;
namespace armor_ns = items_ns::armor;
namespace watabou = spd::game::com::watabou::utils;

using hero_ns::Hero;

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

// The smallest concrete Level (Level is abstract in Java too), with a settable
// mob limit so MobSpawner::act() takes its spawn branch.
class TestLevel : public levels::Level {
public:
	int limit = 20;
	int mobLimit() const override { return limit; }
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.wave54.TestLevel";
	}
};

// w x h fully open floor, every flag map rebuilt.
void makeOpen(levels::Level& level, int w, int h) {
	level.setSize(w, h);
	for (int i = 0; i < w * h; ++i) {
		level.map[static_cast<size_t>(i)] = levels::Terrain::EMPTY;
	}
	level.buildFlagMaps();
}

// Every test starts from a blank world.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	game::Dungeon::depth = 1;
	game::Dungeon::branch = 0;
	game::Statistics::amuletObtained = false;
	watabou::Random::resetGenerators();
}

actors::Char* heroAsChar() {
	return game::Dungeon::hero.get();
}

// A bare headless hero installed as Dungeon.hero and through the Char seam.
spd::Ref<Hero> makeHero(int pos) {
	const spd::Ref<Hero> hero = spd::makeRef<Hero>();
	hero_ns::talent::initClassTalents(*hero);
	hero->pos = pos;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&heroAsChar);
	return hero;
}

int32_t pathDistanceAt(int32_t n) {
	if (n < 0 || static_cast<size_t>(n) >= watabou::PathFinder::distance.size()) {
		return INT32_MAX;
	}
	return watabou::PathFinder::distance[static_cast<size_t>(n)];
}

// ---------------------------------------------------------------------------
// 1. An ENEMY dies beside a live hero.
// ---------------------------------------------------------------------------
void testEnemyKillBesideHero() {
	resetWorld();

	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	makeOpen(*level, 11, 11);
	game::Dungeon::level = level;
	game::Dungeon::depth = 1;
	const spd::Ref<Hero> hero = makeHero(5 + 5 * 11);
	game::Dungeon::observe();

	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = hero->pos + 1;
	rat->HP = rat->HT = 1;
	rat->lootChance_ = 1.0f;  // the roll always drops
	rat->loot = "com.shatteredpixel.shatteredpixeldungeon.items.Gold";
	level->mobs.add(rat);
	actors::Actor::add(rat);

	const int32_t slainBefore = game::Statistics::enemiesSlain;
	const int32_t expBefore = hero->exp;
	const int heapsBefore = level->heaps.size;

	// The old port refused here; the real Java body must let the enemy die.
	rat->die();

	check(!level->mobs.contains(rat),
	      "an ENEMY rat dies beside a live hero and leaves level.mobs");
	checkEq(game::Statistics::enemiesSlain, slainBefore + 1,
	        "the kill counts in Statistics.enemiesSlain");
	check(hero->exp > expBefore, "the kill awards the mob's EXP to the hero");
	check(level->heaps.size > heapsBefore,
	      "the loot roll dropped the rat's loot on the level");
}

// ---------------------------------------------------------------------------
// 2. One MobSpawner cycle through the real Level::spawnMob.
// ---------------------------------------------------------------------------
void testSpawnerCycle() {
	resetWorld();

	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	makeOpen(*level, 40, 40);
	game::Dungeon::level = level;
	game::Dungeon::depth = 1;
	const spd::Ref<Hero> hero = makeHero(20 + 20 * 40);

	const spd::Ref<mobs::MobSpawner> spawner =
		spd::makeRef<mobs::MobSpawner>();

	watabou::Random::pushGenerator(0x5EED5EEDLL);
	const bool acted = spawner->act();
	watabou::Random::popGenerator();

	check(acted, "MobSpawner::act() returns true");
	checkEq(level->mobs.size(), 1,
	        "one spawner cycle spawned exactly one mob through "
	        "Level::spawnMob");
	if (level->mobs.size() == 1) {
		const spd::Ref<mobs::Mob> spawned = level->mobs.vec()[0];
		check(spawned->pos != -1, "the spawned mob has a cell");
		check(pathDistanceAt(spawned->pos) >= 12,
		      "the spawned mob is at least disLimit away from the hero");
		check(hero->isAlive(), "the hero survived the spawn cycle");
	}
}

// ---------------------------------------------------------------------------
// 3. Armor::proc -- Thorns with a fixed seed, and the MagicImmune gate.
// ---------------------------------------------------------------------------
void testArmorProc() {
	resetWorld();

	const char* const kBleeding =
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bleeding";

	const spd::Ref<TestLevel> level = spd::makeRef<TestLevel>();
	makeOpen(*level, 11, 11);
	game::Dungeon::level = level;
	game::Dungeon::depth = 1;
	const spd::Ref<Hero> hero = makeHero(5 + 5 * 11);

	const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
	rat->pos = hero->pos + 1;
	level->mobs.add(rat);
	actors::Actor::add(rat);

	const spd::Ref<armor_ns::LeatherArmor> armor =
		spd::makeRef<armor_ns::LeatherArmor>();
	armor->levelKnown = true;
	armor->glyph = spd::makeRef<armor_ns::glyphs::Thorns>();
	hero->belongings.armor_ = armor;

	// Thorns' proc chance at this armor level, with the multiplier 1 (no
	// Ring of Arcana, no Aura of Protection): (level+2)/(level+12).
	const int glyphLevel = std::max(0, armor->buffedLvl());
	const float procChance =
		static_cast<float>(glyphLevel + 2) /
		static_cast<float>(glyphLevel + 12);

	// Find one fixed seed that procs and one that does not by replaying the
	// single Random.Float() draw; the search is deterministic.
	int64_t procSeed = -1;
	int64_t noProcSeed = -1;
	for (int64_t seed = 1; seed < 1000 && (procSeed < 0 || noProcSeed < 0);
	     ++seed) {
		watabou::Random::pushGenerator(seed);
		const float roll = watabou::Random::Float();
		watabou::Random::popGenerator();
		if (roll < procChance) {
			if (procSeed < 0) procSeed = seed;
		} else if (noProcSeed < 0) {
			noProcSeed = seed;
		}
	}
	check(procSeed > 0 && noProcSeed > 0, "found a proc and a no-proc seed");

	// Proc seed: Bleeding lands on the attacker, the damage is unchanged.
	watabou::Random::pushGenerator(procSeed);
	const int procDamage = armor->proc(rat.get(), hero.get(), 10);
	watabou::Random::popGenerator();
	checkEq(procDamage, 10, "Thorns returns the incoming damage unchanged");
	check(rat->buff(kBleeding) != nullptr,
	      "the proc seed makes Thorns attach Bleeding to the attacker");
	const spd::Ref<buffs::Buff> bleeding = rat->buff(kBleeding);
	if (bleeding != nullptr) bleeding->detach();

	// No-proc seed: the same call draws the same single roll and does not
	// reach the Bleeding attach.
	watabou::Random::pushGenerator(noProcSeed);
	const int noProcDamage = armor->proc(rat.get(), hero.get(), 10);
	watabou::Random::popGenerator();
	checkEq(noProcDamage, 10, "the no-proc roll keeps the damage");
	check(rat->buff(kBleeding) == nullptr,
	      "the no-proc seed leaves the attacker unbled");

	// MagicImmune gates the glyph block: no draw, no Bleeding.
	const spd::Ref<buffs::MagicImmune> immune =
		spd::makeRef<buffs::MagicImmune>();
	check(immune->attachTo(*hero), "MagicImmune attaches to the hero");
	watabou::Random::pushGenerator(procSeed);
	const int immuneDamage = armor->proc(rat.get(), hero.get(), 10);
	watabou::Random::popGenerator();
	checkEq(immuneDamage, 10, "MagicImmune keeps the damage unchanged");
	check(rat->buff(kBleeding) == nullptr,
	      "MagicImmune gates the glyph proc");
	immune->detach();
}

}  // namespace

int main() {
	testEnemyKillBesideHero();
	testSpawnerCycle();
	testArmorProc();

	std::printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
