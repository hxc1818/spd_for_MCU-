// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Guard.
//
// WHAT THIS PINS (Guard.java v4.0.3, 192 lines)
//  1. The instance initializer (:48-63): HP = HT = 40, defenseSkill 10, EXP 7,
//     maxLvl 14, lootCategory ARMOR, lootChance 0.2f, GuardSprite, ENEMY
//     alignment, the UNDEAD property, chainsUsed false and the dotted name.
//  2. damageRoll(): exactly one NormalIntRange(4, 12) draw per call, in range,
//     deterministic under one seed.
//  3. attackSkill(nullptr) == 12.
//  4. drRoll(): Char::drRoll()'s draw FIRST, then NormalIntRange(0, 7), replayed
//     explicitly against the RNG stream.
//  5. lootChance(): 0.2f scaled by (1/3f)^GUARD_ARM.count; the count is
//     restored afterwards.
//  6. The chainsused save key round-trips true and false, and the registry can
//     rebuild a Guard from its dotted name.
//  7. HUNTING is Guard's own Hunting state: with chainsUsed = true (set
//     directly) its act() falls through to Mob::Hunting::act(), and an
//     adjacent enemy drives the attack path -- the actCalls marker proves the
//     Guard override ran, enemySeen/target prove the base ran. The
//     complementary proof (chainsUsed false, chain conditions satisfied)
//     refuses at Ballistica and therefore runs in a re-exec'd child, never
//     in-process.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Guard.h"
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
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestEnemy;
using testmobs::TestLevel;

const char* const kGuardName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Guard";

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

void checkBits(float got, int32_t wantBits, const char* what) {
	++g_checks;
	if (bits(got) != wantBits) {
		std::fprintf(stderr, "FAIL: %s (got %#010x, want %#010x)\n", what,
		             static_cast<unsigned>(bits(got)),
		             static_cast<unsigned>(wantBits));
		++g_failures;
	}
}

// Every test starts from a blank world: no actors, no level, no hero seam, no
// held allies, no limited drops, the default RNG stack.
void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
	mobs::Mob::clearHeldAllies();
	game::Dungeon::LimitedDrops::reset();
	watabou::Random::resetGenerators();
}

// A fully open 9x9 floor, installed as Dungeon.level.
spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto guard = spd::makeRef<mobs::Guard>();

	checkEq(guard->HP, 40, "Guard HP");
	checkEq(guard->HT, 40, "Guard HT");
	checkEq(guard->defenseSkill_, 10, "Guard defenseSkill field");
	checkEq(guard->EXP, 7, "Guard EXP");
	checkEq(guard->maxLvl, 14, "Guard maxLvl");
	check(guard->lootCategory.has_value() &&
	          *guard->lootCategory ==
	              game::items::Generator::Category::ARMOR,
	      "Guard lootCategory is ARMOR");
	check(guard->loot == nullptr, "Guard loot Class slot stays null");
	checkBits(guard->lootChance_, bits(0.2f), "Guard lootChance 0.2f");
	check(!guard->chainsUsed, "Guard chainsUsed starts false");
	check(guard->properties().contains(actors::Char::Property::UNDEAD),
	      "Guard has the UNDEAD property");
	check(guard->spriteClass != nullptr &&
	          std::strcmp(guard->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "GuardSprite") == 0,
	      "Guard spriteClass is GuardSprite");
	check(guard->alignment == actors::Char::Alignment::ENEMY,
	      "Guard alignment ENEMY (Mob's constructor)");
	check(std::strcmp(guard->javaClassName(), kGuardName) == 0,
	      "Guard javaClassName");

	// HUNTING was replaced by Guard's own state in the constructor. The state
	// identity is proven behaviourally below (the chain refusal needs
	// Guard::Hunting::act, the base one would not refuse).
	check(guard->HUNTING != nullptr, "Guard has a HUNTING state");
}

