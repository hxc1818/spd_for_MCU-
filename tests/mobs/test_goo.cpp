// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Goo.
//
// WHAT THIS PINS (Goo.java v4.0.3, 350 lines)
//  1. The instance initializer (:53-62): HP == HT == 100 (120 under
//     STRONGER_BOSSES), EXP 10, defenseSkill 8, the GooSprite dotted name and
//     the BOSS/DEMONIC/ACIDIC properties (the "immunities" the property enum
//     carries in this build -- Char's per-property tables are not ported).
//  2. damageRoll (:68-81): exactly NormalIntRange(1,8), or (1,12) at half HP,
//     and the pumped 3x ranges (3,24)/(3,36) with the pumped reset; the
//     boss-challenge Statistics penalty fires only when enemy == hero.
//  3. attackSkill (:84-89) and defenseSkill's 1.5x half-HP factor (:92-94).
//  4. canAttack (:142-152): the pumped branch needs distance <= 2 AND both
//     Ballistica directions to collide with the other char; a wall between
//     them cancels it.
//  5. doAttack (:179-228): the two-turn telegraph (0 -> 1 -> 2, spending
//     attackDelay each time, no damage), then the pumped attack (damage in
//     the 3x range and pumpedUp reset). Under STRONGER_BOSSES the first
//     charge jumps straight to 2.
//  6. Water healing (:109-129): +healInc while standing in water below HT,
//     healInc resets to 1 off water, the STRONGER_BOSSES ramp 1 -> 2 -> 3, and
//     the LockedFloor removeTime refund (observed through the buff's own save
//     key, since `left` is private).
//  7. attackProc (:155-167): a 1-in-3 Ooze proc set to Ooze.DURATION, and no
//     Ooze on the other draws; the Ooze registry entry resolves.
//  8. damage (:262-280): LockedFloor addTime(dmg) under the challenge,
//     addTime(dmg*1.5f) without it, and no credit for an immune or
//     invulnerable source.
//  9. getCloser/getFurther (:244-259) cancel a pending pump.
// 10. storeInBundle/restoreFromBundle (:330-348) round-trip pumpedUp/healInc
//     through the class registry, with a HUNTING state (the BossHealthBar
//     calls are UI and skipped).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "compat/java_list.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Goo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kGooName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Goo";
const char* const kOozeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";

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

int32_t bits(float f) {
	int32_t b;
	std::memcpy(&b, &f, sizeof(b));
	return b;
}

void checkBits(float got, float want, const char* what) {
	++g_checks;
	if (bits(got) != bits(want)) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(bits(want)));
		++g_failures;
	}
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, no challenges, a fresh scoreboard and the
// default RNG stack.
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

// The open 8x8 level, installed as Dungeon.level. Its outer ring is solid and
// outside insideMap(), so every actor below sits on an interior cell.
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

spd::Ref<buffs::LockedFloor> attachLock(const spd::Ref<TestHero>& hero) {
	const auto lock = spd::makeRef<buffs::LockedFloor>();
	const bool attached = lock->attachTo(*hero);
	check(attached, "LockedFloor attaches to the hero stand-in");
	return lock;
}

// LockedFloor.left is private; its own save key is the observable (the same
// trick tests/buffs uses for private buff state).
float lockLeft(const spd::Ref<buffs::LockedFloor>& lock) {
	spd::Bundle bundle;
	lock->storeInBundle(bundle);
	return bundle.getFloat("left");
}

// A buff that grants immunity to one damage-source class name, for the
// LockedFloor credit gate in Goo::damage().
class ImmuneBuff : public testmobs::bufftest::NamedBuff {
public:
	ImmuneBuff() : NamedBuff("com.test.GooImmuneBuff") {}

	spd::ArrayList<spd::String> immunities() const override {
		spd::ArrayList<spd::String> list =
			testmobs::bufftest::NamedBuff::immunities();
		list.add(spd::String("com.test.GooImmuneHit"));
		return list;
	}
};

