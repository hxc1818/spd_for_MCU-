// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.
// CausticSlime.
//
// WHAT THIS PINS (CausticSlime.java v4.0.3, 63 lines)
//  1. The instance initializer (:35-39): the Slime stats it inherits untouched
//     (HP/HT 20, defenseSkill 5, EXP 4, maxLvl 9, lootChance 0.2), the
//     CausticSlimeSprite dotted name, ENEMY alignment, ACIDIC in properties()
//     (and not on a plain Slime) and the dotted class name.
//  2. attackProc() (:41-49) under one seed: exactly one Int(2) draw, then
//     super; on a 0 roll Buff.affect(enemy, Ooze).set(Ooze.DURATION) leaves
//     the Ooze at Ooze.DURATION (20f), on a 1 roll nothing is applied, and an
//     existing Ooze is reset to the full duration, not extended.
//  3. rollToDropLoot()'s loot guard (:53): a hero above maxLvl + 2 returns
//     without a single RNG draw. (Past the guard the GooBlob drop is a loud
//     refusal; a fatal-path test would need a subprocess, see
//     test_mob_fatal.cpp.)
//  4. The dotted class name is registered, so Bundle can rebuild a
//     CausticSlime, and through the save layer a field round-trips.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "MobFixture.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CausticSlime.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Slime.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CausticSlime";
const char* const kOozeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
const char* const kCausticSlimeSprite =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.CausticSlimeSprite";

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

// ---------------------------------------------------------------------------
// 1. Constructor defaults (the Java instance initializer)
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();
	const auto slime = spd::makeRef<mobs::CausticSlime>();

	// Inherited from Slime, untouched by CausticSlime's initializer.
	checkEq(slime->HP, 20, "CausticSlime HP");
	checkEq(slime->HT, 20, "CausticSlime HT");
	checkEq(slime->defenseSkill_, 5, "CausticSlime defenseSkill field");
	checkEq(slime->EXP, 4, "CausticSlime EXP");
	checkEq(slime->maxLvl, 9, "CausticSlime maxLvl");
	check(slime->loot == nullptr, "CausticSlime loot stays null");
	checkBits(slime->lootChance_, bits(0.2f), "CausticSlime lootChance field");
	int& slimeWep = game::Dungeon::LimitedDrops::SLIME_WEP.count;
	const int savedSlimeWep = slimeWep;
	slimeWep = 0;
	checkBits(slime->lootChance(), bits(0.2f),
	          "CausticSlime lootChance() is Slime's 1/5 without a hero");
	slimeWep = savedSlimeWep;

	// Java: properties.add(Property.ACIDIC);
	check(slime->properties().contains(actors::Char::Property::ACIDIC),
	      "CausticSlime properties contain ACIDIC");
	const auto plain = spd::makeRef<mobs::Slime>();
	check(!plain->properties().contains(actors::Char::Property::ACIDIC),
	      "a plain Slime is not ACIDIC (the initializer adds it)");

	check(slime->spriteClass != nullptr &&
	          std::strcmp(slime->spriteClass, kCausticSlimeSprite) == 0,
	      "CausticSlime spriteClass");
	check(slime->alignment == actors::Char::Alignment::ENEMY,
	      "CausticSlime alignment ENEMY (Mob's constructor)");
	check(std::strcmp(slime->javaClassName(), kName) == 0,
	      "CausticSlime javaClassName");
}

// ---------------------------------------------------------------------------
// 2. attackProc: one Int(2) draw, Ooze at Ooze.DURATION on 0
// ---------------------------------------------------------------------------

void checkAttackProcCase(int64_t seed, bool wantOoze) {
	resetWorld();
	const auto slime = spd::makeRef<mobs::CausticSlime>();
	const auto enemy = spd::makeRef<testmobs::TestEnemy>();

	// Force Ooze's TU into this link: its static registration lives there and
	// Buff::affect<Ooze> resolves it through the registry at runtime.
	const auto oozeProbe = spd::makeRef<buffs::Ooze>();
	(void)oozeProbe;

	// Replay Java's draws: Int(2), then super.attackProc (no RNG without a
	// champion buff); set(DURATION) takes a constant, no draw.
	watabou::Random::pushGenerator(seed);
	const int32_t roll = watabou::Random::Int(2);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = slime->attackProc(enemy.get(), 5);
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	checkEq(got, 5, "attackProc returns the incoming damage");
	checkEq(nextGot, nextExpected,
	        "attackProc consumes exactly one Int(2) draw");
	check((roll == 0) == wantOoze, "seed hits the wanted Int(2) branch");

	const spd::Ref<buffs::Buff> applied = enemy->buff(kOozeName);
	check((applied != nullptr) == (roll == 0),
	      "Ooze applied exactly when Int(2) == 0");
	if (roll == 0 && applied != nullptr) {
		check(applied->isInstanceOf(kOozeName), "applied buff is an Ooze");
		check(applied->isInstanceOf(kBuffName), "an Ooze is a Buff");
		const auto ooze = std::static_pointer_cast<buffs::Ooze>(applied);
		// iconFadePercent = (DURATION - left)/DURATION is exactly 0 iff
		// left == DURATION; iconTextDisplay prints (int)left.
		checkBits(ooze->iconFadePercent(), bits(0.0f),
		          "Ooze left is Ooze.DURATION");
		check(ooze->iconTextDisplay() == spd::String("20"),
		      "Ooze displays 20 turns");
	}
}