// ---------------------------------------------------------------------------
// 2. damageRoll
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto guard = spd::makeRef<mobs::Guard>();
	const int64_t seed = 0x6a4d1234;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(guard->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(guard->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 4 && v <= 12;
	check(inRange, "damageRoll stays in [4,12] over 200 draws");
	check(first == second, "damageRoll is deterministic under one seed");

	// Exactly one NormalIntRange(4,12) draw per call.
	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(4, 12));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(4,12)");
}

// ---------------------------------------------------------------------------
// 3. attackSkill
// ---------------------------------------------------------------------------

void testAttackSkill() {
	resetWorld();
	const auto guard = spd::makeRef<mobs::Guard>();
	checkEq(guard->attackSkill(nullptr), 12, "Guard attackSkill(null) = 12");
}

// ---------------------------------------------------------------------------
// 4. drRoll draw order
// ---------------------------------------------------------------------------

void testDrRoll() {
	resetWorld();
	const auto guard = spd::makeRef<mobs::Guard>();
	const int64_t seed = 0x6a4dd4;
	constexpr int kDraws = 100;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(guard->drRoll());
	watabou::Random::popGenerator();

	// Java: super.drRoll() (Char's NormalIntRange(0,0) draw) THEN
	// NormalIntRange(0,7). Replay in that exact order.
	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		const int32_t base = watabou::Random::NormalIntRange(0, 0);
		const int32_t extra = watabou::Random::NormalIntRange(0, 7);
		expected.push_back(base + extra);
	}
	watabou::Random::popGenerator();

	check(first == expected, "drRoll draws Char::drRoll then NormalIntRange(0,7)");

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 0 && v <= 7;
	check(inRange, "drRoll stays in [0,7]");
}

// ---------------------------------------------------------------------------
// 5. lootChance scaling
// ---------------------------------------------------------------------------

void testLootChance() {
	resetWorld();
	const auto guard = spd::makeRef<mobs::Guard>();
	const int saved = game::Dungeon::LimitedDrops::GUARD_ARM.count;

	const double third = static_cast<double>(1.0f / 3.0f);
	for (int count = 0; count <= 3; count++) {
		game::Dungeon::LimitedDrops::GUARD_ARM.count = count;
		const float factor =
			static_cast<float>(std::pow(third, static_cast<double>(count)));
		checkBits(guard->lootChance(), bits(0.2f * factor),
		          "lootChance = 0.2f * (1/3f)^GUARD_ARM.count");
	}

	game::Dungeon::LimitedDrops::GUARD_ARM.count = saved;
}

// ---------------------------------------------------------------------------
// 6. chainsused save round-trip
// ---------------------------------------------------------------------------

void testChainsUsedSave() {
	// true round-trips.
	{
		resetWorld();
		const auto guard = spd::makeRef<mobs::Guard>();
		guard->chainsUsed = true;

		spd::Bundle bundle;
		guard->storeInBundle(bundle);
		check(bundle.contains("chainsused"), "Guard writes chainsused");
		check(bundle.getBoolean("chainsused"), "chainsused is true");

		const auto restored = spd::makeRef<mobs::Guard>();
		check(!restored->chainsUsed, "fresh Guard starts chainsUsed false");
		restored->restoreFromBundle(bundle);
		check(restored->chainsUsed, "chainsused true round-trips");
	}

	// false round-trips (the key is always written, unlike Rat's rat_ally).
	{
		resetWorld();
		const auto guard = spd::makeRef<mobs::Guard>();
		guard->chainsUsed = false;

		spd::Bundle bundle;
		guard->storeInBundle(bundle);
		check(bundle.contains("chainsused"), "Guard writes chainsused false");
		check(!bundle.getBoolean("chainsused"), "chainsused is false");

		const auto restored = spd::makeRef<mobs::Guard>();
		restored->chainsUsed = true;
		restored->restoreFromBundle(bundle);
		check(!restored->chainsUsed, "chainsused false round-trips");
	}
}

