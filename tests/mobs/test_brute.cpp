// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute
// and ...ArmoredBrute.
//
// WHAT THIS PINS (Brute.java v4.0.3, 170 lines; ArmoredBrute.java 101 lines)
//  1. Instance-initializer defaults: Brute HP/HT 40, defenseSkill 15, EXP 8,
//     maxLvl 16, loot Gold.class, lootChance 0.5f, BruteSprite; ArmoredBrute
//     ShieldedSprite, loot = Generator.Category.ARMOR (the Gold Class slot is
//     cleared), lootChance 1f; both ENEMY and hasRaged false.
//  2. damageRoll(): exactly one NormalIntRange(5,25) draw normally and one
//     NormalIntRange(15,40) draw while raged, deterministic under one seed.
//  3. attackSkill() == 20 and drRoll()'s Java draw order (Char::drRoll first,
//     then NormalIntRange(0,8); ArmoredBrute adds its flat 4 afterwards).
//  4. isAlive(): a 0-HP Brute enrages instead of dying -- BruteRage is attached
//     with shield HT/2+4 = 24, hasRaged is set, TICK is spent and the answer is
//     true; once the shield is gone the answer is false and no second rage is
//     triggered. ArmoredBrute attaches ArmoredRage with HT/2+1 = 21.
//  5. BruteRage::act(): detaches while the target has HP; at 0 HP it absorbs
//     Math.round(4*statModifier) = 4 per TICK; ArmoredRage absorbs 1 per
//     3*TICK. When the last point is absorbed the target dies.
//  6. The has_raged save key round-trips both values, and the registry can
//     rebuild Brute, ArmoredBrute, Brute$BruteRage and ArmoredBrute$ArmoredRage
//     (the rage's "shielding" key round-trips through Bundle).
//  7. AscensionChallenge::statModifier's representable early return: with a
//     hero carrying AscensionChallenge but the target carrying
//     AscensionBuffBlocker the factor is exactly 1f.
//  8. createLoot(): Brute drops a Gold with Java's depth-scaled quantity;
//     ArmoredBrute returns the PlateArmor/ScaleArmor after Armor::random()
//     rolled its level and optional glyph.
//
// FATAL PATHS (re-exec'd child only, never in-process):
//  * BruteRage::act() with a hero carrying AscensionChallenge and no
//    AscensionBuffBlocker reaches the unported modifiers map and refuses.
//
// ArmoredBrute::createLoot() is a positive case now: Armor::random() is
// ported, so it returns the PlateArmor/ScaleArmor with its rolled level and
// optional glyph.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
#include <cstddef>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/ArmoredBrute.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Brute.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/AntiEntropy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Bulk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Corrosion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Displacement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Metabolism.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Multiplicity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Overgrowth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Stench.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Affection.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/AntiMagic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Brimstone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Camouflage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Entanglement.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Flow.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Obfuscation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Potential.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Repulsion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Stone.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Swiftness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Thorns.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/glyphs/Viscosity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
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
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace items = game::items;
namespace watabou = spd::game::com::watabou::utils;
namespace armor_ns = items::armor;
namespace glyphs = armor_ns::glyphs;
namespace curses = armor_ns::curses;

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

// ---------------------------------------------------------------------------
// Family registry anchors
// ---------------------------------------------------------------------------
// Armor::Glyph::random*() instantiates a glyph or curse BY NAME through the
// registry, so the defining TUs are only reachable through spd::newInstance.
// The ClassAnchor<K>::value mechanism in Bundle.h does not survive clang: the
// generated kAnchor_* variables have internal linkage and clang discards them
// as unused, so nothing in that TU references the registration TUs. Each class
// below therefore gets one strong, never-invoked factory here (the
// test_wave58_equip.cpp / test_wave56_level_tails.cpp pattern), and main()
// reads the volatile array.
using RegistryAnchorFactory = void* (*)();

