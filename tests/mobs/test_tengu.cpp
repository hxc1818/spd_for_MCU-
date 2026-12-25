// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu.
//
// WHAT THIS PINS (Tengu.java v4.0.3, 1142 lines)
//  1. The instance initializers (:87-99, :349-354): HP == HT == 200 (250 under
//     STRONGER_BOSSES), EXP 20, defenseSkill 15, viewDistance 12, the
//     TenguSprite dotted name and the BOSS property; the ability fields; the
//     Hunting replacement; the Roots/Blindness/Dread/Terror immunities.
//  2. damageRoll (:103) is exactly NormalIntRange(6,12), attackSkill (:107-112)
//     is 10 adjacent and 20 otherwise, drRoll (:117) is Char::drRoll() first
//     then NormalIntRange(0,5).
//  3. canAttack (:236-238): the Ballistica PROJECTILE collision must be the
//     enemy cell (a wall between makes it false).
//  4. add (:123-129): an off-level Tengu refuses ordinary buffs, accepts Doom
//     and anything while `loading`; a scheduled Tengu accepts everything.
//  5. damage (:131-204): the one-bracket-per-hit clamp and the deferred jump
//     actor, the phase-1 clamp to HT/2 with the recorded progress() call, the
//     deferred progress() on a FIGHT_ARENA death, and the LockedFloor credit
//     (with and without STRONGER_BOSSES).
//  6. targetAbilityUses/canUseAbility (:450-490): the cooldown ladder,
//     including the "very behind" and "moderately behind" rules.
//  7. useAbility (:492-559): the first two abilities are always Bomb then
//     Shocker, and the thrown items arm the matching buffs.
//  8. throwBomb (:566-605) + BombAbility (:607-743) + BombItem (:708-742):
//     neighbour selection, the 3-turn countdown, the 2-cell blast (Tengu
//     excluded), the hero score penalty, and the buff/BombItem save keys.
//  9. throwFire (:749-764) + FireAbility (:766-925) + FireBlob (:846-924):
//     CIRCLE8 direction, the spreading cone, the blob seeding, the
//     one-turn decay and the Burning ignition (Tengu excluded).
// 10. throwShocker (:932-973) + ShockerAbility (:975-1141) + ShockerBlob
//     (:1041-1100) + ShockerItem (:1102-1139): the placement rules, the
//     ordinal alternation, the blob shock damage (Tengu excluded) and the
//     item arming.
// 11. storeInBundle/restoreFromBundle for Tengu and every nested ability.
// 12. The registry resolves all eight registered classes.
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Tengu.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace blobs = actors::blobs;
namespace buffs = actors::buffs;
namespace hero_ns = actors::hero;
namespace mobs = actors::mobs;
namespace levels = game::levels;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kTenguName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu";
const char* const kBombAbilityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$BombAbility";
const char* const kBombItemName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$BombAbility$"
	"BombItem";
const char* const kFireAbilityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$FireAbility";
const char* const kFireBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$FireAbility$"
	"FireBlob";
const char* const kShockerAbilityName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$"
	"ShockerAbility";
const char* const kShockerBlobName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$"
	"ShockerAbility$ShockerBlob";
const char* const kShockerItemName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$"
	"ShockerAbility$ShockerItem";

const char* const kBurningName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kDoomName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";
const char* const kRootsName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kDreadName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kTerrorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";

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
// held allies, no limited drops, no challenges, a fresh scoreboard, the default
// RNG stack, no PrisonBossLevel seam and no lingering thrown item.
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
	mobs::Tengu::clearPrisonBossStateForTest();
	mobs::Tengu::throwingChar = nullptr;
}

spd::Ref<TestLevel> openLevel(int w = 9, int h = 9) {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, w, h);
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

// The heroChar seam for a real Dungeon::hero (tests that need the actual
// Hero field, e.g. useAbility's Dungeon.hero reads).
actors::Char* realHeroProvider() {
	return game::Dungeon::hero.get();
}

// LockedFloor.left is private; its own save key is the observable.
float lockLeft(const spd::Ref<buffs::LockedFloor>& lock) {
	spd::Bundle bundle;
	lock->storeInBundle(bundle);
	return bundle.getFloat("left");
}