// Finds the first seed in [1, limit) for which `pred` (evaluated with that
// seed pushed) is true, and leaves the RNG stack popped.
template <class Pred>
int64_t findSeed(int64_t limit, Pred pred) {
	for (int64_t seed = 1; seed < limit; ++seed) {
		watabou::Random::pushGenerator(seed);
		const bool ok = pred();
		watabou::Random::popGenerator();
		if (ok) return seed;
	}
	return -1;
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto goo = spd::makeRef<mobs::Goo>();
	checkEq(goo->HP, 100, "Goo HP");
	checkEq(goo->HT, 100, "Goo HT");
	checkEq(goo->EXP, 10, "Goo EXP");
	checkEq(goo->defenseSkill_, 8, "Goo defenseSkill field");
	checkEq(goo->pumpedUp, 0, "Goo starts unpumped");
	checkEq(goo->healInc, 1, "Goo starts at healInc 1");
	check(goo->alignment == actors::Char::Alignment::ENEMY,
	      "Goo alignment ENEMY (Mob's constructor)");
	check(goo->properties().contains(actors::Char::Property::BOSS),
	      "Goo has the BOSS property");
	check(goo->properties().contains(actors::Char::Property::DEMONIC),
	      "Goo has the DEMONIC property");
	check(goo->properties().contains(actors::Char::Property::ACIDIC),
	      "Goo has the ACIDIC property");
	check(actors::Char::hasProp(goo.get(), actors::Char::Property::BOSS),
	      "Char::hasProp sees Goo as a boss");
	check(std::strcmp(goo->javaClassName(), kGooName) == 0,
	      "Goo javaClassName");
	check(goo->spriteClass != nullptr &&
	          std::strcmp(goo->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "GooSprite") == 0,
	      "Goo spriteClass is GooSprite");

	resetWorld();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto strong = spd::makeRef<mobs::Goo>();
	checkEq(strong->HP, 120, "STRONGER_BOSSES Goo HP");
	checkEq(strong->HT, 120, "STRONGER_BOSSES Goo HT");
}

// ---------------------------------------------------------------------------
// 2. damageRoll: the plain and pumped ranges
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto goo = spd::makeRef<mobs::Goo>();
	goo->HP = 100;
	goo->HT = 100;

	const int64_t seed = 0x9001;
	constexpr int kDraws = 100;

	std::vector<int32_t> got;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) got.push_back(goo->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> want;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		want.push_back(watabou::Random::NormalIntRange(1, 8));
	}
	watabou::Random::popGenerator();
	check(got == want, "damageRoll is exactly NormalIntRange(1,8) above half HP");

	goo->HP = 40;  // HP*2 <= HT
	got.clear();
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) got.push_back(goo->damageRoll());
	watabou::Random::popGenerator();
	want.clear();
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		want.push_back(watabou::Random::NormalIntRange(1, 12));
	}
	watabou::Random::popGenerator();
	check(got == want,
	      "damageRoll is exactly NormalIntRange(1,12) at half HP");

	// The pumped draw triples both ends and resets the pump.
	goo->HP = 100;
	goo->pumpedUp = 2;
	watabou::Random::pushGenerator(seed);
	const int32_t wantPumped = watabou::Random::NormalIntRange(3, 24);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t gotPumped = goo->damageRoll();
	watabou::Random::popGenerator();
	checkEq(gotPumped, wantPumped, "pumped damageRoll is NormalIntRange(3,24)");
	checkEq(goo->pumpedUp, 0, "damageRoll resets the pump");

	goo->HP = 40;
	goo->pumpedUp = 1;
	watabou::Random::pushGenerator(seed);
	const int32_t wantLow = watabou::Random::NormalIntRange(3, 36);
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	const int32_t gotLow = goo->damageRoll();
	watabou::Random::popGenerator();
	checkEq(gotLow, wantLow,
	        "pumped damageRoll at half HP is NormalIntRange(3,36)");

	// The boss-challenge penalty only fires for the hero.
	const auto hero = installHero();
	goo->HP = 100;
	goo->enemy = hero.get();
	goo->pumpedUp = 1;
	game::Statistics::qualifiedForBossChallengeBadge = true;
	game::Statistics::bossScores[0] = 500;
	watabou::Random::pushGenerator(seed);
	(void)goo->damageRoll();
	watabou::Random::popGenerator();
	check(!game::Statistics::qualifiedForBossChallengeBadge,
	      "a pumped hero hit disqualifies the boss-challenge badge");
	checkEq(game::Statistics::bossScores[0], 400,
	        "a pumped hero hit costs 100 boss score");
	goo->enemy = nullptr;
}