RegistryAnchorFactory volatile const kArmorGlyphAnchors[] = {
	// Glyphs: common (4), uncommon (6), rare (3).
	[]() -> void* { return new glyphs::Obfuscation(); },
	[]() -> void* { return new glyphs::Swiftness(); },
	[]() -> void* { return new glyphs::Viscosity(); },
	[]() -> void* { return new glyphs::Potential(); },
	[]() -> void* { return new glyphs::Brimstone(); },
	[]() -> void* { return new glyphs::Stone(); },
	[]() -> void* { return new glyphs::Entanglement(); },
	[]() -> void* { return new glyphs::Repulsion(); },
	[]() -> void* { return new glyphs::Camouflage(); },
	[]() -> void* { return new glyphs::Flow(); },
	[]() -> void* { return new glyphs::Affection(); },
	[]() -> void* { return new glyphs::AntiMagic(); },
	[]() -> void* { return new glyphs::Thorns(); },
	// Armor curses (8).
	[]() -> void* { return new curses::AntiEntropy(); },
	[]() -> void* { return new curses::Corrosion(); },
	[]() -> void* { return new curses::Displacement(); },
	[]() -> void* { return new curses::Metabolism(); },
	[]() -> void* { return new curses::Multiplicity(); },
	[]() -> void* { return new curses::Stench(); },
	[]() -> void* { return new curses::Overgrowth(); },
	[]() -> void* { return new curses::Bulk(); },
};

const char* const kBruteName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute";
const char* const kBruteRageName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Brute$BruteRage";
const char* const kArmoredBruteName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredBrute";
const char* const kArmoredRageName = "com.shatteredpixel.shatteredpixeldungeon."
                                    "actors.mobs.ArmoredBrute$ArmoredRage";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";
const char* const kAscensionBuffBlocker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge$AscensionBuffBlocker";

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

// A fully open 9x9 floor, installed as Dungeon.level.
spd::Ref<TestLevel> openLevel() {
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 9, 9);
	game::Dungeon::level = level;
	return level;
}

// Replays n draws of f from one seed, restoring the previous generator.
template <class F>
std::vector<int32_t> replay(int64_t seed, int n, F f) {
	std::vector<int32_t> out;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < n; i++) out.push_back(f());
	watabou::Random::popGenerator();
	return out;
}

// The rage buff currently on b, as BruteRage (ArmoredRage is a subclass, so
// this uses the assignable buffs() query, never the exact buff() one).
spd::Ref<mobs::Brute::BruteRage> rageOf(mobs::Brute& b) {
	for (const spd::Ref<buffs::Buff>& raw : b.buffs(kBruteRageName)) {
		return std::static_pointer_cast<mobs::Brute::BruteRage>(raw);
	}
	return nullptr;
}

// Attaches a test buff whose -fno-rtti identity is exactly `name`.
void attachNamed(actors::Char& target, const char* name) {
	const spd::Ref<testmobs::bufftest::NamedBuff> b =
		spd::makeRef<testmobs::bufftest::NamedBuff>(name);
	b->attachTo(target);
}

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testBruteDefaults() {
	resetWorld();
	const auto brute = spd::makeRef<mobs::Brute>();

	checkEq(brute->HP, 40, "Brute HP");
	checkEq(brute->HT, 40, "Brute HT");
	checkEq(brute->defenseSkill_, 15, "Brute defenseSkill field");
	checkEq(brute->EXP, 8, "Brute EXP");
	checkEq(brute->maxLvl, 16, "Brute maxLvl");
	check(brute->loot != nullptr &&
	          std::strcmp(brute->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "Gold") == 0,
	      "Brute loot Class slot is Gold");
	check(!brute->lootCategory.has_value(),
	      "Brute has no Generator.Category loot");
	checkBits(brute->lootChance_, bits(0.5f), "Brute lootChance 0.5f");
	check(!brute->hasRaged, "Brute hasRaged starts false");
	check(brute->spriteClass != nullptr &&
	          std::strcmp(brute->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "BruteSprite") == 0,
	      "Brute spriteClass is BruteSprite");
	check(brute->alignment == actors::Char::Alignment::ENEMY,
	      "Brute alignment ENEMY (Mob's constructor)");
	check(std::strcmp(brute->javaClassName(), kBruteName) == 0,
	      "Brute javaClassName");
}