// Finds the first scheduled actor whose Java class name is `name`.
bool hasActorNamed(const char* name) {
	for (const spd::Ref<actors::Actor>& a : actors::Actor::all()) {
		if (std::strcmp(a->javaClassName(), name) == 0) {
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults and immunities
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto t = spd::makeRef<mobs::Tengu>();

	checkEq(t->HP, 200, "Tengu HP");
	checkEq(t->HT, 200, "Tengu HT");
	checkEq(t->EXP, 20, "Tengu EXP");
	checkEq(t->defenseSkill_, 15, "Tengu defenseSkill field");
	checkEq(t->viewDistance, 12, "Tengu viewDistance");
	check(t->properties().contains(actors::Char::Property::BOSS),
	      "Tengu has the BOSS property");
	check(std::strcmp(t->javaClassName(), kTenguName) == 0,
	      "Tengu javaClassName");
	check(t->spriteClass != nullptr &&
	          std::strcmp(t->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "TenguSprite") == 0,
	      "Tengu spriteClass is TenguSprite");
	check(t->alignment == actors::Char::Alignment::ENEMY,
	      "Tengu alignment ENEMY (Mob's constructor)");
	check(t->HUNTING != nullptr, "HUNTING is installed");
	check(t->state == t->SLEEPING, "a fresh Tengu is SLEEPING");

	checkEq(t->lastAbility, -1, "lastAbility starts -1");
	checkEq(t->abilitiesUsed, 0, "abilitiesUsed starts 0");
	checkEq(t->arenaJumps, 0, "arenaJumps starts 0");
	checkEq(t->abilityCooldown, 2, "abilityCooldown starts 2");
	check(!t->loading, "not loading");
	check(!t->bossBarAssigned, "the boss bar is not assigned yet");
	checkEq(t->progressCalls, 0, "no progress() call yet");

	const char* const immune[] = {kRootsName, kBlindnessName, kDreadName,
	                              kTerrorName};
	for (const char* const name : immune) {
		check(t->isImmune(actors::Char::DamageSource(name)),
		      "Tengu is immune to each initializer entry");
	}
	check(!t->isImmune(actors::Char::DamageSource(kBurningName)),
	      "an unlisted class is not immune");

	// notice(): the BossHealthBar stand-in is assigned exactly once.
	t->notice();
	check(t->bossBarAssigned, "notice assigns the boss bar");
	t->bossBarAssigned = false;
	t->notice();
	check(t->bossBarAssigned, "notice assigns it again after a reset");

	resetWorld();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto strong = spd::makeRef<mobs::Tengu>();
	checkEq(strong->HP, 250, "STRONGER_BOSSES Tengu HP");
	checkEq(strong->HT, 250, "STRONGER_BOSSES Tengu HT");
}

// ---------------------------------------------------------------------------
// 2. damageRoll / attackSkill / drRoll
// ---------------------------------------------------------------------------

void testCombatStats() {
	const auto level = openLevel();
	const auto t = spd::makeRef<mobs::Tengu>();
	t->pos = 40;
	t->HP = t->HT = 200;

	const int64_t seed = 0x7e190001;
	constexpr int kDraws = 200;

	std::vector<int32_t> got;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) got.push_back(t->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> want;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		want.push_back(watabou::Random::NormalIntRange(6, 12));
	}
	watabou::Random::popGenerator();
	check(got == want, "damageRoll is exactly NormalIntRange(6,12)");

	// Adjacent: Chebyshev distance 1 -> attack skill 10.
	const auto adjacent = spd::makeRef<TestEnemy>();
	adjacent->pos = 41;
	checkEq(t->attackSkill(adjacent.get()), 10,
	        "attackSkill is 10 when adjacent");
	adjacent->pos = 10;
	checkEq(t->attackSkill(adjacent.get()), 20,
	        "attackSkill is 20 when not adjacent");

	watabou::Random::pushGenerator(seed);
	const int32_t base = t->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 5);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t gotDr = t->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(gotDr, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,5)");
	checkEq(nextGot, nextExpected, "drRoll consumes exactly those draws");

	(void)level;
}

// ---------------------------------------------------------------------------
// 3. canAttack
// ---------------------------------------------------------------------------

void testCanAttack() {
	const auto level = openLevel();
	const auto t = spd::makeRef<mobs::Tengu>();
	t->pos = 40;

	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 41;
	check(t->canAttack(enemy.get()), "an adjacent enemy is attackable");

	// A wall between Tengu and the enemy stops the projectile short.
	level->map[41] = levels::Terrain::WALL;
	level->buildFlagMaps();
	enemy->pos = 42;
	check(!t->canAttack(enemy.get()),
	      "a wall between makes the projectile collide early");
}

// ---------------------------------------------------------------------------
// 4. add: the off-level buff gate
// ---------------------------------------------------------------------------

void testAddGating() {
	resetWorld();
	const auto t = spd::makeRef<mobs::Tengu>();

	const auto plain =
		spd::makeRef<testmobs::bufftest::NamedBuff>("com.test.Plain");
	check(!plain->attachTo(*t), "an off-level Tengu refuses a plain buff");
	check(t->buff("com.test.Plain") == nullptr,
	      "the refused buff is not attached");

	const auto doom = spd::makeRef<buffs::Doom>();
	check(doom->attachTo(*t), "Doom is allowed off-level");
	check(t->buff(kDoomName) != nullptr, "Doom is attached");

	t->loading = true;
	const auto duringLoad =
		spd::makeRef<testmobs::bufftest::NamedBuff>("com.test.Loading");
	check(duringLoad->attachTo(*t), "loading allows any buff");
	t->loading = false;

	actors::Actor::add(t);
	const auto inWorld =
		spd::makeRef<testmobs::bufftest::NamedBuff>("com.test.InWorld");
	check(inWorld->attachTo(*t), "a scheduled Tengu accepts buffs");
	check(t->buff("com.test.InWorld") != nullptr, "the buff is attached");
}