// ---------------------------------------------------------------------------
// 3. attackSkill / defenseSkill
// ---------------------------------------------------------------------------

void testAttackAndDefenseSkill() {
	// Mob::defenseSkill() asks surprisedBy(), which needs Dungeon.level even
	// when the answer short-circuits (Mob.cpp refuses instead of NPEing).
	openLevel();
	const auto goo = spd::makeRef<mobs::Goo>();
	goo->HP = 100;
	goo->HT = 100;

	checkEq(goo->attackSkill(nullptr), 10, "attackSkill above half HP");
	goo->pumpedUp = 1;
	checkEq(goo->attackSkill(nullptr), 20, "pumped attackSkill doubles");
	goo->HP = 40;
	checkEq(goo->attackSkill(nullptr), 30,
	        "pumped attackSkill at half HP is 15*2");
	goo->pumpedUp = 0;
	checkEq(goo->attackSkill(nullptr), 15, "attackSkill at half HP");

	const auto enemy = spd::makeRef<TestEnemy>();
	goo->pos = 9;
	enemy->pos = 10;
	goo->HP = 100;
	const int32_t baseHigh = goo->Mob::defenseSkill(enemy.get());
	checkEq(goo->defenseSkill(enemy.get()), baseHigh,
	        "defenseSkill above half HP is Mob's");
	goo->HP = 40;
	const int32_t baseLow = goo->Mob::defenseSkill(enemy.get());
	checkEq(goo->defenseSkill(enemy.get()),
	        static_cast<int32_t>(static_cast<float>(baseLow) * 1.5f),
	        "defenseSkill at half HP is 1.5x Mob's (truncated)");
}

// ---------------------------------------------------------------------------
// 4. canAttack: pumped reach is distance <= 2 and both Ballistica directions
// ---------------------------------------------------------------------------

void testCanAttack() {
	const auto level = openLevel();
	const auto goo = spd::makeRef<mobs::Goo>();
	goo->pos = 9;  // (1,1), interior

	const auto adjacent = spd::makeRef<TestEnemy>();
	adjacent->pos = 10;  // (2,1)
	check(goo->canAttack(adjacent.get()),
	      "unpumped canAttack is Mob's adjacent reach");

	const auto twoAway = spd::makeRef<TestEnemy>();
	twoAway->pos = 11;  // (3,1), distance 2
	goo->pumpedUp = 2;
	check(goo->canAttack(twoAway.get()),
	      "pumped canAttack reaches a clear target at distance 2");

	const auto threeAway = spd::makeRef<TestEnemy>();
	threeAway->pos = 12;  // (4,1), distance 3
	check(!goo->canAttack(threeAway.get()),
	      "pumped canAttack rejects distance 3");

	// A wall on the only line cancels the reach in both directions.
	level->map[10] = levels::Terrain::WALL;
	level->buildFlagMaps();
	check(!goo->canAttack(twoAway.get()),
	      "a wall between Goo and target cancels the pumped reach");
}

// ---------------------------------------------------------------------------
// 5. doAttack: two-turn telegraph, then the pumped attack
// ---------------------------------------------------------------------------