void testArmoredBruteDefaults() {
	resetWorld();
	const auto armored = spd::makeRef<mobs::ArmoredBrute>();

	checkEq(armored->HP, 40, "ArmoredBrute HP (inherited)");
	checkEq(armored->HT, 40, "ArmoredBrute HT (inherited)");
	checkEq(armored->defenseSkill_, 15, "ArmoredBrute defenseSkill");
	checkEq(armored->EXP, 8, "ArmoredBrute EXP");
	checkEq(armored->maxLvl, 16, "ArmoredBrute maxLvl");
	check(armored->loot == nullptr,
	      "ArmoredBrute clears the Gold Class slot");
	check(armored->lootCategory.has_value() &&
	          *armored->lootCategory == items::Generator::Category::ARMOR,
	      "ArmoredBrute lootCategory is ARMOR");
	checkBits(armored->lootChance_, bits(1.0f), "ArmoredBrute lootChance 1f");
	check(!armored->hasRaged, "ArmoredBrute hasRaged starts false");
	check(armored->spriteClass != nullptr &&
	          std::strcmp(armored->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "ShieldedSprite") == 0,
	      "ArmoredBrute spriteClass is ShieldedSprite");
	check(armored->alignment == actors::Char::Alignment::ENEMY,
	      "ArmoredBrute alignment ENEMY");
	check(std::strcmp(armored->javaClassName(), kArmoredBruteName) == 0,
	      "ArmoredBrute javaClassName");
}

// ---------------------------------------------------------------------------
// 2. damageRoll
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	openLevel();
	const auto brute = spd::makeRef<mobs::Brute>();
	brute->pos = 40;
	const int64_t seed = 0xb0071234;
	constexpr int kDraws = 200;

	const std::vector<int32_t> plain = replay(
		seed, kDraws, [&] { return brute->damageRoll(); });
	const std::vector<int32_t> plainExpected = replay(
		seed, kDraws, [] { return watabou::Random::NormalIntRange(5, 25); });
	check(plain == plainExpected,
	      "unraged damageRoll is exactly NormalIntRange(5,25)");
	bool inRange = true;
	for (const int32_t v : plain) inRange = inRange && v >= 5 && v <= 25;
	check(inRange, "unraged damageRoll stays in [5,25]");

	// Enrage (HP 0 -> BruteRage), then the 15..40 band.
	brute->HP = 0;
	check(brute->isAlive(), "the brute enrages");
	const std::vector<int32_t> raged = replay(
		seed, kDraws, [&] { return brute->damageRoll(); });
	const std::vector<int32_t> ragedExpected = replay(
		seed, kDraws, [] { return watabou::Random::NormalIntRange(15, 40); });
	check(raged == ragedExpected,
	      "raged damageRoll is exactly NormalIntRange(15,40)");
}

void testArmoredDamageRoll() {
	resetWorld();
	openLevel();
	const auto armored = spd::makeRef<mobs::ArmoredBrute>();
	armored->pos = 40;
	const int64_t seed = 0xa4b01234;
	constexpr int kDraws = 100;

	const std::vector<int32_t> plain = replay(
		seed, kDraws, [&] { return armored->damageRoll(); });
	const std::vector<int32_t> plainExpected = replay(
		seed, kDraws, [] { return watabou::Random::NormalIntRange(5, 25); });
	check(plain == plainExpected,
	      "ArmoredBrute unraged damageRoll is NormalIntRange(5,25)");

	armored->HP = 0;
	check(armored->isAlive(), "the armored brute enrages");
	check(rageOf(*armored) != nullptr, "ArmoredRage attached");
	const std::vector<int32_t> raged = replay(
		seed, kDraws, [&] { return armored->damageRoll(); });
	const std::vector<int32_t> ragedExpected = replay(
		seed, kDraws, [] { return watabou::Random::NormalIntRange(15, 40); });
	check(raged == ragedExpected,
	      "ArmoredBrute raged damageRoll is NormalIntRange(15,40)");
}

// ---------------------------------------------------------------------------
// 3. attackSkill / drRoll
// ---------------------------------------------------------------------------