// ---------------------------------------------------------------------------
// 5. damage: bracket clamp, jump actor, phase transitions, LockedFloor
// ---------------------------------------------------------------------------

void testDamageBracketJump() {
	const auto level = openLevel();
	const auto t = spd::makeRef<mobs::Tengu>();
	t->pos = 40;
	t->HP = 26;
	t->HT = 200;
	t->state = t->HUNTING;
	level->mobs.add(t);
	actors::Actor::add(t);

	mobs::Tengu::setPrisonBossStateForTest(
		mobs::Tengu::PrisonBossState::FIGHT_ARENA);

	t->damage(10, actors::Char::DamageSource("com.test.TenguHit"));

	checkEq(t->HP, 16, "one hit cannot cross more than one HP bracket");
	check(hasActorNamed(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$2"),
	      "a bracket crossing schedules the deferred jump");

	const int oldPos = t->pos;
	actors::Actor::processOne();
	check(t->pos != oldPos, "the jump actor teleported Tengu");
	check(level->passable[static_cast<size_t>(t->pos)] != 0,
	      "the jump destination is passable");
}

void testPhaseTransitions() {
	const auto level = openLevel();
	const auto t = spd::makeRef<mobs::Tengu>();
	t->pos = 40;
	t->HT = 200;
	t->HP = 105;
	t->state = t->HUNTING;
	level->mobs.add(t);

	mobs::Tengu::setPrisonBossStateForTest(
		mobs::Tengu::PrisonBossState::FIGHT_START);
	t->damage(10, actors::Char::DamageSource("com.test.TenguHit"));
	checkEq(t->HP, 100, "phase 1 clamps HP at HT/2");
	checkEq(t->progressCalls, 1, "phase 1 records the level progress()");

	mobs::Tengu::setPrisonBossStateForTest(
		mobs::Tengu::PrisonBossState::FIGHT_ARENA);
	t->HP = 10;
	t->damage(20, actors::Char::DamageSource("com.test.TenguHit"));
	checkEq(t->HP, 0, "the arena death leaves HP at 0");
	checkEq(t->progressCalls, 1,
	        "the arena death defers progress() to a VFX actor");
	check(hasActorNamed(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$1"),
	      "the deferred progress actor is scheduled");

	actors::Actor::processOne();
	checkEq(t->progressCalls, 2, "the deferred actor records progress()");

	// isAlive(): 0 HP survives while the boss is still in level.mobs.
	check(t->isAlive(), "0 HP is still alive while in level.mobs");
	level->mobs.remove(t);
	check(!t->isAlive(), "0 HP is dead once removed from level.mobs");
}

void testLockedFloorCredit() {
	openLevel();
	const auto hero = installHero();
	const auto lock = attachLock(hero);
	lock->removeTime(20.0f);  // start at 30 so the credit is visible
	const float before = lockLeft(lock);

	const auto t = spd::makeRef<mobs::Tengu>();
	t->pos = 40;
	t->HT = 200;
	t->HP = 100;
	game::Dungeon::level->mobs.add(t);
	mobs::Tengu::setPrisonBossStateForTest(
		mobs::Tengu::PrisonBossState::FIGHT_ARENA);

	t->damage(10, actors::Char::DamageSource("com.test.TenguHit"));
	checkEq(t->HP, 90, "the hit lands");
	checkBits(lockLeft(lock), before + 10.0f,
	          "10 damage credits exactly 10 LockedFloor time");

	// The challenge credits 2/3 of the damage.
	resetWorld();
	game::Dungeon::challenges = game::Challenges::STRONGER_BOSSES;
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	const auto hero2 = installHero();
	const auto lock2 = attachLock(hero2);
	const float before2 = lockLeft(lock2);  // 20 under the challenge

	const auto strong = spd::makeRef<mobs::Tengu>();
	strong->pos = 40;
	strong->HT = 250;
	strong->HP = 100;
	level->mobs.add(strong);
	mobs::Tengu::setPrisonBossStateForTest(
		mobs::Tengu::PrisonBossState::FIGHT_ARENA);

	strong->damage(9, actors::Char::DamageSource("com.test.TenguHit"));
	const float expected = static_cast<float>(2 * 9) / 3.0f;
	checkBits(lockLeft(lock2), before2 + expected,
	          "STRONGER_BOSSES credits 2*dmg/3 LockedFloor time");
}

// ---------------------------------------------------------------------------
// 6. targetAbilityUses / canUseAbility
// ---------------------------------------------------------------------------

void testAbilityCooldown() {
	resetWorld();
	const auto t = spd::makeRef<mobs::Tengu>();
	t->HT = 200;
	t->HP = 100;

	checkEq(t->targetAbilityUses(), 1, "one ability use at 0 jumps");
	t->arenaJumps = 1;
	checkEq(t->targetAbilityUses(), 3, "1 + 2 per jump");
	t->arenaJumps = 2;
	checkEq(t->targetAbilityUses(), 5, "still 1 + 2 per jump");
	t->arenaJumps = 3;
	checkEq(t->targetAbilityUses(), 8, "jumps 3+ add one extra each");
	t->arenaJumps = 4;
	checkEq(t->targetAbilityUses(), 11, "the 4th jump adds another");

	// Above half health no ability is ever allowed, and the cooldown is not
	// touched.
	t->arenaJumps = 0;
	t->abilityCooldown = 5;
	t->HP = 101;
	check(!t->canUseAbility(), "no ability above HT/2");
	checkEq(t->abilityCooldown, 5, "the early out does not tick the cooldown");

	// Standard ladder: cooldown 1 -> 0 -> allowed; 2 -> 1 -> refused.
	t->HP = 100;
	t->abilityCooldown = 1;
	check(t->canUseAbility(), "cooldown 1 becomes 0 and is allowed");
	t->abilityCooldown = 2;
	check(!t->canUseAbility(), "cooldown 2 becomes 1 and is refused");
	checkEq(t->abilityCooldown, 1, "and stores 1");

	// Every use target reached: refused.
	t->abilityCooldown = 1;
	t->abilitiesUsed = t->targetAbilityUses();
	check(!t->canUseAbility(), "no ability once the target uses are spent");

	// Moderately behind (3+ remaining): the cooldown is capped to 1.
	t->abilitiesUsed = 0;
	t->arenaJumps = 1;  // target 3
	t->abilityCooldown = 5;
	check(!t->canUseAbility(), "moderately behind still waits this turn");
	checkEq(t->abilityCooldown, 1, "the cooldown is capped to 1");
	check(t->canUseAbility(), "and fires the next turn");

	// Very behind (4+ remaining, no challenge): fires immediately.
	t->arenaJumps = 2;  // target 5
	t->abilitiesUsed = 0;
	t->abilityCooldown = 5;
	check(t->canUseAbility(), "very behind fires immediately");
	checkEq(t->abilityCooldown, 0, "the cooldown is forced to 0");
}

// ---------------------------------------------------------------------------
// 7. useAbility: the fixed first two abilities and the armed buffs
// ---------------------------------------------------------------------------

void testUseAbility() {
	const auto level = openLevel(11, 11);
	(void)level;
	const auto t = spd::makeRef<mobs::Tengu>();
	t->pos = 60;
	t->HT = 200;
	t->HP = 100;
	t->state = t->HUNTING;
	actors::Actor::add(t);

	const auto hero = spd::makeRef<hero_ns::Hero>();
	hero->pos = 62;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&realHeroProvider);

	t->abilityCooldown = 1;
	t->abilitiesUsed = 0;
	t->lastAbility = -1;

	check(!t->useAbility(), "the bomb ability does not report fire");
	checkEq(t->lastAbility, mobs::Tengu::BOMB_ABILITY,
	        "the first ability is always the bomb");
	checkEq(t->abilitiesUsed, 1, "one ability used");
	const spd::Ref<buffs::Buff> bomb = t->buff(kBombAbilityName);
	check(bomb != nullptr, "the bomb ability is attached");
	if (bomb != nullptr) {
		check(static_cast<mobs::Tengu::BombAbility*>(bomb.get())->bombPos >=
		          0,
		      "the bomb has a cell");
	}

	// One jump later there is room for the second ability.
	t->arenaJumps = 1;
	t->abilityCooldown = 1;
	check(t->canUseAbility(), "the second use is allowed after a jump");
	check(!t->useAbility(), "the shocker ability does not report fire");
	checkEq(t->lastAbility, mobs::Tengu::SHOCKER_ABILITY,
	        "the second ability is always the shocker");
	check(t->buff(kShockerAbilityName) != nullptr,
	      "the shocker ability is attached");
}

// ---------------------------------------------------------------------------
// 8. BombAbility + BombItem
// ---------------------------------------------------------------------------

void testBombAbility() {
	const auto level = openLevel(11, 11);
	(void)level;
	const auto t = spd::makeRef<mobs::Tengu>();
	t->pos = 60;
	t->HT = t->HP = 200;
	t->state = t->HUNTING;
	actors::Actor::add(t);

	const auto target = spd::makeRef<TestEnemy>();
	target->pos = 62;
	target->HP = target->HT = 1000;
	actors::Actor::add(target);

	check(mobs::Tengu::throwBomb(t.get(), target.get()),
	      "the bomb is thrown");
	const spd::Ref<buffs::Buff> raw = t->buff(kBombAbilityName);
	check(raw != nullptr, "BombAbility is attached");
	if (raw == nullptr) return;
	auto* const bomb = static_cast<mobs::Tengu::BombAbility*>(raw.get());
	checkEq(bomb->bombPos, 61, "the closest free target neighbour");
	checkEq(bomb->timer, 3, "the timer starts at 3");

	const int targetHp = target->HP;
	const int tenguHp = t->HP;

	check(bomb->act(), "countdown 3");
	check(bomb->act(), "countdown 2");
	check(bomb->act(), "countdown 1");
	checkEq(bomb->timer, 0, "the timer reached 0");
	check(bomb->act(), "the explosion acts");

	const int lost = targetHp - target->HP;
	const int min = 5 + game::Dungeon::scalingDepth();
	const int max = 10 + game::Dungeon::scalingDepth() * 2;
	check(lost >= min && lost <= max,
	      "the blast damage is NormalIntRange(5+depth, 10+2*depth)");
	checkEq(t->HP, tenguHp, "Tengu is excluded from its own blast");
	check(t->buff(kBombAbilityName) == nullptr,
	      "the bomb ability detached after exploding");

	// The hero pays score for standing in the blast.
	resetWorld();
	const auto level2 = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level2, 11, 11);
	game::Dungeon::level = level2;
	const auto t2 = spd::makeRef<mobs::Tengu>();
	t2->pos = 60;
	t2->HT = t2->HP = 200;
	actors::Actor::add(t2);
	installHero(62);
	game::Statistics::qualifiedForBossChallengeBadge = true;
	game::Statistics::bossScores[1] = 0;

	const auto bomb2 = spd::makeRef<mobs::Tengu::BombAbility>();
	check(bomb2->attachTo(*t2), "a BombAbility attaches to Tengu");
	bomb2->bombPos = 61;
	bomb2->timer = 0;
	bomb2->act();
	check(!game::Statistics::qualifiedForBossChallengeBadge,
	      "a hero in the blast loses the boss-challenge badge");
	checkEq(game::Statistics::bossScores[1], -100,
	        "a hero in the blast loses 100 boss score");

	// BombItem: it refuses pickup and arms the ability on throw.
	const auto item = spd::makeRef<mobs::Tengu::BombAbility::BombItem>();
	check(!item->doPickUp(nullptr, 0), "BombItem refuses pickup");
	check(item->dropsDownHeap, "BombItem drops down the heap");
	check(item->unique, "BombItem is unique");
	mobs::Tengu::throwingChar = t2.get();
	item->onThrow(70);
	const spd::Ref<buffs::Buff> armed = t2->buff(kBombAbilityName);
	check(armed != nullptr, "onThrow arms a BombAbility");
	if (armed != nullptr) {
		checkEq(static_cast<mobs::Tengu::BombAbility*>(armed.get())
		            ->bombPos,
		        70, "the armed cell is the thrown cell");
	}
	check(mobs::Tengu::throwingChar == nullptr,
	      "onThrow consumes throwingChar");
}

