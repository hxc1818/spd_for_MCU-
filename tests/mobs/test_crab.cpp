// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab.
//
// WHAT THIS PINS (Crab.java v4.0.3, 59 lines)
//  1. The instance initializer: HP = HT = 15, defenseSkill 5, baseSpeed 2,
//     EXP 4, maxLvl 9, MysteryMeat loot at 0.167, CrabSprite, alignment ENEMY.
//  2. speed(): Char::speed() multiplies baseSpeed, so Crab is 2x a plain Mob
//     under the same (empty) world state.
//  3. damageRoll(): NormalIntRange(1, 7) -- in range, and fully deterministic
//     under a seeded generator (two identical seeds, identical sequences).
//  4. attackSkill(): the constant 12.
//  5. drRoll(): super.drRoll() FIRST, then NormalIntRange(0, 4) -- replayed in
//     that explicit order, and shown to differ from the reversed order.
//  6. Registry: SPD_REGISTER_CLASS makes the dotted Java name restorable, and
//     the save layer round-trips a Crab through putBundlable/get.
//
// No gtest: plain checks and a nonzero exit, like tests/mobs/test_mob.cpp.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "MobFixture.h"
#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Crab.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::MobTestMob;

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

const char* const kCrabName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Crab";

// ---------------------------------------------------------------------------
// 1. Constructor defaults (the Java instance initializer)
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto crab = spd::makeRef<mobs::Crab>();

	checkEq(crab->HP, 15, "Crab HP = 15");
	checkEq(crab->HT, 15, "Crab HT = 15");
	checkEq(crab->defenseSkill_, 5, "Crab defenseSkill = 5");
	checkBits(crab->baseSpeed, bits(2.0f), "Crab baseSpeed = 2f");
	checkEq(crab->EXP, 4, "Crab EXP = 4");
	checkEq(crab->maxLvl, 9, "Crab maxLvl = 9");
	checkBits(crab->lootChance_, bits(0.167f), "Crab lootChance = 0.167f");
	check(crab->loot != nullptr &&
	          std::strcmp(crab->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "food.MysteryMeat") == 0,
	      "Crab loot is MysteryMeat");
	check(crab->spriteClass != nullptr &&
	          std::strcmp(crab->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "CrabSprite") == 0,
	      "Crab spriteClass is CrabSprite");
	check(crab->alignment == actors::Char::Alignment::ENEMY,
	      "Crab alignment = ENEMY");
}

// ---------------------------------------------------------------------------
// 2. Speed
// ---------------------------------------------------------------------------

void testSpeed() {
	resetWorld();
	const auto crab = spd::makeRef<mobs::Crab>();
	const auto plain = spd::makeRef<MobTestMob>();

	// Same world state (no buffs, no hero), so the only difference is
	// baseSpeed: Char::speed() starts at baseSpeed.
	checkBits(plain->speed(), bits(1.0f), "plain Mob speed = 1");
	checkBits(crab->speed(), bits(2.0f), "Crab speed = 2");
	checkBits(crab->speed(), bits(plain->speed() * crab->baseSpeed),
	          "Crab speed = plain speed * baseSpeed");
}

// ---------------------------------------------------------------------------
// 3. damageRoll
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto crab = spd::makeRef<mobs::Crab>();

	watabou::Random::pushGenerator(123456789);
	bool inRange = true;
	for (int i = 0; i < 2000; i++) {
		const int32_t v = crab->damageRoll();
		if (v < 1 || v > 7) inRange = false;
	}
	watabou::Random::popGenerator();
	check(inRange, "damageRoll stays in [1,7] over 2000 draws");

	const long long seed = 987654321;
	std::vector<int32_t> first;
	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < 100; i++) first.push_back(crab->damageRoll());
	watabou::Random::popGenerator();
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < 100; i++) second.push_back(crab->damageRoll());
	watabou::Random::popGenerator();
	check(first == second, "same seed -> identical damageRoll sequence");
}

// ---------------------------------------------------------------------------
// 4. attackSkill
// ---------------------------------------------------------------------------

void testAttackSkill() {
	resetWorld();
	const auto crab = spd::makeRef<mobs::Crab>();
	checkEq(crab->attackSkill(nullptr), 12, "Crab attackSkill(nullptr) = 12");
}

// ---------------------------------------------------------------------------
// 5. drRoll draw order
// ---------------------------------------------------------------------------

void testDrRollOrder() {
	resetWorld();
	const auto crab = spd::makeRef<mobs::Crab>();
	const auto plain = spd::makeRef<MobTestMob>();

	int orderPinned = 0;
	for (long long seed = 0; seed < 8; seed++) {
		// Replay the Java expression left to right: super.drRoll() consumes
		// its two draws first, then NormalIntRange(0, 4) consumes two more.
		watabou::Random::pushGenerator(seed);
		const int32_t base = plain->drRoll();  // Char::drRoll()
		const int32_t extra = watabou::Random::NormalIntRange(0, 4);
		watabou::Random::popGenerator();
		const int32_t expected = base + extra;

		watabou::Random::pushGenerator(seed);
		const int32_t got = crab->drRoll();
		watabou::Random::popGenerator();
		checkEq(got, expected,
		        "drRoll = base drRoll first, then NormalIntRange(0,4)");

		// The reversed order must NOT produce the same sum (for at least one
		// seed), otherwise the check above would pass either way.
		watabou::Random::pushGenerator(seed);
		const int32_t extraFirst = watabou::Random::NormalIntRange(0, 4);
		const int32_t baseSecond = plain->drRoll();
		watabou::Random::popGenerator();
		if (extraFirst + baseSecond != expected) ++orderPinned;
	}
	check(orderPinned > 0, "drRoll order is distinguishable from reversed");
}

// ---------------------------------------------------------------------------
// 6. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistry() {
	resetWorld();

	// Force the Crab TU into this link: its static registration lives there.
	const auto probe = spd::makeRef<mobs::Crab>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kCrabName);
	check(raw != nullptr, "Crab is registered");
	auto* const crab = static_cast<mobs::Crab*>(static_cast<mobs::Mob*>(raw));
	check(std::strcmp(crab->javaClassName(), kCrabName) == 0,
	      "registry built the Crab");

	// Through the save layer: putBundlable writes __className, get() resolves
	// it back through the generated table.
	spd::Bundle parent;
	parent.putBundlable("mob", crab);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "Crab registry name resolves");
	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->HT, 15, "restored Crab HT");
	checkEq(restored->defenseSkill_, 5, "restored Crab defenseSkill");
	checkBits(restored->baseSpeed, bits(2.0f), "restored Crab baseSpeed");
}

}  // namespace

int main() {
	testDefaults();
	testSpeed();
	testDamageRoll();
	testAttackSkill();
	testDrRollOrder();
	testRegistry();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