// ---------------------------------------------------------------------------
// 7. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the Guard TU into this link: its static registration lives there.
	const auto probe = spd::makeRef<mobs::Guard>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kGuardName);
	check(raw != nullptr, "Guard is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kGuardName) == 0,
	      "registry built the Guard");
	auto* const guard = static_cast<mobs::Guard*>(asMob);
	guard->maxLvl = 42;
	guard->chainsUsed = true;

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", guard);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Guard registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Guard*>(raw2);
	checkEq(restored->maxLvl, 42, "Guard bundle field round-trips");
	checkEq(restored->HT, 40, "Guard bundle HT");
	check(restored->chainsUsed, "Guard bundle chainsused");
}

// ---------------------------------------------------------------------------
// 8. Hunting delegation (chainsUsed = true skips the chain branch)
// ---------------------------------------------------------------------------

void testHuntingDelegation() {
	resetWorld();
	const auto level = openLevel();

	const auto guard = spd::makeRef<mobs::Guard>();
	guard->pos = 40;  // centre of the 9x9 floor
	guard->HP = 40;
	guard->HT = 40;
	guard->state = guard->HUNTING;
	guard->chainsUsed = true;  // set directly: the chain branch is skipped
	// Mob::Hunting::act's getCloser path needs a full-size FOV array.
	guard->fieldOfView.assign(static_cast<size_t>(level->length()), 1);

	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 42;  // distance 2: in the chain window, not adjacent
	guard->enemy = enemy.get();

	// Guard::Hunting::act, not Mob::Hunting::act. With chainsUsed true the
	// chain condition short-circuits, so the call returns normally and the
	// base state runs.
	mobs::Guard::Hunting::actCalls = 0;
	const bool result =
		static_cast<mobs::Guard::Hunting*>(guard->HUNTING.get())
			->act(true, false);

	check(result, "Hunting::act returns the base result");
	checkEq(mobs::Guard::Hunting::actCalls, 1,
	        "HUNTING is Guard::Hunting (marker incremented once)");
	check(guard->enemySeen, "Hunting::act set enemySeen");
	checkEq(guard->target, 42, "base Hunting::act set the target");
	checkEq(guard->pos, 41, "base Hunting::act stepped toward the enemy");
}

// ---------------------------------------------------------------------------
// 9. Chain refusal -- fatal path, re-exec'd child only
// ---------------------------------------------------------------------------

// Why a subprocess: spd::throwJavaException() logs and aborts, there is no
// catching it. The parent re-executes this binary with "chain" as argv[1] and
// only accepts "the child died" as a pass. Never call caseChain() in-process.
void caseChain() {
	resetWorld();
	openLevel();

	const auto guard = spd::makeRef<mobs::Guard>();
	guard->pos = 40;
	guard->state = guard->HUNTING;
	guard->chainsUsed = false;

	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 42;
	guard->enemy = enemy.get();

	// Conditions all satisfied: enemy in FOV, not charmed, not attackable,
	// distance < 5, chains unused -> Guard::chain() refuses at Ballistica.
	static_cast<mobs::Guard::Hunting*>(guard->HUNTING.get())->act(true, false);
}

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
	if (std::string(name) == "chain") {
		std::fprintf(stderr, "fatal-case chain: entering\n");
		caseChain();
		std::fprintf(stderr, "fatal-case chain: SURVIVED, expected abort\n");
		return kSurvived;
	}
	std::fprintf(stderr, "fatal-case: no such case '%s'\n", name);
	return kBadCase;
}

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

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testDefaults();
	testDamageRoll();
	testAttackSkill();
	testDrRoll();
	testLootChance();
	testChainsUsedSave();
	testRegistryRoundTrip();
	testHuntingDelegation();

	// The chain refusal in a child process.
	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		++g_failures;
	} else {
		const std::string cmd = "\"" + exe + "\" chain";
		const int rc = std::system(cmd.c_str());
		const bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-20s -> child exit %d (%s)\n", "chain", rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		check(died, "chain refuses at Ballistica");
	}

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