// ---------------------------------------------------------------------------
// 9. FireAbility + FireBlob
// ---------------------------------------------------------------------------

void testFireAbility() {
	const auto level = openLevel(15, 15);
	const auto t = spd::makeRef<mobs::Tengu>();
	t->pos = 7 + 7 * 15;
	t->HT = t->HP = 200;
	actors::Actor::add(t);

	const auto target = spd::makeRef<TestEnemy>();
	target->pos = 10 + 7 * 15;

	check(mobs::Tengu::throwFire(t.get(), target.get()),
	      "the fire ability is usable in a straight line");
	const spd::Ref<buffs::Buff> raw = t->buff(kFireAbilityName);
	check(raw != nullptr, "FireAbility is attached");
	if (raw == nullptr) return;
	auto* const fire = static_cast<mobs::Tengu::FireAbility*>(raw.get());
	checkEq(fire->direction, 3, "east is CIRCLE8 index 3");
	check(!fire->curCells.has_value(), "no cells before the first turn");

	const spd::Class* const fireBlobClass = spd::findClass(kFireBlobName);
	check(fireBlobClass != nullptr, "FireBlob is registered");
	if (fireBlobClass == nullptr) return;

	check(fire->act(), "the first fire turn runs");
	check(fire->curCells.has_value() && fire->curCells->size() == 3,
	      "the first turn seeds the three forward cells");
	const spd::Ref<blobs::Blob> blob = level->blobs.get(fireBlobClass);
	check(blob != nullptr, "the FireBlob was seeded into the level");
	if (blob == nullptr) return;
	const int32_t centre = t->pos;
	checkEq(blob->cur[static_cast<size_t>(centre + watabou::PathFinder::CIRCLE8[3])],
	        2, "the forward cell holds 2");
	checkEq(blob->cur[static_cast<size_t>(centre + watabou::PathFinder::CIRCLE8[2])],
	        2, "the left-forward cell holds 2");
	checkEq(blob->cur[static_cast<size_t>(centre + watabou::PathFinder::CIRCLE8[4])],
	        2, "the right-forward cell holds 2");

	const int volumeBefore = blob->volume;
	check(fire->act(), "the second fire turn runs");
	check(blob->volume > volumeBefore, "the cone grows on the second turn");

	// A char standing in a FireBlob's cell catches Burning when the field
	// decays; Tengu itself never does.
	resetWorld();
	openLevel(9, 9);
	const auto victim = spd::makeRef<TestEnemy>();
	victim->pos = 40;
	victim->HP = victim->HT = 1000;
	actors::Actor::add(victim);
	const auto tengu = spd::makeRef<mobs::Tengu>();
	tengu->pos = 41;
	tengu->HT = tengu->HP = 200;
	actors::Actor::add(tengu);

	const spd::Class* const cls = spd::findClass(kFireBlobName);
	const spd::Ref<blobs::Blob> onVictim = blobs::Blob::seed(40, 2, cls);
	const spd::Ref<blobs::Blob> onTengu = blobs::Blob::seed(41, 2, cls);
	check(onVictim == onTengu, "both seeds share one FireBlob instance");

	onVictim->act();  // 2 -> 1
	check(victim->buff(kBurningName) == nullptr,
	      "no ignition while the field is still 1");
	onVictim->act();  // 1 -> 0: ignite
	check(victim->buff(kBurningName) != nullptr,
	      "the decaying field ignites the victim");
	check(tengu->buff(kBurningName) == nullptr,
	      "Tengu is excluded from its own fire");
}

