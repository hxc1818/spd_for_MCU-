// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100.
//
// WHAT THIS PINS (DM100.java v4.0.3, 130 lines)
//  1. The instance initializer (:44-58): HP = HT = 20, defenseSkill 8, EXP 6,
//     maxLvl 13, lootCategory SCROLL, lootChance 0.25f, DM100Sprite, ENEMY
//     alignment, ELECTRIC + INORGANIC properties and the dotted class name.
//  2. damageRoll(): exactly one NormalIntRange(2,8) draw per call, in range,
//     deterministic under one seed (:60-63).
//  3. attackSkill(nullptr) == 11 (:65-68).
//  4. drRoll(): Char::drRoll() FIRST, then NormalIntRange(0,4), with the
//     following draw pinned so nothing else is consumed (:70-73).
//  5. canAttack(): the melee answer only. An adjacent enemy is attackable; a
//     non-adjacent one is not (no melee reach, no ChampionEnemy buff).
//     LIMITATION: Java's second disjunct -- a MAGIC_BOLT whose collisionPos is
//     the enemy (:78) -- needs the Ballistica trajectory, which is NOT ported
//     (Ballistica.h has only the collision constants). A non-adjacent enemy
//     the bolt would reach therefore also returns false here; that is pinned,
//     not hidden.
//  6. doAttack() on an adjacent enemy delegates to Mob::doAttack: the enemy
//     takes melee damage, stays alive, and the mob spends attackDelay()
//     (:87-90).
//  7. doAttack() on a non-adjacent enemy REFUSES (fatal): the missing
//     trajectory cannot decide between melee and zap (:87-128). Covered by
//     re-exec, never in process, exactly like tests/mobs/test_mob_fatal.cpp.
//  8. The dotted class name is registered, so Bundle can rebuild a DM100
//     through spd::newInstance.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM100.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/watabou/utils/Random.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace items = game::items;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;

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

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	watabou::Random::resetGenerators();
}

// The open 8x8 level, installed as Dungeon.level (same helper shape as
// tests/mobs/test_rat.cpp and test_mob_fatal.cpp).
spd::Ref<testmobs::TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<testmobs::TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;
	return level;
}

const char* const kDm100Name =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM100";

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM100>();

	checkEq(dm->HP, 20, "DM100 HP");
	checkEq(dm->HT, 20, "DM100 HT");
	checkEq(dm->defenseSkill_, 8, "DM100 defenseSkill field");
	checkEq(dm->EXP, 6, "DM100 EXP");
	checkEq(dm->maxLvl, 13, "DM100 maxLvl");
	check(dm->loot == nullptr, "DM100 loot stays null");
	check(dm->lootCategory.has_value() &&
	          *dm->lootCategory == items::Generator::Category::SCROLL,
	      "DM100 lootCategory is SCROLL");
	check(dm->lootChance_ == 0.25f, "DM100 lootChance is 0.25f");
	check(dm->spriteClass != nullptr &&
	          std::strcmp(dm->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "DM100Sprite") == 0,
	      "DM100 spriteClass is DM100Sprite");
	check(dm->alignment == actors::Char::Alignment::ENEMY,
	      "DM100 alignment ENEMY (Mob's constructor)");
	check(actors::Char::hasProp(dm.get(), actors::Char::Property::ELECTRIC),
	      "DM100 has the ELECTRIC property");
	check(actors::Char::hasProp(dm.get(), actors::Char::Property::INORGANIC),
	      "DM100 has the INORGANIC property");
	check(std::strcmp(dm->javaClassName(), kDm100Name) == 0,
	      "DM100 javaClassName");
}

// ---------------------------------------------------------------------------
// 2. damageRoll: exactly NormalIntRange(2,8)
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM100>();
	const int64_t seed = 0x5eedd100;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(dm->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(dm->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 2 && v <= 8;
	check(inRange, "damageRoll stays in [2,8] over 200 draws");
	check(first == second, "damageRoll is deterministic under one seed");

	// Exactly one NormalIntRange(2,8) draw per call: the whole sequence
	// matches an explicit replay.
	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(2, 8));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(2,8)");
}

// ---------------------------------------------------------------------------
// 3-4. attackSkill and drRoll draw order
// ---------------------------------------------------------------------------

void testAttackSkillAndDrRoll() {
	resetWorld();
	const auto dm = spd::makeRef<mobs::DM100>();

	checkEq(dm->attackSkill(nullptr), 11, "DM100 attackSkill(null)");

	const int64_t seed = 0x0d100d10;
	// Java evaluates `super.drRoll() + Random.NormalIntRange(0, 4)` left to
	// right. Char::drRoll() itself always consumes two draws (Barkskin's empty
	// range), so the qualified replay is the only faithful order.
	watabou::Random::pushGenerator(seed);
	const int32_t base = dm->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 4);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = dm->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,4)");
	checkEq(nextGot, nextExpected,
	        "drRoll consumes exactly the base and extra draws");
	check(got >= base, "drRoll is at least the Char base roll");
}

