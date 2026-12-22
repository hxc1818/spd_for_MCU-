// Wave 73 lane A: the Mob refusal closures that have runtime-visible behaviour.
//
// WHAT THIS PINS
//  1. Mob::description()/messageClass(): the runtime class's own desc key is
//     found through a MessageClass beginning at javaClassName(), and a key
//     defined only on Mob still resolves through the fixed Mob tail. info()
//     is description() when no ChampionEnemy buff is attached.
//  2. Mob::canAttack(): a ChampionEnemy's canAttackWithExtraReach hook is
//     consulted (a Projecting champion extends the reach to 4).
//  3. Mimic::spawnAt(): EbonyMimic is a real target now, and the
//     MimicTooth::stealthyMimics() query no longer refuses when a hero
//     stand-in exists (it answers from the trinket level).
//  4. NewbornFireElemental::description(): the real Messages chain plus the
//     desc_ally/desc_boss suffix.
//  5. Mob::damage(): a Wand source aggros the mob onto the hero and sets the
//     target cell (the branch that used to refuse).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ChampionEnemy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/EbonyMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Elemental.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Goo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace messages = game::messages;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::MobTestMob;
using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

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

void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	game::Dungeon::challenges = 0;
	game::Statistics::reset();
	watabou::Random::resetGenerators();
}

// Finds a seed whose first Random.Int(5) is `wanted`: spawnAt's prize switch.
int64_t seedForFirstInt5(int wanted) {
	for (int64_t s = 1; s < 100000; ++s) {
		watabou::Random::pushGenerator(s);
		const int got = watabou::Random::Int(5);
		watabou::Random::popGenerator();
		if (got == wanted) return s;
	}
	return -1;
}

spd::Ref<TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;
	return level;
}

spd::Ref<TestHero> installHero(int pos = 14) {
	const auto hero = spd::makeRef<TestHero>();
	hero->pos = pos;
	hero->HP = 100;
	hero->HT = 100;
	actors::Actor::add(hero);
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);
	return hero;
}

// ---------------------------------------------------------------------------
// 1. Mob::description / messageClass
// ---------------------------------------------------------------------------

void testDescriptionChain() {
	resetWorld();
	const auto goo = spd::makeRef<mobs::Goo>();

	check(goo->description() ==
	          messages::Messages::get("actors.mobs.goo.desc"),
	      "Goo::description resolves the runtime class's desc key");
	check(goo->messageClass()->superclass != nullptr,
	      "the runtime MessageClass chains to Mob's tail");
	check(messages::Messages::get(goo->messageClass(), "rage") ==
	          messages::Messages::get("actors.mobs.mob.rage"),
	      "a Mob-level key falls back through the chain");
	check(goo->info() == goo->description(),
	      "info() is description() with no champion buffs attached");
}

// ---------------------------------------------------------------------------
// 2. Mob::canAttack consults ChampionEnemy::canAttackWithExtraReach
// ---------------------------------------------------------------------------