// ---------------------------------------------------------------------------
// 10. ShockerAbility + ShockerBlob + ShockerItem
// ---------------------------------------------------------------------------

void testShockerAbility() {
	const auto level = openLevel(11, 11);
	const auto t = spd::makeRef<mobs::Tengu>();
	t->pos = 60;
	t->HT = t->HP = 200;
	actors::Actor::add(t);

	const auto target = spd::makeRef<TestEnemy>();
	target->pos = 62;

	const auto hero = spd::makeRef<hero_ns::Hero>();
	hero->pos = 12;
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&realHeroProvider);

	check(mobs::Tengu::throwShocker(t.get(), target.get()),
	      "the shocker is thrown");
	const spd::Ref<buffs::Buff> raw = t->buff(kShockerAbilityName);
	check(raw != nullptr, "ShockerAbility is attached");
	if (raw == nullptr) return;
	auto* const shocker = static_cast<mobs::Tengu::ShockerAbility*>(raw.get());
	check(shocker->shockerPos >= 0, "the shocker cell is on the map");
	check(!shocker->shockingOrdinals.has_value(),
	      "the ordinal parity is undecided at first");

	const spd::Class* const blobClass = spd::findClass(kShockerBlobName);
	check(blobClass != nullptr, "ShockerBlob is registered");
	if (blobClass == nullptr) return;

	check(shocker->act(), "the first shocker turn runs");
	check(shocker->shockingOrdinals.has_value(),
	      "the first turn decides the ordinal parity");
	const bool firstOrdinal = *shocker->shockingOrdinals;
	const spd::Ref<blobs::Blob> blob = level->blobs.get(blobClass);
	check(blob != nullptr, "the ShockerBlob was seeded");
	if (blob != nullptr) {
		checkEq(blob->cur[static_cast<size_t>(shocker->shockerPos)], 1,
		        "the shocker cell holds 1");
		const int32_t start = firstOrdinal ? 0 : 1;
		const int32_t altCell =
			shocker->shockerPos +
			watabou::PathFinder::CIRCLE8[static_cast<size_t>(start)];
		check(altCell >= 0 &&
		          static_cast<size_t>(altCell) < blob->cur.size() &&
		          blob->cur[static_cast<size_t>(altCell)] == 2,
		      "the alternating neighbour holds 2");
	}

	check(shocker->act(), "the second shocker turn runs");
	checkEq(*shocker->shockingOrdinals, !firstOrdinal,
	        "the ordinal parity alternates");

	// ShockerBlob damage: one cell, one shock, Tengu excluded.
	resetWorld();
	openLevel(9, 9);
	const auto victim = spd::makeRef<TestEnemy>();
	victim->pos = 40;
	victim->HP = victim->HT = 1000;
	actors::Actor::add(victim);
	const auto tengu = spd::makeRef<mobs::Tengu>();
	tengu->pos = 41;
	tengu->HT = tengu->HP = 200;
	actors::Actor::add(tengu);

	const int victimHp = victim->HP;
	const int tenguHp = tengu->HP;
	const spd::Class* const cls = spd::findClass(kShockerBlobName);
	const spd::Ref<blobs::Blob> field = blobs::Blob::seed(40, 1, cls);
	blobs::Blob::seed(41, 1, cls);
	field->act();
	checkEq(victimHp - victim->HP, 2 + game::Dungeon::scalingDepth(),
	        "the shock deals 2 + scalingDepth");
	checkEq(tengu->HP, tenguHp, "Tengu is not shocked by its own blob");

	// ShockerItem arms the ability on throw.
	resetWorld();
	openLevel(9, 9);
	const auto t2 = spd::makeRef<mobs::Tengu>();
	t2->pos = 40;
	t2->HT = t2->HP = 200;
	actors::Actor::add(t2);
	const auto item =
		spd::makeRef<mobs::Tengu::ShockerAbility::ShockerItem>();
	check(item->dropsDownHeap, "ShockerItem drops down the heap");
	check(item->unique, "ShockerItem is unique");
	check(!item->doPickUp(nullptr, 0), "ShockerItem refuses pickup");
	mobs::Tengu::throwingChar = t2.get();
	item->onThrow(70);
	const spd::Ref<buffs::Buff> armed = t2->buff(kShockerAbilityName);
	check(armed != nullptr, "onThrow arms a ShockerAbility");
	if (armed != nullptr) {
		checkEq(static_cast<mobs::Tengu::ShockerAbility*>(armed.get())
		            ->shockerPos,
		        70, "the armed cell is the thrown cell");
	}
}

