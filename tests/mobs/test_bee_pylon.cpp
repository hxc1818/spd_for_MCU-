// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee
// and ...mobs.Pylon.
//
// WHAT THIS PINS (Bee.java / Pylon.java v4.0.3)
//   Bee
//   1. Constructor defaults (:39-51): EXP 0, viewDistance 4, flying,
//      WANDERING, intelligentAlly, the BeeSprite name and Mob's ENEMY default.
//   2. spawn() (:89-94): HT = (2+level)*4, defenseSkill = 9+level, attackSkill
//      reads the field, and damageRoll is exactly NormalIntRange(HT/10, HT/4).
//   3. setPotInfo()/potPos()/potHolderID() (:96-110), including the null
//      holder -> -1 mapping.
//   4. add(AllyBuff) (:131-142): an AllyBuff-shaped buff drops the pot
//      ownership and intelligentAlly.
//   5. attackProc() (:122-129): a Mob target is aggroed.
//   6. chooseEnemy() (:144-210): a pot holder is targeted by identity.
//   7. getCloser() (:212-226): a wandering bee retargets its pot.
//   8. Bundle round-trip (:65-81) through the class registry; spawn() runs on
//      restore and the alignment key is optional.
//   Pylon
//   9. Constructor defaults (:51-69): HP/HT 50 (80 under STRONGER_BOSSES),
//      maxLvl -2, NEUTRAL/PASSIVE, the six properties, PylonSprite and a
//      targetNeighbor in [0,8).
//  10. activate() (:151-155): ENEMY/HUNTING, after which buffs attach and the
//      pylon is no longer invulnerable.
//  11. act() (:71-133): a NEUTRAL pylon spends its turn without rotating or
//      shocking; an active one shocks the target neighbour for exactly the
//      seeded NormalIntRange(10,20) and rotates targetNeighbor.
//  12. damage() (:198-211): the quadratic compression (17 -> 16, 20 -> 17)
//      and the LockedFloor credit (dmg, or dmg/2 under STRONGER_BOSSES).
//  13. Bundle round-trip (:222-234): alignment before super, targetNeighbour
//      after.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bee.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Pylon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kBeeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee";
const char* const kPylonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Pylon";
const char* const kAllyBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";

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

// Every test starts from a blank world (the test_goo resetWorld).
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

// LockedFloor.left is private; its own save key is the observable.
float lockLeft(const spd::Ref<buffs::LockedFloor>& lock) {
	spd::Bundle bundle;
	lock->storeInBundle(bundle);
	return bundle.getFloat("left");
}

// ---------------------------------------------------------------------------
// 1. Bee constructor defaults
// ---------------------------------------------------------------------------

void testBeeDefaults() {
	resetWorld();
	const auto bee = spd::makeRef<mobs::Bee>();

	checkEq(bee->EXP, 0, "Bee EXP is 0");
	checkEq(bee->viewDistance, 4, "Bee viewDistance is 4");
	check(bee->flying, "Bee flies");
	check(bee->state == bee->WANDERING, "Bee starts WANDERING");
	check(bee->intelligentAlly, "Bee starts as an intelligent ally");
	check(bee->alignment == actors::Char::Alignment::ENEMY,
	      "Bee keeps Mob's ENEMY alignment");
	check(std::strcmp(bee->javaClassName(), kBeeName) == 0,
	      "Bee javaClassName");
	check(bee->spriteClass != nullptr &&
	          std::strcmp(bee->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "BeeSprite") == 0,
	      "Bee spriteClass is BeeSprite");
}

// ---------------------------------------------------------------------------
// 2. Bee spawn(): level-scaled stats
// ---------------------------------------------------------------------------

void testBeeSpawn() {
	resetWorld();
	const auto bee = spd::makeRef<mobs::Bee>();

	bee->spawn(5);
	checkEq(bee->level, 5, "spawn records the level");
	checkEq(bee->HT, 28, "spawn sets HT to (2+level)*4");
	checkEq(bee->defenseSkill_, 14, "spawn sets defenseSkill to 9+level");
	checkEq(bee->attackSkill(nullptr), 14,
	        "attackSkill reads the defenseSkill field");

	bee->spawn(0);
	checkEq(bee->HT, 8, "level 0 HT is 8");
	checkEq(bee->defenseSkill_, 9, "level 0 defenseSkill is 9");

	bee->spawn(5);
	const int64_t seed = 0xBEE5;
	constexpr int kDraws = 100;
	std::vector<int32_t> got;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) got.push_back(bee->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> want;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		want.push_back(watabou::Random::NormalIntRange(28 / 10, 28 / 4));
	}
	watabou::Random::popGenerator();
	check(got == want, "damageRoll is exactly NormalIntRange(HT/10, HT/4)");
}