void testAttackSkillAndDrRoll() {
	resetWorld();
	const auto brute = spd::makeRef<mobs::Brute>();
	const auto armored = spd::makeRef<mobs::ArmoredBrute>();

	checkEq(brute->attackSkill(nullptr), 20, "Brute attackSkill");
	checkEq(armored->attackSkill(nullptr), 20, "ArmoredBrute attackSkill");

	const int64_t seed = 0xd4012345;
	constexpr int kDraws = 100;

	// Java: super.drRoll() (Char's NormalIntRange(0,0) draw) THEN
	// NormalIntRange(0,8). Replay in that exact order.
	const std::vector<int32_t> got =
		replay(seed, kDraws, [&] { return brute->drRoll(); });
	const std::vector<int32_t> want = replay(seed, kDraws, [] {
		// Java evaluates the operands left to right; C++ does not.
		const int32_t charRoll = watabou::Random::NormalIntRange(0, 0);
		const int32_t bruteRoll = watabou::Random::NormalIntRange(0, 8);
		return charRoll + bruteRoll;
	});
	check(got == want, "Brute drRoll draws Char::drRoll then (0,8)");

	// ArmoredBrute: Brute::drRoll() then + 4.
	const std::vector<int32_t> armoredGot =
		replay(seed, kDraws, [&] { return armored->drRoll(); });
	const std::vector<int32_t> armoredWant = replay(seed, kDraws, [] {
		// Java evaluates the operands left to right; C++ does not.
		const int32_t charRoll = watabou::Random::NormalIntRange(0, 0);
		const int32_t bruteRoll = watabou::Random::NormalIntRange(0, 8);
		return charRoll + bruteRoll + 4;
	});
	check(armoredGot == armoredWant,
	      "ArmoredBrute drRoll = Brute::drRoll() + 4");

	bool inRange = true;
	for (const int32_t v : armoredGot) inRange = inRange && v >= 4 && v <= 12;
	check(inRange, "ArmoredBrute DR stays in [4,12]");
}

// ---------------------------------------------------------------------------
// 4. lootChance / createLoot
// ---------------------------------------------------------------------------

void testLootChance() {
	resetWorld();
	const auto brute = spd::makeRef<mobs::Brute>();
	const auto armored = spd::makeRef<mobs::ArmoredBrute>();

	checkBits(brute->lootChance(), bits(0.5f), "Brute lootChance is 0.5f");
	checkBits(armored->lootChance(), bits(1.0f),
	          "ArmoredBrute lootChance is 1f");
}

void testBruteCreateLoot() {
	resetWorld();
	const int savedDepth = game::Dungeon::depth;
	game::Dungeon::depth = 1;
	const auto brute = spd::makeRef<mobs::Brute>();
	// Force the Gold TU into this link: its registry entry lives there and
	// Mob::createLoot resolves the class by name at runtime.
	const auto goldProbe = spd::makeRef<items::Gold>();
	(void)goldProbe;
	const int64_t seed = 0x601d1234;

	// Java: Generator.random(Gold.class) constructs Gold then calls its
	// random(), which rolls IntRange(30 + depth*10, 60 + depth*20).
	watabou::Random::pushGenerator(seed);
	const int32_t expectedQuantity =
		watabou::Random::IntRange(30 + game::Dungeon::depth * 10,
		                         60 + game::Dungeon::depth * 20);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const spd::Ref<items::Item> loot = brute->createLoot();
	watabou::Random::popGenerator();

	check(loot != nullptr, "Brute createLoot returns an item");
	if (loot != nullptr) {
		check(std::strcmp(loot->javaClassName(),
		                  "com.shatteredpixel.shatteredpixeldungeon.items."
		                  "Gold") == 0,
		      "Brute createLoot is a Gold");
		checkEq(loot->quantity(), expectedQuantity,
		        "Gold quantity follows the depth-scaled roll");
	}

	game::Dungeon::depth = savedDepth;
}