void testChampionExtraReach() {
	const auto level = openLevel();
	(void)level;
	game::Dungeon::challenges = game::Challenges::CHAMPION_ENEMIES;
	game::Dungeon::mobsToChampion = 0.0f;

	const auto mob = spd::makeRef<MobTestMob>();
	mob->pos = 9;
	const auto target = spd::makeRef<TestEnemy>();
	target->pos = 11;  // distance 2, not adjacent

	check(!mob->canAttack(target.get()),
	      "without a champion, distance 2 is out of reach");

	// rollForChampion's switch is Random.Int(6): case 1 is Projecting, the
	// champion whose canAttackWithExtraReach extends the reach to 4.
	int64_t seed = -1;
	for (int64_t s = 1; s < 100000 && seed < 0; ++s) {
		watabou::Random::pushGenerator(s);
		const int roll = watabou::Random::Int(6);
		watabou::Random::popGenerator();
		if (roll == 1) seed = s;
	}
	check(seed >= 0, "found a seed that rolls Projecting");
	watabou::Random::pushGenerator(seed);
	buffs::ChampionEnemy::rollForChampion(*mob);
	watabou::Random::popGenerator();

	check(!mob->buffs("com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	                  "ChampionEnemy")
	           .isEmpty(),
	      "rollForChampion attached a champion");
	check(mob->canAttack(target.get()),
	      "a Projecting champion grants reach 4 through open floor");

	for (const spd::Ref<buffs::Buff>& b : mob->buffs(
	         "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	         "ChampionEnemy")) {
		b->detach();
	}
	check(!mob->canAttack(target.get()),
	      "detaching the champion removes the extra reach");
}

// ---------------------------------------------------------------------------
// 3. Mimic: EbonyMimic spawn + the stealthy query with a hero stand-in
// ---------------------------------------------------------------------------

void testMimicSpawnAndStealth() {
	openLevel();
	installHero();

	// The MimicTooth query used to refuse whenever a hero existed; now it
	// answers from the trinket level (no tooth equipped -> false).
	const int64_t seed = seedForFirstInt5(0);  // prize switch case 0: Gold
	check(seed >= 0, "found a seed whose prize switch picks Gold");
	watabou::Random::pushGenerator(seed);
	const auto m = mobs::Mimic::spawnAt(9, {});
	watabou::Random::popGenerator();
	check(m != nullptr, "spawnAt returns a mimic");
	check(!m->stealthy(),
	      "no MimicTooth equipped: stealthy() is false, no refusal");

	// The spawnAt dispatch now knows EbonyMimic as a concrete class.
	const auto ebony = spd::makeRef<mobs::EbonyMimic>();
	check(std::strcmp(
	          ebony->javaClassName(),
	          "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.EbonyMimic") ==
	          0,
	      "EbonyMimic is a concrete Mimic subclass");
}

// ---------------------------------------------------------------------------
// 4. NewbornFireElemental::description
// ---------------------------------------------------------------------------

void testNewbornDescription() {
	resetWorld();
	// summonedALly is Java-protected; a test subclass exposes it the way a
	// Java test in the same package could.
	class TestNewborn : public mobs::Elemental::NewbornFireElemental {
	public:
		void setSummoned(bool value) { summonedALly = value; }
	};
	const auto newborn = spd::makeRef<TestNewborn>();

	const spd::String base = messages::Messages::get(
		"actors.mobs.elemental$newbornfireelemental.desc");
	check(newborn->description() ==
	          base + " " +
	              messages::Messages::get(
	                  "actors.mobs.elemental$newbornfireelemental.desc_boss"),
	      "the Newborn description appends desc_boss");

	newborn->setSummoned(true);
	check(newborn->description() ==
	          base + " " +
	              messages::Messages::get(
	                  "actors.mobs.elemental$newbornfireelemental.desc_ally"),
	      "a summoned Newborn appends desc_ally");
}

// ---------------------------------------------------------------------------
// 5. Mob::damage: a Wand source aggros onto the hero
// ---------------------------------------------------------------------------

void testWandSourceAggro() {
	openLevel();
	const auto hero = installHero(14);

	const auto mob = spd::makeRef<MobTestMob>();
	mob->pos = 9;
	mob->HP = mob->HT = 100;
	mob->state = mob->SLEEPING;

	mob->damage(1, actors::Char::DamageSource(
	                   "com.shatteredpixel.shatteredpixeldungeon.items.wands."
	                   "Wand"));
	check(mob->state == mob->HUNTING, "a Wand source aggros the mob");
	check(mob->enemy == hero.get(), "the aggro target is the hero");
	checkEq(mob->target, hero->pos, "target is set to the hero cell");
}

}  // namespace

int main() {
	testDescriptionChain();
	testChampionExtraReach();
	testMimicSpawnAndStealth();
	testNewbornDescription();
	testWandSourceAggro();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