// ---------------------------------------------------------------------------
// 11. Bundle round-trips
// ---------------------------------------------------------------------------

void testBundleRoundTrip() {
	resetWorld();
	const auto t = spd::makeRef<mobs::Tengu>();
	t->lastAbility = 1;
	t->abilitiesUsed = 3;
	t->arenaJumps = 2;
	t->abilityCooldown = 7;
	t->HP = 123;
	t->HT = 200;
	t->state = t->HUNTING;

	spd::Bundle bundle;
	t->storeInBundle(bundle);
	check(bundle.contains("last_ability"), "writes last_ability");
	check(bundle.contains("abilities_used"), "writes abilities_used");
	check(bundle.contains("arena_jumps"), "writes arena_jumps");
	check(bundle.contains("ability_cooldown"), "writes ability_cooldown");

	const auto restored = spd::makeRef<mobs::Tengu>();
	restored->restoreFromBundle(bundle);
	checkEq(restored->lastAbility, 1, "lastAbility round-trips");
	checkEq(restored->abilitiesUsed, 3, "abilitiesUsed round-trips");
	checkEq(restored->arenaJumps, 2, "arenaJumps round-trips");
	checkEq(restored->abilityCooldown, 7, "abilityCooldown round-trips");
	checkEq(restored->HP, 123, "HP round-trips through Mob/Char");
	checkEq(restored->HT, 200, "HT round-trips through Mob/Char");
	check(restored->state == restored->HUNTING,
	      "the HUNTING state round-trips");
	check(restored->bossBarAssigned,
	      "restoring assigns the boss bar (BossHealthBar stand-in)");

	// BombAbility.
	const auto bomb = spd::makeRef<mobs::Tengu::BombAbility>();
	bomb->bombPos = 42;
	bomb->timer = 1;
	spd::Bundle bombBundle;
	bomb->storeInBundle(bombBundle);
	check(bombBundle.contains("bomb_pos"), "writes bomb_pos");
	check(bombBundle.contains("timer"), "writes timer");
	const auto bomb2 = spd::makeRef<mobs::Tengu::BombAbility>();
	bomb2->restoreFromBundle(bombBundle);
	checkEq(bomb2->bombPos, 42, "bombPos round-trips");
	checkEq(bomb2->timer, 1, "timer round-trips");

	// FireAbility: cur_cells is written only when non-null.
	const auto fire = spd::makeRef<mobs::Tengu::FireAbility>();
	fire->direction = 5;
	fire->curCells = std::vector<int32_t>{3, 4};
	spd::Bundle fireBundle;
	fire->storeInBundle(fireBundle);
	check(fireBundle.contains("direction"), "writes direction");
	check(fireBundle.contains("cur_cells"), "writes cur_cells");
	const auto fire2 = spd::makeRef<mobs::Tengu::FireAbility>();
	fire2->restoreFromBundle(fireBundle);
	checkEq(fire2->direction, 5, "direction round-trips");
	check(fire2->curCells.has_value() && fire2->curCells->size() == 2 &&
	          (*fire2->curCells)[0] == 3 && (*fire2->curCells)[1] == 4,
	      "curCells round-trips");

	const auto fire3 = spd::makeRef<mobs::Tengu::FireAbility>();
	spd::Bundle fireBundle3;
	fire3->storeInBundle(fireBundle3);
	check(!fireBundle3.contains("cur_cells"),
	      "a null curCells writes no key");
	const auto fire4 = spd::makeRef<mobs::Tengu::FireAbility>();
	fire4->restoreFromBundle(fireBundle3);
	check(!fire4->curCells.has_value(), "a missing key stays null");

	// ShockerAbility: the nullable Boolean follows Java's conditional write.
	const auto shocker = spd::makeRef<mobs::Tengu::ShockerAbility>();
	shocker->shockerPos = 17;
	shocker->shockingOrdinals = true;
	spd::Bundle shockerBundle;
	shocker->storeInBundle(shockerBundle);
	check(shockerBundle.contains("shocker_pos"), "writes shocker_pos");
	check(shockerBundle.contains("shocking_ordinals"),
	      "writes shocking_ordinals when set");
	const auto shocker2 = spd::makeRef<mobs::Tengu::ShockerAbility>();
	shocker2->restoreFromBundle(shockerBundle);
	checkEq(shocker2->shockerPos, 17, "shockerPos round-trips");
	check(shocker2->shockingOrdinals.has_value() &&
	          *shocker2->shockingOrdinals,
	      "shockingOrdinals round-trips");

	const auto shocker3 = spd::makeRef<mobs::Tengu::ShockerAbility>();
	spd::Bundle shockerBundle3;
	shocker3->storeInBundle(shockerBundle3);
	check(!shockerBundle3.contains("shocking_ordinals"),
	      "a null shockingOrdinals writes no key");
	const auto shocker4 = spd::makeRef<mobs::Tengu::ShockerAbility>();
	shocker4->restoreFromBundle(shockerBundle3);
	check(!shocker4->shockingOrdinals.has_value(),
	      "a missing ordinal key stays null");
}