// ArmoredBrute::createLoot() (ArmoredBrute.java:70-76): Int(4) picks
// PlateArmor on 0, otherwise ScaleArmor; the armor's random() then rolls its
// level and optional glyph. Armor::random() is ported, so the same seed gives
// the same item twice.
void testArmoredBruteCreateLoot() {
	resetWorld();
	openLevel();
	const auto armored = spd::makeRef<mobs::ArmoredBrute>();
	const int64_t seed = 0x68c0ffee;

	watabou::Random::pushGenerator(seed);
	const spd::Ref<items::Item> loot = armored->createLoot();
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const spd::Ref<items::Item> again = armored->createLoot();
	watabou::Random::popGenerator();

	check(loot != nullptr, "ArmoredBrute createLoot returns an item");
	if (loot == nullptr) return;
	check(loot->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor"),
	      "ArmoredBrute createLoot is an Armor");
	check(loot->level() >= 0 && loot->level() <= 2,
	      "the armor level is the +0/+1/+2 roll");
	check(again != nullptr &&
	          std::strcmp(again->javaClassName(), loot->javaClassName()) == 0,
	      "the same seed creates the same armor class");
}

// ---------------------------------------------------------------------------
// 5. isAlive / enrage
// ---------------------------------------------------------------------------

void testBruteEnrage() {
	resetWorld();
	openLevel();
	const auto brute = spd::makeRef<mobs::Brute>();
	brute->pos = 40;
	brute->HP = 0;

	check(brute->buffs(kBruteRageName).isEmpty(),
	      "no rage is attached before the enrage");
	check(brute->isAlive(), "a 0-HP brute enrages and stays alive");
	check(brute->hasRaged, "enrage sets hasRaged");

	const auto rage = rageOf(*brute);
	check(rage != nullptr, "BruteRage is attached");
	if (rage == nullptr) return;

	checkEq(rage->shielding(), 24, "BruteRage shield is HT/2 + 4");
	check(rage->target == static_cast<actors::Char*>(brute.get()),
	      "BruteRage targets the brute");
	checkBits(brute->cooldown(), bits(1.0f), "triggerEnrage spends TICK");
	checkEq(rage->icon(), game::ui::BuffIndicator::FURY,
	        "BruteRage icon is FURY");

	// A second query reuses the cached buff instead of stacking a new one.
	const int32_t shieldBefore = rage->shielding();
	check(brute->isAlive(), "still alive while the shield holds");
	checkEq(static_cast<long long>(brute->buffs(kBruteRageName).size()), 1,
	        "no second BruteRage is attached");
	checkEq(rage->shielding(), shieldBefore, "the shield is unchanged");

	// Once the shield is gone the answer is false, and hasRaged prevents a
	// second enrage.
	rage->decShield(rage->shielding());
	check(!brute->isAlive(), "no shield left -> not alive");
	check(brute->hasRaged, "hasRaged stays true");
	checkEq(static_cast<long long>(brute->buffs(kBruteRageName).size()), 1,
	        "no retrigger after the shield is gone");
}

// The real entry point: Char::damage's `if (!isAlive()) die();` dispatches
// through the virtual const isAlive, so the enrage must save the brute.
void testLethalDamageEnrages() {
	resetWorld();
	const auto level = openLevel();
	const auto brute = spd::makeRef<mobs::Brute>();
	brute->pos = 40;
	brute->HP = 1;
	// ALLY keeps Mob::die()'s loot roll out of the picture if it did die.
	brute->alignment = actors::Char::Alignment::ALLY;
	level->mobs.add(brute);

	brute->damage(5, actors::Char::DamageSource("com.testmobs.TestDamage"));

	checkEq(brute->HP, 0, "lethal damage clamps HP to 0");
	check(brute->hasRaged, "lethal damage triggers the enrage");
	check(brute->isAlive(), "the enraged brute is still alive");
	check(rageOf(*brute) != nullptr, "the enrage attached BruteRage");
	check(level->mobs.contains(brute), "the brute was not removed");
}