void testDoAttackPump() {
	openLevel();
	const auto goo = spd::makeRef<mobs::Goo>();
	goo->pos = 9;
	goo->HP = 100;
	goo->HT = 100;
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 10;
	enemy->HP = 100000;
	enemy->HT = 100000;
	actors::Actor::add(enemy);

	// Above half HP the charge roll is Int(5); 0 means "telegraph".
	const int64_t pumpSeed = findSeed(100000, []() {
		return watabou::Random::Int(5) == 0;
	});
	check(pumpSeed >= 0, "found a seed whose Int(5) is 0");

	goo->pumpedUp = 0;
	watabou::Random::pushGenerator(pumpSeed);
	const bool charged = goo->doAttack(enemy.get());
	watabou::Random::popGenerator();
	check(charged, "the first telegraph turn returns true");
	checkEq(goo->pumpedUp, 1, "the first telegraph sets pumpedUp 1");
	checkEq(enemy->HP, 100000, "the telegraph deals no damage");
	checkBits(goo->cooldown(), 1.0f, "the telegraph spends attackDelay");

	// pumpedUp == 1 -> 2, still no damage.
	(void)goo->doAttack(enemy.get());
	checkEq(goo->pumpedUp, 2, "the second telegraph sets pumpedUp 2");
	checkEq(enemy->HP, 100000, "the second telegraph deals no damage");
	checkBits(goo->cooldown(), 2.0f, "the second telegraph spends again");

	// pumpedUp >= 2 attacks immediately, with the 3x damage range.
	const int32_t before = enemy->HP;
	const bool attacked = goo->doAttack(enemy.get());
	check(attacked, "the pumped attack returns true");
	checkEq(goo->pumpedUp, 0, "the pumped attack resets the pump");
	const int32_t lost = before - enemy->HP;
	check(lost >= 3 && lost <= 24,
	      "the pumped attack deals 3x NormalIntRange(1,8) (minus 0 dr)");

	// STRONGER_BOSSES: the first telegraph jumps straight to 2.
	openLevel();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto strong = spd::makeRef<mobs::Goo>();
	strong->pos = 9;
	const auto foe = spd::makeRef<TestEnemy>();
	foe->pos = 10;
	foe->HP = foe->HT = 100000;
	strong->pumpedUp = 0;
	watabou::Random::pushGenerator(pumpSeed);
	(void)strong->doAttack(foe.get());
	watabou::Random::popGenerator();
	checkEq(strong->pumpedUp, 2,
	        "STRONGER_BOSSES telegraphs two pump levels at once");
}

// ---------------------------------------------------------------------------
// 6. Water healing and the LockedFloor refund
// ---------------------------------------------------------------------------

void testWaterHealing() {
	const auto level = openLevel();
	const auto goo = spd::makeRef<mobs::Goo>();
	goo->pos = 9;
	goo->HP = 50;
	goo->HT = 100;
	goo->state = goo->PASSIVE;
	level->water[9] = true;
	level->locked = true;

	check(goo->act(), "Goo::act returns Mob's result");
	checkEq(goo->HP, 51, "standing in water heals healInc");
	checkEq(goo->healInc, 1, "healInc stays 1 without the challenge");

	level->water[9] = false;
	goo->HP = 50;
	goo->healInc = 3;
	(void)goo->act();
	checkEq(goo->HP, 50, "off water there is no healing");
	checkEq(goo->healInc, 1, "off water healInc resets to 1");

	// STRONGER_BOSSES ramps healInc 1 -> 2 -> 3 and caps at 3.
	level->water[9] = true;
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	goo->HP = 50;
	goo->healInc = 1;
	(void)goo->act();
	checkEq(goo->HP, 51, "challenge heal 1");
	checkEq(goo->healInc, 2, "challenge ramps healInc to 2");
	(void)goo->act();
	checkEq(goo->HP, 53, "challenge heal 2");
	checkEq(goo->healInc, 3, "challenge ramps healInc to 3");
	(void)goo->act();
	checkEq(goo->HP, 56, "challenge heal 3");
	checkEq(goo->healInc, 3, "challenge healInc caps at 3");

	// Flying never heals.
	goo->flying = true;
	goo->HP = 50;
	goo->healInc = 3;
	(void)goo->act();
	checkEq(goo->HP, 50, "a flying Goo does not heal from water");
	checkEq(goo->healInc, 1, "a flying Goo resets healInc");
}