// ---------------------------------------------------------------------------
// 12. Registry round-trip for all eight registered classes
// ---------------------------------------------------------------------------

void testRegistry() {
	resetWorld();
	// Force the TU into this link: its static registrations live there.
	const auto probe = spd::makeRef<mobs::Tengu>();
	(void)probe;

	const char* const names[] = {
		kTenguName,        kBombAbilityName, kFireAbilityName,
		kShockerAbilityName, kBombItemName,   kFireBlobName,
		kShockerBlobName,  kShockerItemName,
	};
	for (const char* const name : names) {
		spd::Bundlable* const raw = spd::newInstance(name);
		check(raw != nullptr, "every Tengu nested class is registered");
		if (raw != nullptr) {
			check(std::strcmp(raw->javaClassName(), name) == 0,
			      "the registry built the class with the right name");
		}
	}

	// A registry-built Tengu restores through a parent bundle.
	const auto source = spd::makeRef<mobs::Tengu>();
	source->abilitiesUsed = 2;
	source->arenaJumps = 1;
	spd::Bundle parent;
	parent.putBundlable("boss", source.get());
	spd::Bundlable* const raw2 = parent.get("boss");
	check(raw2 != nullptr, "Tengu resolves from a bundle");
	if (raw2 == nullptr) return;
	spd::Bundle inner = parent.getBundle("boss");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Tengu*>(raw2);
	checkEq(restored->abilitiesUsed, 2, "abilitiesUsed round-trips");
	checkEq(restored->arenaJumps, 1, "arenaJumps round-trips");

	// The nested FireAbility registry round-trip.
	const auto fireRaw = spd::newInstance(kFireAbilityName);
	check(fireRaw != nullptr, "FireAbility is registered");
	if (fireRaw == nullptr) return;
	auto* const fire = static_cast<mobs::Tengu::FireAbility*>(fireRaw);
	fire->direction = 6;
	fire->curCells = std::vector<int32_t>{9};
	spd::Bundle fireBundle;
	fire->storeInBundle(fireBundle);
	const auto fireRestored = spd::makeRef<mobs::Tengu::FireAbility>();
	fireRestored->restoreFromBundle(fireBundle);
	checkEq(fireRestored->direction, 6, "a nested ability round-trips");
	check(fireRestored->curCells.has_value() &&
	          (*fireRestored->curCells)[0] == 9,
	      "the nested curCells round-trip");
}