void testArmoredEnrage() {
	resetWorld();
	openLevel();
	const auto armored = spd::makeRef<mobs::ArmoredBrute>();
	armored->pos = 40;
	armored->HP = 0;

	check(armored->isAlive(), "a 0-HP armored brute enrages");
	check(armored->hasRaged, "ArmoredBrute enrage sets hasRaged");

	const auto rage = rageOf(*armored);
	check(rage != nullptr, "ArmoredRage is attached");
	if (rage == nullptr) return;

	checkEq(rage->shielding(), 21, "ArmoredRage shield is HT/2 + 1");
	check(rage->isInstanceOf(kArmoredRageName),
	      "the attached rage is an ArmoredRage");
	check(rage->isInstanceOf(kBruteRageName),
	      "ArmoredRage is still a BruteRage");

	const auto armoredRage =
		std::static_pointer_cast<mobs::ArmoredBrute::ArmoredRage>(rage);
	const float before = armoredRage->cooldown();
	check(armoredRage->act(), "ArmoredRage::act returns true");
	checkEq(armoredRage->shielding(), 20, "ArmoredRage absorbs 1 per act");
	checkBits(armoredRage->cooldown() - before, bits(3.0f),
	          "ArmoredRage spends 3*TICK");
}

// ---------------------------------------------------------------------------
// 6. BruteRage / ArmoredRage act()
// ---------------------------------------------------------------------------

void testBruteRageAct() {
	resetWorld();
	openLevel();

	// A living target detaches the rage.
	{
		const auto brute = spd::makeRef<mobs::Brute>();
		brute->pos = 40;
		brute->HP = 10;
		const auto rage = buffs::Buff::affect<mobs::Brute::BruteRage>(
			brute, kBruteRageName);
		rage->setShield(9);
		check(rage->act(), "BruteRage::act returns true");
		check(brute->buffs(kBruteRageName).isEmpty(),
		      "a living target detaches BruteRage");
		checkEq(rage->shielding(), 0, "detach clears the shield");
	}

	// A 0-HP target absorbs 4 per TICK.
	{
		const auto brute = spd::makeRef<mobs::Brute>();
		brute->pos = 40;
		brute->HP = 0;
		const auto rage = buffs::Buff::affect<mobs::Brute::BruteRage>(
			brute, kBruteRageName);
		rage->setShield(10);
		const float before = rage->cooldown();
		check(rage->act(), "BruteRage::act on a dead brute returns true");
		checkEq(rage->shielding(), 6, "the first act absorbs 4");
		checkBits(rage->cooldown() - before, bits(1.0f),
		          "BruteRage spends TICK");
		check(rage->act(), "the second act returns true");
		checkEq(rage->shielding(), 2, "the second act absorbs 4");
	}
}

void testBruteRageKillsWhenExhausted() {
	resetWorld();
	const auto level = openLevel();
	const auto brute = spd::makeRef<mobs::Brute>();
	brute->pos = 40;
	brute->HP = 0;
	// ENEMY would run Mob::die()'s loot roll, which needs a hero.
	brute->alignment = actors::Char::Alignment::ALLY;
	// The real flow always enrages first; model that so die() does not
	// re-trigger enrage if isAlive is queried later.
	brute->hasRaged = true;
	level->mobs.add(brute);

	const auto rage = buffs::Buff::affect<mobs::Brute::BruteRage>(
		brute, kBruteRageName);
	rage->setShield(4);

	check(rage->act(), "the final act returns true");
	check(!level->mobs.contains(brute),
	      "exhausting the shield kills and removes the brute");
	check(brute->buffs(kBruteRageName).isEmpty(),
	      "the exhausted rage is detached");
	check(!brute->isAlive(), "the brute is dead afterwards");
}

// ---------------------------------------------------------------------------
// 7. Save round-trips
// ---------------------------------------------------------------------------

void testBruteSave() {
	// true round-trips.
	{
		resetWorld();
		const auto brute = spd::makeRef<mobs::Brute>();
		brute->hasRaged = true;

		spd::Bundle bundle;
		brute->storeInBundle(bundle);
		check(bundle.contains("has_raged"), "Brute writes has_raged");
		check(bundle.getBoolean("has_raged"), "has_raged is true");

		const auto restored = spd::makeRef<mobs::Brute>();
		check(!restored->hasRaged, "a fresh Brute starts hasRaged false");
		restored->restoreFromBundle(bundle);
		check(restored->hasRaged, "has_raged true round-trips");
	}

	// false round-trips (the key is always written).
	{
		resetWorld();
		const auto brute = spd::makeRef<mobs::Brute>();
		brute->hasRaged = false;

		spd::Bundle bundle;
		brute->storeInBundle(bundle);
		check(bundle.contains("has_raged"), "Brute writes has_raged false");
		check(!bundle.getBoolean("has_raged"), "has_raged is false");

		const auto restored = spd::makeRef<mobs::Brute>();
		restored->hasRaged = true;
		restored->restoreFromBundle(bundle);
		check(!restored->hasRaged, "has_raged false round-trips");
	}
}