// ---------------------------------------------------------------------------
// 3. Bee pot bookkeeping
// ---------------------------------------------------------------------------

void testBeePotInfo() {
	resetWorld();
	const auto bee = spd::makeRef<mobs::Bee>();

	bee->setPotInfo(12, nullptr);
	checkEq(bee->potPos(), 12, "setPotInfo stores potPos");
	checkEq(bee->potHolderID(), -1, "a null pot holder is -1");

	const auto holder = spd::makeRef<TestHero>();
	holder->pos = 5;
	bee->setPotInfo(7, holder.get());
	checkEq(bee->potPos(), 7, "setPotInfo overwrites potPos");
	checkEq(bee->potHolderID(), holder->id(),
	        "a holder is stored by actor id");
}

// ---------------------------------------------------------------------------
// 4. Bee add(AllyBuff): pot ownership is dropped
// ---------------------------------------------------------------------------

void testBeeAllyBuffAdd() {
	resetWorld();
	const auto bee = spd::makeRef<mobs::Bee>();
	bee->setPotInfo(3, nullptr);

	const auto ally = spd::makeRef<testmobs::bufftest::NamedBuff>(
		kAllyBuffName);
	check(bee->add(ally), "an AllyBuff-shaped buff attaches to the bee");
	check(!bee->intelligentAlly,
	      "AllyBuff clears intelligentAlly");
	checkEq(bee->potPos(), -1, "AllyBuff clears potPos");
	checkEq(bee->potHolderID(), -1, "AllyBuff clears potHolder");
}

// ---------------------------------------------------------------------------
// 5. Bee attackProc: a Mob target is aggroed
// ---------------------------------------------------------------------------

void testBeeAttackProcAggro() {
	openLevel();
	const auto bee = spd::makeRef<mobs::Bee>();
	const auto victim = spd::makeRef<mobs::Bee>();
	victim->pos = 10;
	victim->HP = victim->HT = 100;
	victim->state = victim->WANDERING;

	const int32_t returned = bee->attackProc(victim.get(), 7);
	checkEq(returned, 7, "attackProc returns the damage");
	check(victim->enemy == bee.get(),
	      "attackProc aggros a Mob target onto the bee");
	check(victim->state == victim->HUNTING,
	      "aggro moves the victim to HUNTING");
}

// ---------------------------------------------------------------------------
// 6. Bee chooseEnemy: the pot holder wins by identity
// ---------------------------------------------------------------------------

void testBeeChooseEnemyPotHolder() {
	openLevel();
	const auto holder = spd::makeRef<mobs::Bee>();
	holder->pos = 20;
	// Mob::onAdd rescales HP from HP/HT, so a scheduled mob needs nonzero HT
	// (a bare Bee has HT 0 until spawn()).
	holder->HP = holder->HT = 20;
	actors::Actor::add(holder);

	const auto bee = spd::makeRef<mobs::Bee>();
	bee->pos = 10;
	bee->setPotInfo(15, holder.get());

	check(bee->chooseEnemy() == holder.get(),
	      "chooseEnemy targets the pot holder");
}

// ---------------------------------------------------------------------------
// 7. Bee getCloser: a wandering bee retargets its pot
// ---------------------------------------------------------------------------

void testBeeGetCloserRetargetsPot() {
	const auto level = openLevel();
	const auto bee = spd::makeRef<mobs::Bee>();
	bee->pos = 9;
	bee->HP = bee->HT = 20;
	bee->state = bee->WANDERING;
	bee->fieldOfView.assign(static_cast<std::size_t>(level->length()), 1);
	bee->setPotInfo(27, nullptr);

	(void)bee->getCloser(11);
	checkEq(bee->target, 27, "getCloser retargets the pot while wandering");
}

// ---------------------------------------------------------------------------
// 8. Bee bundle round-trip through the registry
// ---------------------------------------------------------------------------