void testAttackProc() {
	checkBits(buffs::Ooze::DURATION, bits(20.0f), "Ooze.DURATION is 20f");

	// Pick the first seed in a range for each Int(2) outcome, so the replay
	// does not depend on one hard-coded seed's luck.
	const int64_t baseSeed = 0xca0511c;
	int64_t oozeSeed = -1;
	int64_t noOozeSeed = -1;
	for (int64_t seed = baseSeed; seed < baseSeed + 64; seed++) {
		resetWorld();
		watabou::Random::pushGenerator(seed);
		const int32_t roll = watabou::Random::Int(2);
		watabou::Random::popGenerator();
		if (roll == 0 && oozeSeed < 0) oozeSeed = seed;
		if (roll != 0 && noOozeSeed < 0) noOozeSeed = seed;
	}
	check(oozeSeed >= 0, "found a seed with Int(2) == 0");
	check(noOozeSeed >= 0, "found a seed with Int(2) != 0");
	if (oozeSeed >= 0) checkAttackProcCase(oozeSeed, true);
	if (noOozeSeed >= 0) checkAttackProcCase(noOozeSeed, false);
}

// The affect(...) reuse path: set(DURATION) assigns, so an existing Ooze is
// reset to the full duration, not extended.
void testAttackProcResetsOoze() {
	int64_t seed = -1;
	for (int64_t s = 0xca0510c; s < 0xca0510c + 64; s++) {
		watabou::Random::pushGenerator(s);
		const int32_t roll = watabou::Random::Int(2);
		watabou::Random::popGenerator();
		if (roll == 0) {
			seed = s;
			break;
		}
	}
	check(seed >= 0, "found a seed with Int(2) == 0 for the Ooze reset");
	if (seed < 0) return;

	resetWorld();
	const auto slime = spd::makeRef<mobs::CausticSlime>();
	const auto enemy = spd::makeRef<testmobs::TestEnemy>();
	const auto ooze = buffs::Buff::affect<buffs::Ooze>(
		enemy->shared_from_this(), kOozeName);
	ooze->set(3.0f);
	checkBits(ooze->iconFadePercent(), bits((20.0f - 3.0f) / 20.0f),
	          "pre-set Ooze is at 3 turns");

	watabou::Random::pushGenerator(seed);
	slime->attackProc(enemy.get(), 5);
	watabou::Random::popGenerator();

	const spd::Ref<buffs::Buff> applied = enemy->buff(kOozeName);
	check(applied.get() == ooze.get(), "affect reuses the existing Ooze");
	checkBits(ooze->iconFadePercent(), bits(0.0f),
	          "set(Ooze.DURATION) resets the existing Ooze");
}

// ---------------------------------------------------------------------------
// 3. rollToDropLoot: the hero-level guard returns before anything else
// ---------------------------------------------------------------------------

void testLootGuard() {
	resetWorld();
	const auto slime = spd::makeRef<mobs::CausticSlime>();

	// The override really is CausticSlime's: a pointer-to-member of the
	// inherited Mob::rollToDropLoot would not convert to this type (C++
	// converts derived-to-base, never base-to-derived), so this line only
	// compiles when CausticSlime declares the override.
	void (mobs::CausticSlime::*overridePtr)() =
	        &mobs::CausticSlime::rollToDropLoot;
	check(overridePtr != nullptr, "rollToDropLoot is CausticSlime's override");

	game::Dungeon::hero = spd::makeRef<hero::Hero>();
	// Java: if (Dungeon.hero.lvl > maxLvl + 2) return;
	game::Dungeon::hero->lvl = slime->maxLvl + 3;

	const int64_t seed = 0xca05151;
	watabou::Random::pushGenerator(seed);
	slime->rollToDropLoot();
	const int32_t after = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t control = watabou::Random::NormalIntRange(0, 1000);
	watabou::Random::popGenerator();

	checkEq(after, control,
	        "rollToDropLoot above maxLvl + 2 consumes no RNG draw");
	game::Dungeon::hero = nullptr;
}

// ---------------------------------------------------------------------------
// 4. Registry round-trip
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force the CausticSlime TU into this link: its static registration lives
	// there, and nothing else references a CausticSlime symbol at link time.
	// A static library drops unreferenced TUs.
	const auto probe = spd::makeRef<mobs::CausticSlime>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kName);
	check(raw != nullptr, "CausticSlime is registered");
	if (raw == nullptr) return;

	auto* const asMob = static_cast<mobs::Mob*>(raw);
	check(std::strcmp(asMob->javaClassName(), kName) == 0,
	      "registry built the CausticSlime");
	auto* const slime = static_cast<mobs::CausticSlime*>(asMob);
	slime->maxLvl = 42;

	// putBundlable writes __className; get() resolves it through the table.
	spd::Bundle parent;
	parent.putBundlable("mob", slime);
	spd::Bundlable* const raw2 = parent.get("mob");
	check(raw2 != nullptr, "CausticSlime registry name resolves");
	if (raw2 == nullptr) return;

	spd::Bundle inner = parent.getBundle("mob");
	raw2->restoreFromBundle(inner);
	auto* const restored = static_cast<mobs::Mob*>(raw2);
	checkEq(restored->maxLvl, 42, "CausticSlime bundle maxLvl round-trips");
	checkEq(restored->HT, 20, "restored CausticSlime HT");
	check(std::strcmp(restored->javaClassName(), kName) == 0,
	      "restored CausticSlime javaClassName");
}

}  // namespace

int main() {
	testDefaults();
	testAttackProc();
	testAttackProcResetsOoze();
	testLootGuard();
	testRegistryRoundTrip();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