// ---------------------------------------------------------------------------
// 5. canAttack: the melee answer (the bolt-reach disjunct is unported)
// ---------------------------------------------------------------------------

void testCanAttack() {
	openLevel();
	const auto dm = spd::makeRef<mobs::DM100>();
	dm->pos = 27;
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 28;

	check(dm->canAttack(enemy.get()), "adjacent enemy is attackable");
	check(dm->canAttack(enemy.get()) == dm->Mob::canAttack(enemy.get()),
	      "adjacent canAttack agrees with Mob::canAttack");

	// Non-adjacent: no melee reach and no ChampionEnemy extra reach, so
	// Mob::canAttack is false. The MAGIC_BOLT disjunct is unported (see the
	// file header), so DM100 returns the melee answer.
	enemy->pos = 0;
	check(!dm->Mob::canAttack(enemy.get()),
	      "Mob::canAttack is false for a plain non-adjacent enemy");
	check(!dm->canAttack(enemy.get()),
	      "non-adjacent canAttack returns the melee answer (Ballistica "
	      "bolt-reach is not represented)");
}

// ---------------------------------------------------------------------------
// 6. doAttack on an adjacent enemy: Mob::doAttack's melee path
// ---------------------------------------------------------------------------

void testDoAttackAdjacent() {
	openLevel();
	const auto dm = spd::makeRef<mobs::DM100>();
	dm->pos = 27;
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 28;
	// High enough that the 2..8 melee hit cannot kill it: a death would walk
	// into the unported Dungeon.fail/GLog tail.
	enemy->HP = 100;
	enemy->HT = 100;

	watabou::Random::pushGenerator(0x5eeda77a);
	const bool returned = dm->doAttack(enemy.get());
	watabou::Random::popGenerator();

	check(returned, "adjacent doAttack returns Mob::doAttack's true");
	check(enemy->isAlive(), "adjacent enemy survives the melee hit");
	check(enemy->HP >= 92 && enemy->HP <= 98,
	      "adjacent enemy lost NormalIntRange(2,8) melee HP");
	check(dm->cooldown() == 1.0f,
	      "doAttack spends attackDelay() (1f with no Adrenaline)");
}

// ---------------------------------------------------------------------------
// 7. doAttack on a non-adjacent enemy: fatal refusal, covered by re-exec
// ---------------------------------------------------------------------------

void caseDoAttackNonAdjacent() {
	openLevel();
	const auto dm = spd::makeRef<mobs::DM100>();
	dm->pos = 0;
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 7;  // six cells away: not adjacent
	dm->doAttack(enemy.get());
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"do-attack-non-adjacent", caseDoAttackNonAdjacent},
};

// -- re-exec plumbing (same shape as tests/mobs/test_mob_fatal.cpp) ----------

std::string selfExePath() {
#if defined(_WIN32)
	char buf[MAX_PATH];
	DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
	if (n == 0 || n >= MAX_PATH) return std::string();
	return std::string(buf, n);
#else
	char buf[4096];
	ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
	if (n <= 0) return std::string();
	buf[n] = '\0';
	return std::string(buf, static_cast<size_t>(n));
#endif
}

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
	for (const Case& c : kCases) {
		if (std::string(c.name) == name) {
			std::fprintf(stderr, "fatal-case %s: entering\n", name);
			c.fn();
			std::fprintf(stderr, "fatal-case %s: SURVIVED, expected abort\n",
			             name);
			return kSurvived;
		}
	}
	std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
	return kBadCase;
}

int runParent(const std::string& exe) {
	int failures = 0;
	for (const Case& c : kCases) {
		const std::string cmd = "\"" + exe + "\" " + c.name;
		const int rc = std::system(cmd.c_str());
		const bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------
// 8. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the DM100 TU into this link: its static registration lives there,
	// and nothing else references a DM100 symbol at link time. A static
	// library drops unreferenced TUs.
	const auto probe = spd::makeRef<mobs::DM100>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kDm100Name);
	check(raw != nullptr, "DM100 is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kDm100Name) == 0,
	      "registry built the DM100");
	auto* const dm = static_cast<mobs::DM100*>(asMob);
	dm->maxLvl = 42;

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", dm);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "DM100 registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	checkEq(static_cast<mobs::Mob*>(raw2)->maxLvl, 42,
	        "DM100 bundle field round-trips");
	checkEq(static_cast<mobs::Mob*>(raw2)->HT, 20, "DM100 bundle HT");
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testDefaults();
	testDamageRoll();
	testAttackSkillAndDrRoll();
	testCanAttack();
	testDoAttackAdjacent();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	g_failures += runParent(exe);

	testRegistryRoundTrip();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