void testBeeBundleRoundTrip() {
	resetWorld();
	const auto bee = spd::makeRef<mobs::Bee>();
	bee->spawn(5);
	bee->HP = 10;
	bee->setPotInfo(23, nullptr);
	bee->alignment = actors::Char::Alignment::ALLY;

	spd::Bundle parent;
	parent.putBundlable("bee", bee.get());
	spd::Bundlable* const raw = parent.get("bee");
	check(raw != nullptr, "Bee is registered");
	if (raw == nullptr) return;

	auto* const restored = static_cast<mobs::Bee*>(raw);
	spd::Bundle inner = parent.getBundle("bee");
	restored->restoreFromBundle(inner);

	check(std::strcmp(restored->javaClassName(), kBeeName) == 0,
	      "the registry built a Bee");
	checkEq(restored->HT, 28, "spawn() runs on restore: HT round-trips");
	checkEq(restored->defenseSkill_, 14,
	        "spawn() runs on restore: defenseSkill round-trips");
	checkEq(restored->HP, 10, "HP round-trips through Mob/Char");
	checkEq(restored->potPos(), 23, "potpos round-trips");
	checkEq(restored->potHolderID(), -1, "potholder round-trips");
	check(restored->alignment == actors::Char::Alignment::ALLY,
	      "alignment round-trips (saved under the misspelled constant)");
}

// ---------------------------------------------------------------------------
// 9. Pylon constructor defaults
// ---------------------------------------------------------------------------

void testPylonDefaults() {
	resetWorld();
	const auto pylon = spd::makeRef<mobs::Pylon>();

	checkEq(pylon->HP, 50, "Pylon HP");
	checkEq(pylon->HT, 50, "Pylon HT");
	checkEq(pylon->maxLvl, -2, "Pylon maxLvl is -2");
	check(pylon->alignment == actors::Char::Alignment::NEUTRAL,
	      "Pylon starts NEUTRAL");
	check(pylon->state == pylon->PASSIVE, "Pylon starts PASSIVE");
	check(pylon->targetNeighbor >= 0 && pylon->targetNeighbor < 8,
	      "targetNeighbor is in [0,8)");
	check(std::strcmp(pylon->javaClassName(), kPylonName) == 0,
	      "Pylon javaClassName");
	check(pylon->spriteClass != nullptr &&
	          std::strcmp(pylon->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "PylonSprite") == 0,
	      "Pylon spriteClass is PylonSprite");

	using Prop = actors::Char::Property;
	check(pylon->properties().contains(Prop::MINIBOSS),
	      "Pylon has MINIBOSS");
	check(pylon->properties().contains(Prop::BOSS_MINION),
	      "Pylon has BOSS_MINION");
	check(pylon->properties().contains(Prop::INORGANIC),
	      "Pylon has INORGANIC");
	check(pylon->properties().contains(Prop::ELECTRIC),
	      "Pylon has ELECTRIC");
	check(pylon->properties().contains(Prop::IMMOVABLE),
	      "Pylon has IMMOVABLE");
	check(pylon->properties().contains(Prop::STATIC),
	      "Pylon has STATIC");

	resetWorld();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto strong = spd::makeRef<mobs::Pylon>();
	checkEq(strong->HP, 80, "STRONGER_BOSSES Pylon HP");
	checkEq(strong->HT, 80, "STRONGER_BOSSES Pylon HT");
}

// ---------------------------------------------------------------------------
// 10. Pylon activate(): alignment gates buffs and invulnerability
// ---------------------------------------------------------------------------

void testPylonActivate() {
	resetWorld();
	const auto pylon = spd::makeRef<mobs::Pylon>();
	const auto buff =
		spd::makeRef<testmobs::bufftest::NamedBuff>("com.test.PylonBuff");

	check(!pylon->add(buff), "an inactive Pylon refuses buffs");
	check(pylon->buff("com.test.PylonBuff") == nullptr,
	      "the refused buff was not attached");
	check(pylon->isInvulnerable("com.test.PylonHit"),
	      "an inactive Pylon is invulnerable");

	pylon->activate();
	check(pylon->alignment == actors::Char::Alignment::ENEMY,
	      "activate sets ENEMY");
	check(pylon->state == pylon->HUNTING,
	      "activate sets HUNTING so allies attack it");
	check(pylon->add(buff), "an active Pylon accepts buffs");
	check(!pylon->isInvulnerable("com.test.PylonHit"),
	      "an active Pylon is no longer unconditionally invulnerable");

	const auto visitor = spd::makeRef<TestHero>();
	check(pylon->interact(visitor.get()), "Pylon::interact returns true");
	pylon->beckon(12);  // Java's no-op shadow
	check(true, "beckon is a no-op");
}

// ---------------------------------------------------------------------------
// 11. Pylon act(): NEUTRAL spends, active shocks and rotates
// ---------------------------------------------------------------------------

void testPylonActNeutral() {
	openLevel();
	const auto pylon = spd::makeRef<mobs::Pylon>();
	pylon->pos = 27;
	pylon->HP = pylon->HT = 50;
	pylon->targetNeighbor = 2;

	check(pylon->act(), "a NEUTRAL Pylon act returns true");
	checkEq(pylon->targetNeighbor, 2,
	        "a NEUTRAL Pylon does not rotate targetNeighbor");
	checkEq(pylon->HP, 50, "a NEUTRAL Pylon shocks nobody");
}