void testLockedFloorRefund() {
	const auto level = openLevel();
	const auto hero = installHero();
	const auto lock = attachLock(hero);
	const auto goo = spd::makeRef<mobs::Goo>();
	goo->pos = 9;
	goo->HP = 50;
	goo->HT = 100;
	goo->state = goo->PASSIVE;
	level->water[9] = true;
	level->locked = true;

	checkBits(lockLeft(lock), 50.0f, "LockedFloor starts at 50");

	goo->healInc = 2;
	(void)goo->act();
	checkEq(goo->HP, 52, "healInc 2 heals 2");
	checkBits(lockLeft(lock), 47.0f,
	          "healing refunds healInc*1.5 LockedFloor time");

	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	lock->addTime(100.0f);  // capped at 50
	checkBits(lockLeft(lock), 50.0f, "LockedFloor addTime caps at 50");
	goo->HP = 50;
	goo->healInc = 2;
	(void)goo->act();
	checkEq(goo->HP, 52, "challenge healInc 2 heals 2");
	checkBits(lockLeft(lock), 48.0f,
	          "under the challenge healing refunds exactly healInc");
}

// ---------------------------------------------------------------------------
// 7. attackProc: the Ooze proc
// ---------------------------------------------------------------------------

void testAttackProcOoze() {
	openLevel();
	const auto goo = spd::makeRef<mobs::Goo>();
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 10;
	enemy->HP = enemy->HT = 100;

	const int64_t procSeed = findSeed(100000, []() {
		return watabou::Random::Int(3) == 0;
	});
	check(procSeed >= 0, "found a seed whose Int(3) is 0");
	watabou::Random::pushGenerator(procSeed);
	const int32_t returned = goo->attackProc(enemy.get(), 10);
	watabou::Random::popGenerator();
	checkEq(returned, 10, "attackProc returns super's damage");
	const spd::Ref<buffs::Buff> ooze = enemy->buff(kOozeName);
	check(ooze != nullptr, "Int(3)==0 applies Ooze");
	if (ooze != nullptr) {
		auto* const real = static_cast<buffs::Ooze*>(ooze.get());
		checkBits(real->iconFadePercent(), 0.0f,
		          "Ooze is set to its full DURATION");
		ooze->detach();
	}

	const int64_t missSeed = findSeed(100000, []() {
		return watabou::Random::Int(3) != 0;
	});
	check(missSeed >= 0, "found a seed whose Int(3) is not 0");
	watabou::Random::pushGenerator(missSeed);
	(void)goo->attackProc(enemy.get(), 10);
	watabou::Random::popGenerator();
	check(enemy->buff(kOozeName) == nullptr,
	      "Int(3)!=0 applies no Ooze");

	// The kLinkOoze anchor keeps Ooze.cpp.obj (and its registration) in the
	// link.
	check(spd::newInstance(kOozeName) != nullptr, "Ooze is registered");
}

// ---------------------------------------------------------------------------
// 8. damage: the LockedFloor time credit and its immunity gates
// ---------------------------------------------------------------------------