// ---------------------------------------------------------------------------
// 8. Registry round-trips
// ---------------------------------------------------------------------------

void testRegistry() {
	resetWorld();
	// Force the Brute TU into this link: its static registrations live there.
	const auto probe = spd::makeRef<mobs::Brute>();
	(void)probe;

	spd::Bundlable* const raw = spd::newInstance(kBruteName);
	check(raw != nullptr, "Brute is registered");
	if (raw != nullptr) {
		auto* const brute = static_cast<mobs::Brute*>(raw);
		check(std::strcmp(brute->javaClassName(), kBruteName) == 0,
		      "the registry built a Brute");
		brute->maxLvl = 42;
		brute->hasRaged = true;

		spd::Bundle parent;
		parent.putBundlable("mob", brute);
		spd::Bundlable* const raw2 = parent.get("mob");
		check(raw2 != nullptr, "Brute registry name resolves");
		if (raw2 != nullptr) {
			spd::Bundle inner = parent.getBundle("mob");
			raw2->restoreFromBundle(inner);
			auto* const restored = static_cast<mobs::Brute*>(raw2);
			checkEq(restored->maxLvl, 42, "Brute bundle maxLvl");
			check(restored->hasRaged, "Brute bundle has_raged");
		}
	}

	// Brute$BruteRage: its ShieldBuff "shielding" key round-trips.
	spd::Bundlable* const rawRage = spd::newInstance(kBruteRageName);
	check(rawRage != nullptr, "Brute$BruteRage is registered");
	if (rawRage != nullptr) {
		auto* const rage = static_cast<mobs::Brute::BruteRage*>(rawRage);
		rage->setShield(7);

		spd::Bundle parent;
		parent.putBundlable("buff", rage);
		spd::Bundlable* const rawRage2 = parent.get("buff");
		check(rawRage2 != nullptr, "Brute$BruteRage registry name resolves");
		if (rawRage2 != nullptr) {
			spd::Bundle inner = parent.getBundle("buff");
			rawRage2->restoreFromBundle(inner);
			checkEq(static_cast<mobs::Brute::BruteRage*>(rawRage2)
			            ->shielding(),
			        7, "BruteRage shielding round-trips");
		}
	}

	// ArmoredBrute and ArmoredBrute$ArmoredRage (its own TU's statics).
	const auto armoredProbe = spd::makeRef<mobs::ArmoredBrute>();
	(void)armoredProbe;

	spd::Bundlable* const rawArmored = spd::newInstance(kArmoredBruteName);
	check(rawArmored != nullptr, "ArmoredBrute is registered");
	if (rawArmored != nullptr) {
		check(std::strcmp(static_cast<mobs::ArmoredBrute*>(rawArmored)
		                      ->javaClassName(),
		                  kArmoredBruteName) == 0,
		      "the registry built an ArmoredBrute");
	}

	spd::Bundlable* const rawArmoredRage =
		spd::newInstance(kArmoredRageName);
	check(rawArmoredRage != nullptr, "ArmoredBrute$ArmoredRage is registered");
	if (rawArmoredRage != nullptr) {
		auto* const rage =
			static_cast<mobs::ArmoredBrute::ArmoredRage*>(rawArmoredRage);
		rage->setShield(3);

		spd::Bundle parent;
		parent.putBundlable("buff", rage);
		spd::Bundlable* const rawRage2 = parent.get("buff");
		check(rawRage2 != nullptr,
		      "ArmoredBrute$ArmoredRage registry name resolves");
		if (rawRage2 != nullptr) {
			spd::Bundle inner = parent.getBundle("buff");
			rawRage2->restoreFromBundle(inner);
			checkEq(static_cast<mobs::ArmoredBrute::ArmoredRage*>(rawRage2)
			            ->shielding(),
			        3, "ArmoredRage shielding round-trips");
		}
	}
}