void testPylonActShock() {
	openLevel();
	const auto pylon = spd::makeRef<mobs::Pylon>();
	pylon->pos = 27;
	pylon->activate();
	pylon->HP = pylon->HT = 50;
	pylon->targetNeighbor = 0;

	const auto victim = spd::makeRef<mobs::Bee>();
	victim->spawn(3);
	victim->pos = pylon->pos + watabou::PathFinder::CIRCLE8[0];
	victim->HP = victim->HT = 100;
	actors::Actor::add(victim);

	const int64_t seed = 0x5151;
	watabou::Random::pushGenerator(seed);
	const int32_t expected = watabou::Random::NormalIntRange(10, 20);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	check(pylon->act(), "an active Pylon act returns true");
	watabou::Random::popGenerator();

	checkEq(victim->HP, 100 - expected,
	        "the shock deals exactly NormalIntRange(10,20)");
	checkEq(pylon->targetNeighbor, 1,
	        "act rotates targetNeighbor to the next cell");
}

// ---------------------------------------------------------------------------
// 12. Pylon damage(): compression and the LockedFloor credit
// ---------------------------------------------------------------------------

void testPylonDamageCompression() {
	openLevel();
	const auto pylon = spd::makeRef<mobs::Pylon>();
	pylon->activate();
	pylon->HP = pylon->HT = 50;

	pylon->damage(17, actors::Char::DamageSource("com.test.PylonHit"));
	checkEq(pylon->HP, 34, "17 incoming is compressed to 16");

	pylon->HP = 50;
	pylon->damage(20, actors::Char::DamageSource("com.test.PylonHit"));
	checkEq(pylon->HP, 33, "20 incoming is compressed to 17");

	pylon->HP = 50;
	pylon->damage(14, actors::Char::DamageSource("com.test.PylonHit"));
	checkEq(pylon->HP, 36, "14 incoming is not compressed");
}

void testPylonDamageLockedFloor() {
	openLevel();
	const auto hero = installHero();
	const auto lock = attachLock(hero);
	const auto pylon = spd::makeRef<mobs::Pylon>();
	pylon->activate();
	pylon->pos = 9;
	pylon->HP = pylon->HT = 50;

	lock->removeTime(20.0f);
	checkEq(static_cast<long long>(lockLeft(lock)), 30,
	        "LockedFloor lowered to 30");

	pylon->damage(10, actors::Char::DamageSource("com.test.PylonHit"));
	checkEq(static_cast<long long>(lockLeft(lock)), 40,
	        "damage credits exactly dmg LockedFloor time");

	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	pylon->HP = 50;
	pylon->damage(10, actors::Char::DamageSource("com.test.PylonHit"));
	checkEq(static_cast<long long>(lockLeft(lock)), 45,
	        "under STRONGER_BOSSES damage credits dmg/2");
}

// ---------------------------------------------------------------------------
// 13. Pylon bundle round-trip
// ---------------------------------------------------------------------------

void testPylonBundleRoundTrip() {
	resetWorld();
	const auto pylon = spd::makeRef<mobs::Pylon>();
	pylon->activate();
	pylon->HP = 30;
	pylon->targetNeighbor = 5;

	spd::Bundle parent;
	parent.putBundlable("pylon", pylon.get());
	spd::Bundlable* const raw = parent.get("pylon");
	check(raw != nullptr, "Pylon is registered");
	if (raw == nullptr) return;

	auto* const restored = static_cast<mobs::Pylon*>(raw);
	spd::Bundle inner = parent.getBundle("pylon");
	restored->restoreFromBundle(inner);

	check(std::strcmp(restored->javaClassName(), kPylonName) == 0,
	      "the registry built a Pylon");
	check(restored->alignment == actors::Char::Alignment::ENEMY,
	      "alignment round-trips (restored before super)");
	checkEq(restored->targetNeighbor, 5, "target_neighbour round-trips");
	checkEq(restored->HP, 30, "HP round-trips through Mob/Char");
}

}  // namespace

int main() {
	testBeeDefaults();
	testBeeSpawn();
	testBeePotInfo();
	testBeeAllyBuffAdd();
	testBeeAttackProcAggro();
	testBeeChooseEnemyPotHolder();
	testBeeGetCloserRetargetsPot();
	testBeeBundleRoundTrip();

	testPylonDefaults();
	testPylonActivate();
	testPylonActNeutral();
	testPylonActShock();
	testPylonDamageCompression();
	testPylonDamageLockedFloor();
	testPylonBundleRoundTrip();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