// ---------------------------------------------------------------------------
// 13. die(): the score credit and the level bookkeeping
// ---------------------------------------------------------------------------

// Mob::lootChance() refuses whenever a hero exists; this probe's zero chance
// keeps Mob::die's loot roll representable (the LootStub convention).
class TenguLootless : public mobs::Tengu {
public:
	float lootChance() override { return 0.0f; }
};

void testDie() {
	const auto level = openLevel();
	const auto t = spd::makeRef<TenguLootless>();
	t->pos = 40;
	t->HT = 200;
	t->HP = 1;
	level->mobs.add(t);
	actors::Actor::add(t);
	game::Statistics::bossScores[1] = 0;

	// Mob::die's loot roll requires Dungeon.hero (it NPEs otherwise), and a
	// dead hero skips the live-hero refusal tails. A non-NONE subclass keeps
	// Tengu's TengusMask drop (which needs Level::drop) out of the way.
	const auto h = spd::makeRef<hero_ns::Hero>();
	h->pos = 40;
	h->HP = 0;
	h->lvl = 1;
	h->subClass = hero_ns::HeroSubClass::ASSASSIN;
	game::Dungeon::hero = h;
	game::Dungeon::setHeroCharProvider(&realHeroProvider);

	t->die();
	checkEq(game::Statistics::bossScores[1], 2000,
	        "defeating Tengu adds 2000 boss score");
	checkEq(t->HP, 0, "a dead Tengu has 0 HP");
	check(!level->mobs.contains(t), "a dead Tengu leaves level.mobs");
}

}  // namespace

int main() {
	testDefaults();
	testCombatStats();
	testCanAttack();
	testAddGating();
	testDamageBracketJump();
	testPhaseTransitions();
	testLockedFloorCredit();
	testAbilityCooldown();
	testUseAbility();
	testBombAbility();
	testFireAbility();
	testShockerAbility();
	testBundleRoundTrip();
	testRegistry();
	testDie();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