// ---------------------------------------------------------------------------
// 9. AscensionChallenge::statModifier's representable early return
// ---------------------------------------------------------------------------

void testAscensionBlockerReturnsOne() {
	resetWorld();
	openLevel();

	const auto hero = spd::makeRef<TestHero>();
	hero->pos = 1;
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);
	attachNamed(*hero, kAscensionChallenge);

	const auto brute = spd::makeRef<mobs::Brute>();
	brute->pos = 40;
	brute->HP = 0;
	attachNamed(*brute, kAscensionBuffBlocker);

	checkBits(mobs::Brute::ascensionStatModifier(*brute), bits(1.0f),
	          "AscensionBuffBlocker makes statModifier exactly 1");

	// The rage therefore still absorbs 4.
	const auto rage = buffs::Buff::affect<mobs::Brute::BruteRage>(
		brute, kBruteRageName);
	rage->setShield(10);
	check(rage->act(), "BruteRage::act with the blocker returns true");
	checkEq(rage->shielding(), 6,
	        "the blocker keeps the absorb amount at 4");

	game::Dungeon::setHeroCharProvider(nullptr);
	testmobs::heroSlot() = nullptr;
}

// ---------------------------------------------------------------------------
// 10. Fatal paths -- re-exec'd children only
// ---------------------------------------------------------------------------

// Why subprocesses: spd::throwJavaException() logs and aborts, there is no
// catching it. The parent re-executes this binary with a case name as argv[1]
// and only accepts "the child died" as a pass. Never call these in-process.
void caseAscensionModifiers() {
	resetWorld();
	openLevel();

	const auto hero = spd::makeRef<TestHero>();
	hero->pos = 1;
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);
	attachNamed(*hero, kAscensionChallenge);

	const auto brute = spd::makeRef<mobs::Brute>();
	brute->pos = 40;
	brute->HP = 0;
	check(brute->isAlive(), "child: the brute enrages");

	const auto rage = rageOf(*brute);
	if (rage == nullptr) {
		std::fprintf(stderr, "child: no rage attached\n");
		return;
	}
	// No AscensionBuffBlocker -> the modifiers map is reached and refuses.
	rage->act();
}

const int kSurvived = 42;  // child walked into the case and lived: a BUG
const int kBadCase = 43;   // parent handed the child an unknown case

int runChild(const char* name) {
	if (std::string(name) == "ascension") {
		std::fprintf(stderr, "fatal-case ascension: entering\n");
		caseAscensionModifiers();
		std::fprintf(stderr, "fatal-case ascension: SURVIVED, expected abort\n");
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

void runFatalCase(const char* name, const char* what) {
	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		++g_failures;
		return;
	}
	const std::string cmd = "\"" + exe + "\" " + name;
	const int rc = std::system(cmd.c_str());
	const bool died = rc != 0 && rc != kSurvived && rc != kBadCase;
	std::printf("  %-20s -> child exit %d (%s)\n", name, rc,
	            died ? "aborted as expected" : "DID NOT ABORT");
	check(died, what);
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	// Keep every armor glyph/curse registration TU in the link: volatile
	// reads of the family anchor entries.
	for (std::size_t i = 0;
	     i < sizeof(kArmorGlyphAnchors) / sizeof(kArmorGlyphAnchors[0]); ++i) {
		(void)kArmorGlyphAnchors[i];
	}

	testBruteDefaults();
	testArmoredBruteDefaults();
	testDamageRoll();
	testArmoredDamageRoll();
	testAttackSkillAndDrRoll();
	testLootChance();
	testBruteCreateLoot();
	testArmoredBruteCreateLoot();
	testBruteEnrage();
	testLethalDamageEnrages();
	testArmoredEnrage();
	testBruteRageAct();
	testBruteRageKillsWhenExhausted();
	testBruteSave();
	testRegistry();
	testAscensionBlockerReturnsOne();

	runFatalCase("ascension", "BruteRage::act refuses at the Ascension modifiers");

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