void testDamageLockedFloor() {
	const auto level = openLevel();
	const auto hero = installHero();
	const auto lock = attachLock(hero);
	level->locked = true;
	const auto goo = spd::makeRef<mobs::Goo>();
	goo->pos = 9;
	goo->HP = goo->HT = 100;

	// addTime caps at 50, so start below the cap to make the credit visible.
	checkBits(lockLeft(lock), 50.0f, "LockedFloor starts at its cap");
	lock->removeTime(20.0f);
	checkBits(lockLeft(lock), 30.0f, "LockedFloor lowered to 30");

	goo->damage(10, actors::Char::DamageSource("com.test.GooHit"));
	check(goo->HP < 100, "a plain source damages the Goo");
	checkBits(lockLeft(lock), 45.0f,
	          "10 damage credits 15 LockedFloor time");

	lock->addTime(100.0f);
	lock->removeTime(20.0f);
	checkBits(lockLeft(lock), 30.0f, "LockedFloor refilled then lowered");
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	goo->HP = 100;
	goo->damage(10, actors::Char::DamageSource("com.test.GooHit"));
	checkBits(lockLeft(lock), 40.0f,
	          "under STRONGER_BOSSES 10 damage credits exactly 10");

	// An immune source is neither damaging nor credited.
	const auto immune = spd::makeRef<ImmuneBuff>();
	check(immune->attachTo(*goo), "the immunity buff attaches to Goo");
	lock->addTime(100.0f);
	lock->removeTime(20.0f);
	goo->HP = 100;
	goo->damage(10, actors::Char::DamageSource("com.test.GooImmuneHit"));
	checkEq(goo->HP, 100, "an immune source deals no damage");
	checkBits(lockLeft(lock), 30.0f,
	          "an immune source credits no LockedFloor time");

	// An invulnerable Goo takes and credits nothing either.
	const auto invuln = spd::makeRef<testmobs::bufftest::NamedBuff>(
		"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		"Invulnerability");
	check(invuln->attachTo(*goo), "Invulnerability attaches to Goo");
	goo->HP = 100;
	goo->damage(10, actors::Char::DamageSource("com.test.GooHit"));
	checkEq(goo->HP, 100, "an invulnerable Goo takes no damage");
	checkBits(lockLeft(lock), 30.0f,
	          "an invulnerable Goo credits no LockedFloor time");
}

// ---------------------------------------------------------------------------
// 9. getCloser/getFurther cancel a pending pump
// ---------------------------------------------------------------------------

void testPumpCancellation() {
	const auto level = openLevel();
	const auto goo = spd::makeRef<mobs::Goo>();
	goo->pos = 9;
	goo->HP = goo->HT = 100;
	// getCloser()/getFurther() hand fieldOfView to Dungeon.findPath()/flee(),
	// which index it as a level-sized array. Char::act() would size it, but
	// these are direct calls that skip the turn.
	goo->fieldOfView.assign(static_cast<std::size_t>(level->length()), 1);

	goo->pumpedUp = 2;
	(void)goo->getCloser(11);
	checkEq(goo->pumpedUp, 0, "getCloser cancels the pump");

	goo->pumpedUp = 2;
	(void)goo->getFurther(11);
	checkEq(goo->pumpedUp, 0, "getFurther cancels the pump");
}

// ---------------------------------------------------------------------------
// 10. Bundle round-trip through the registry
// ---------------------------------------------------------------------------

void testBundleRoundTrip() {
	resetWorld();
	const auto goo = spd::makeRef<mobs::Goo>();
	goo->pumpedUp = 2;
	goo->healInc = 3;
	goo->HP = 40;
	goo->HT = 100;
	goo->state = goo->HUNTING;  // exercises the skipped BossHealthBar call

	spd::Bundle parent;
	parent.putBundlable("goo", goo.get());
	spd::Bundlable* const raw = parent.get("goo");
	check(raw != nullptr, "Goo is registered");
	if (raw == nullptr) return;

	auto* const restored = static_cast<mobs::Goo*>(raw);
	spd::Bundle inner = parent.getBundle("goo");
	restored->restoreFromBundle(inner);

	check(std::strcmp(restored->javaClassName(), kGooName) == 0,
	      "the registry built a Goo");
	checkEq(restored->pumpedUp, 2, "pumpedUp round-trips");
	checkEq(restored->healInc, 3, "healInc round-trips");
	checkEq(restored->HP, 40, "HP round-trips through Mob/Char");
	checkEq(restored->HT, 100, "HT round-trips through Mob/Char");
	check(restored->state == restored->HUNTING,
	      "a HUNTING state restores without touching BossHealthBar");
}

}  // namespace

int main() {
	testDefaults();
	testDamageRoll();
	testAttackAndDefenseSkill();
	testCanAttack();
	testDoAttackPump();
	testWaterHealing();
	testLockedFloorRefund();
	testAttackProcOoze();
	testDamageLockedFloor();
	testPumpCancellation();
	testBundleRoundTrip();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
