// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk
// and ...Senior.
//
// WHAT THIS PINS (Monk.java v4.0.3, 160 lines; Senior.java 50 lines)
//  1. Instance-initializer defaults: Monk HP/HT 70, defenseSkill 30, EXP 11,
//     maxLvl 21, loot Food.class, lootChance 0.083f, MonkSprite, UNDEAD,
//     ENEMY, focusCooldown 0; Senior keeps them but swaps to SeniorSprite,
//     Pasty.class and lootChance 1f.
//  2. damageRoll(): exactly one NormalIntRange(12,25) for Monk and (16,25)
//     for Senior, in range and deterministic under one seed.
//  3. attackSkill() == 30, attackDelay() == Mob::attackDelay()*0.5f, and
//     drRoll()'s Java draw order (Char::drRoll first, then (0,2)).
//  4. Focus: POSITIVE, announced, icon MIND_VISION (0), the JVM binary name
//     "...Monk$Focus", the message chain, and its registry round-trip.
//  5. defenseSkill(): INFINITE_EVASION only with Focus + not paralysed +
//     state != SLEEPING; otherwise Mob's answer.
//  6. defenseVerb(): "blocked" without Focus (Monk's def_verb message); with
//     Focus it detaches, sets focusCooldown = NormalFloat(6,7) and answers
//     "parried" (Senior resolves through its own message chain first).
//  7. move(): travelling subtracts 0.67 for Monk, 1.66 then 0.67 for Senior;
//     a non-travelling move subtracts nothing.
//  8. spend() is a Monk-scope shadow: a direct call ticks the cooldown.
//  9. act(): while HUNTING with cooldown <= 0 it grants exactly one Focus;
//     an existing Focus, a positive cooldown or another state grants none.
// 10. The focus_cooldown save key round-trips through Java's put-float /
//     get-int pair, so the restored value is truncated.
//
// NOT EXERCISED: rollToDropLoot() calls Mob::rollToDropLoot(), which needs a
// real Dungeon.hero; the Imp quest call is a documented no-op (Imp unported).
// tintIcon() needs the unported noosa Image. The parry sound branch needs a
// sprite and refuses loudly.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#include "MobFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Monk.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Senior.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/utils/Random.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace mobs = actors::mobs;
namespace watabou = spd::game::com::watabou::utils;

using testmobs::TestLevel;

const char* const kMonkName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk";
const char* const kFocusName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Monk$Focus";
const char* const kSeniorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Senior";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";
const char* const kPoisonName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Poison";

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

// A fully open 9x9 floor installed as Dungeon.level (interior cells 1..7).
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
	const auto monk = spd::makeRef<mobs::Monk>();

	checkEq(monk->HP, 70, "Monk HP");
	checkEq(monk->HT, 70, "Monk HT");
	checkEq(monk->defenseSkill_, 30, "Monk defenseSkill field");
	checkEq(monk->EXP, 11, "Monk EXP");
	checkEq(monk->maxLvl, 21, "Monk maxLvl");
	check(monk->loot != nullptr &&
	          std::strcmp(monk->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "food.Food") == 0,
	      "Monk loot is Food");
	checkBits(monk->lootChance_, bits(0.083f), "Monk lootChance 0.083f");
	check(monk->spriteClass != nullptr &&
	          std::strcmp(monk->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "MonkSprite") == 0,
	      "Monk spriteClass is MonkSprite");
	check(monk->properties().contains(actors::Char::Property::UNDEAD),
	      "Monk has the UNDEAD property");
	check(monk->alignment == actors::Char::Alignment::ENEMY,
	      "Monk alignment ENEMY (Mob's constructor)");
	checkBits(monk->focusCooldown, bits(0.0f),
	          "Monk focusCooldown starts at 0");
	check(std::strcmp(monk->javaClassName(), kMonkName) == 0,
	      "Monk javaClassName");

	const auto senior = spd::makeRef<mobs::Senior>();
	checkEq(senior->HP, 70, "Senior HP inherited from Monk");
	checkEq(senior->HT, 70, "Senior HT inherited from Monk");
	checkEq(senior->defenseSkill_, 30, "Senior defenseSkill inherited");
	checkEq(senior->EXP, 11, "Senior EXP inherited");
	checkEq(senior->maxLvl, 21, "Senior maxLvl inherited");
	check(senior->loot != nullptr &&
	          std::strcmp(senior->loot,
	                      "com.shatteredpixel.shatteredpixeldungeon.items."
	                      "food.Pasty") == 0,
	      "Senior loot is Pasty");
	checkBits(senior->lootChance_, bits(1.0f), "Senior lootChance 1f");
	check(senior->spriteClass != nullptr &&
	          std::strcmp(senior->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "SeniorSprite") == 0,
	      "Senior spriteClass is SeniorSprite");
	check(senior->properties().contains(actors::Char::Property::UNDEAD),
	      "Senior keeps UNDEAD");
	check(std::strcmp(senior->javaClassName(), kSeniorName) == 0,
	      "Senior javaClassName");
}

// ---------------------------------------------------------------------------
// 2. damageRoll
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto monk = spd::makeRef<mobs::Monk>();
	const auto senior = spd::makeRef<mobs::Senior>();
	const int64_t seed = 0x5eed1234;
	constexpr int kDraws = 200;

	std::vector<int32_t> monkFirst;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) monkFirst.push_back(monk->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> monkExpected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		monkExpected.push_back(watabou::Random::NormalIntRange(12, 25));
	}
	watabou::Random::popGenerator();

	bool monkInRange = true;
	for (const int32_t v : monkFirst) monkInRange = monkInRange && v >= 12 && v <= 25;
	check(monkInRange, "Monk damageRoll in [12,25] over 200 draws");
	check(monkFirst == monkExpected,
	      "Monk damageRoll is exactly NormalIntRange(12,25)");

	std::vector<int32_t> seniorFirst;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) seniorFirst.push_back(senior->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> seniorExpected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		seniorExpected.push_back(watabou::Random::NormalIntRange(16, 25));
	}
	watabou::Random::popGenerator();

	bool seniorInRange = true;
	for (const int32_t v : seniorFirst) {
		seniorInRange = seniorInRange && v >= 16 && v <= 25;
	}
	check(seniorInRange, "Senior damageRoll in [16,25] over 200 draws");
	check(seniorFirst == seniorExpected,
	      "Senior damageRoll is exactly NormalIntRange(16,25)");
}

// ---------------------------------------------------------------------------
// 3. attackSkill / attackDelay / drRoll
// ---------------------------------------------------------------------------

void testCombatNumbers() {
	resetWorld();
	const auto monk = spd::makeRef<mobs::Monk>();
	const auto senior = spd::makeRef<mobs::Senior>();

	checkEq(monk->attackSkill(nullptr), 30, "Monk attackSkill = 30");
	checkEq(senior->attackSkill(nullptr), 30, "Senior attackSkill = 30");

	checkBits(monk->attackDelay(),
	          bits(monk->Mob::attackDelay() * 0.5f),
	          "Monk attackDelay = Mob::attackDelay * 0.5f");
	checkBits(senior->attackDelay(),
	          bits(senior->Mob::attackDelay() * 0.5f),
	          "Senior attackDelay = Mob::attackDelay * 0.5f");

	const int64_t seed = 0x1234abcd;
	watabou::Random::pushGenerator(seed);
	actors::Char& asChar = *monk;
	const int32_t base = asChar.actors::Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 2);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = monk->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 7);
	watabou::Random::popGenerator();

	checkEq(got, base + extra, "Monk drRoll = Char::drRoll then (0,2)");
	checkEq(nextGot, nextExpected, "Monk drRoll consumes nothing else");
}

// ---------------------------------------------------------------------------
// 4. Focus nested buff
// ---------------------------------------------------------------------------

void testFocusBuff() {
	resetWorld();
	const auto monk = spd::makeRef<mobs::Monk>();

	const spd::Ref<mobs::Monk::Focus> focus =
		buffs::Buff::affect<mobs::Monk::Focus>(monk, kFocusName);
	check(focus != nullptr, "Buff::affect builds a Focus");
	check(monk->buff(kFocusName) == focus, "Focus is attached under its name");
	check(focus->type == buffs::Buff::buffType::POSITIVE,
	      "Focus type is POSITIVE");
	check(focus->announced, "Focus is announced");
	checkEq(focus->icon(), game::ui::BuffIndicator::MIND_VISION,
	        "Focus icon is MIND_VISION");
	checkEq(game::ui::BuffIndicator::MIND_VISION, 0, "MIND_VISION = 0");
	check(std::strcmp(focus->javaClassName(), kFocusName) == 0,
	      "Focus javaClassName is the JVM binary name");
	check(focus->isInstanceOf(kFocusName), "Focus isInstanceOf itself");
	check(focus->isInstanceOf(kBuffName), "Focus isInstanceOf Buff");
	check(!focus->isInstanceOf(kPoisonName),
	      "Focus is not an instance of Poison");
	check(focus->messageClass() != nullptr &&
	          std::strcmp(focus->messageClass()->name, kFocusName) == 0,
	      "Focus message chain starts at Focus");
	check(focus->messageClass()->superclass != nullptr,
	      "Focus message chain links to Buff");
	check(std::strcmp(focus->name().c_str(), "focused") == 0,
	      "Focus name resolves through its message chain");

	focus->detach();
	check(monk->buff(kFocusName) == nullptr, "detached Focus is gone");
}

// ---------------------------------------------------------------------------
// 5. defenseSkill
// ---------------------------------------------------------------------------

void testDefenseSkill() {
	resetWorld();
	const auto monk = spd::makeRef<mobs::Monk>();
	monk->state = monk->HUNTING;

	check(monk->defenseSkill(nullptr) != actors::Char::INFINITE_EVASION,
	      "no Focus: finite evasion");

	const spd::Ref<mobs::Monk::Focus> focus =
		buffs::Buff::affect<mobs::Monk::Focus>(monk, kFocusName);

	checkEq(monk->defenseSkill(nullptr), actors::Char::INFINITE_EVASION,
	        "Focus while hunting: INFINITE_EVASION");

	monk->state = monk->SLEEPING;
	checkEq(monk->defenseSkill(nullptr),
	        monk->Mob::defenseSkill(nullptr),
	        "Focus while sleeping falls back to Mob");

	monk->state = monk->HUNTING;
	monk->paralysed = 2;
	checkEq(monk->defenseSkill(nullptr),
	        monk->Mob::defenseSkill(nullptr),
	        "Focus while paralysed falls back to Mob");
	monk->paralysed = 0;

	focus->detach();
	checkEq(monk->defenseSkill(nullptr),
	        monk->Mob::defenseSkill(nullptr),
	        "no Focus falls back to Mob");
}

// ---------------------------------------------------------------------------
// 6. defenseVerb
// ---------------------------------------------------------------------------

void testDefenseVerb() {
	resetWorld();
	const auto monk = spd::makeRef<mobs::Monk>();

	check(std::strcmp(monk->defenseVerb().c_str(), "blocked") == 0,
	      "no Focus: Char's def_verb resolved from Monk");

	const int64_t seed = 0x0defaced;
	watabou::Random::pushGenerator(seed);
	const spd::Ref<mobs::Monk::Focus> focus =
		buffs::Buff::affect<mobs::Monk::Focus>(monk, kFocusName);
	const spd::String verb = monk->defenseVerb();
	const float cooldown = monk->focusCooldown;
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const float expected = watabou::Random::NormalFloat(6, 7);
	watabou::Random::popGenerator();

	check(focus != nullptr, "Focus attached before the parry");
	check(std::strcmp(verb.c_str(), "parried") == 0,
	      "Focus: Monk's parried message");
	check(monk->buff(kFocusName) == nullptr, "parrying detaches Focus");
	checkBits(cooldown, bits(expected),
	          "parry cooldown is NormalFloat(6,7) on the same seed");
	check(cooldown >= 6.0f && cooldown < 7.0f,
	      "parry cooldown is in [6,7)");

	// Senior's message chain starts at Senior, then walks to Monk's key.
	const auto senior = spd::makeRef<mobs::Senior>();
	check(senior->messageClass() != nullptr &&
	          std::strcmp(senior->messageClass()->name, kSeniorName) == 0,
	      "Senior message chain starts at Senior");
	check(senior->messageClass()->superclass ==
	          senior->Monk::messageClass(),
	      "Senior message chain links to Monk's");

	watabou::Random::pushGenerator(seed);
	buffs::Buff::affect<mobs::Monk::Focus>(senior, kFocusName);
	const spd::String seniorVerb = senior->defenseVerb();
	watabou::Random::popGenerator();
	check(std::strcmp(seniorVerb.c_str(), "parried") == 0,
	      "Senior reaches Monk's parried message through the chain");
}

// ---------------------------------------------------------------------------
// 7. move
// ---------------------------------------------------------------------------

void testMove() {
	resetWorld();
	openLevel();

	// Interior cells only: row 2 is 18..26 on the 9x9 map, row 4 is 36..44.
	const auto monk = spd::makeRef<mobs::Monk>();
	monk->pos = 20;  // (2, 2)
	monk->focusCooldown = 5.0f;
	monk->move(21, true);
	checkEq(monk->pos, 21, "Monk travelling move changes pos");
	checkBits(monk->focusCooldown, bits(5.0f - 0.67f),
	          "Monk travelling move subtracts 0.67");

	monk->focusCooldown = 5.0f;
	monk->move(22, false);
	checkEq(monk->pos, 22, "Monk non-travelling move changes pos");
	checkBits(monk->focusCooldown, bits(5.0f),
	          "Monk non-travelling move subtracts nothing");

	const auto senior = spd::makeRef<mobs::Senior>();
	senior->pos = 38;  // (2, 4)
	senior->focusCooldown = 10.0f;
	senior->move(39, true);
	checkEq(senior->pos, 39, "Senior travelling move changes pos");
	checkBits(senior->focusCooldown, bits((10.0f - 1.66f) - 0.67f),
	          "Senior travelling move subtracts 1.66 then 0.67");

	senior->focusCooldown = 10.0f;
	senior->move(40, false);
	checkBits(senior->focusCooldown, bits(10.0f),
	          "Senior non-travelling move subtracts nothing");
}

// ---------------------------------------------------------------------------
// 8. spend: the Monk-scope shadow
// ---------------------------------------------------------------------------

void testSpendShadow() {
	resetWorld();
	const auto monk = spd::makeRef<mobs::Monk>();
	monk->focusCooldown = 5.0f;
	monk->Monk::spend(1.5f);
	checkBits(monk->focusCooldown, bits(5.0f - 1.5f),
	          "Monk::spend ticks focusCooldown");

	const auto senior = spd::makeRef<mobs::Senior>();
	senior->focusCooldown = 4.0f;
	senior->Monk::spend(0.25f);
	checkBits(senior->focusCooldown, bits(4.0f - 0.25f),
	          "Senior inherits the spend tick");
}

// ---------------------------------------------------------------------------
// 9. act: the Focus grant
// ---------------------------------------------------------------------------

void testActGrantsFocus() {
	resetWorld();
	openLevel();

	const auto monk = spd::makeRef<mobs::Monk>();
	monk->pos = 31;  // interior: 4 + 3*9
	monk->HP = 70;
	monk->HT = 70;
	// Paralysis keeps Mob::act on its early path (no chooseEnemy/level walk),
	// so `state` stays HUNTING for the post-super check.
	monk->paralysed = 1;
	monk->state = monk->HUNTING;
	monk->focusCooldown = 0.0f;

	check(monk->act(), "Monk::act returns Mob::act's result");
	check(monk->buff(kFocusName) != nullptr,
	      "hunting with a ready cooldown grants Focus");
	checkEq(static_cast<long long>(monk->buffs(kFocusName).size()), 1,
	        "exactly one Focus is attached");

	check(monk->act(), "second act returns Mob::act's result");
	checkEq(static_cast<long long>(monk->buffs(kFocusName).size()), 1,
	        "an existing Focus is not duplicated");

	monk->buff(kFocusName)->detach();
	monk->focusCooldown = 2.0f;
	check(monk->act(), "act with a cooldown returns");
	check(monk->buff(kFocusName) == nullptr,
	      "a positive cooldown blocks the Focus grant");

	monk->focusCooldown = 0.0f;
	monk->state = monk->SLEEPING;
	check(monk->act(), "act while sleeping returns");
	check(monk->buff(kFocusName) == nullptr,
	      "a non-hunting state blocks the Focus grant");
}

// ---------------------------------------------------------------------------
// 10. Save format and registry
// ---------------------------------------------------------------------------

void testBundleAndRegistry() {
	resetWorld();

	// Force the Monk TU into this link: its static registrations live there
	// and a static library drops unreferenced TUs.
	const auto probe = spd::makeRef<mobs::Monk>();
	const auto probeSenior = spd::makeRef<mobs::Senior>();
	(void)probe;
	(void)probeSenior;

	const std::unique_ptr<spd::Bundlable> rawMonk(spd::newInstance(kMonkName));
	check(rawMonk != nullptr, "Monk is registered");
	if (rawMonk != nullptr) {
		check(std::strcmp(rawMonk->javaClassName(), kMonkName) == 0,
		      "registry built the Monk");
		checkEq(static_cast<mobs::Monk*>(rawMonk.get())->HT, 70,
		        "newInstance Monk HT");
	}

	const std::unique_ptr<spd::Bundlable> rawSenior(
		spd::newInstance(kSeniorName));
	check(rawSenior != nullptr, "Senior is registered");
	if (rawSenior != nullptr) {
		check(std::strcmp(rawSenior->javaClassName(), kSeniorName) == 0,
		      "registry built the Senior");
		checkEq(static_cast<mobs::Senior*>(rawSenior.get())->HT, 70,
		        "newInstance Senior HT");
	}

	const std::unique_ptr<spd::Bundlable> rawFocus(
		spd::newInstance(kFocusName));
	check(rawFocus != nullptr, "Monk$Focus is registered");
	if (rawFocus != nullptr) {
		check(std::strcmp(rawFocus->javaClassName(), kFocusName) == 0,
		      "registry built the Focus");
		checkEq(static_cast<mobs::Monk::Focus*>(rawFocus.get())->icon(), 0,
		        "newInstance Focus icon");
	}

	// Java stores a float and restores with getInt: the fraction is lost.
	const auto monk = spd::makeRef<mobs::Monk>();
	monk->focusCooldown = 3.75f;
	spd::Bundle parent;
	parent.putBundlable("mob", monk.get());
	const std::unique_ptr<spd::Bundlable> restored(parent.get("mob"));
	check(restored != nullptr, "Monk bundle name resolves");
	if (restored != nullptr) {
		const auto* const asMonk =
			static_cast<mobs::Monk*>(restored.get());
		checkBits(asMonk->focusCooldown, bits(3.0f),
		          "focus_cooldown restores through getInt (truncated)");
	}

	// Zero round-trips as zero.
	const auto zeroMonk = spd::makeRef<mobs::Monk>();
	spd::Bundle zeroParent;
	zeroParent.putBundlable("mob", zeroMonk.get());
	const std::unique_ptr<spd::Bundlable> zeroRestored(
		zeroParent.get("mob"));
	check(zeroRestored != nullptr, "zero-cooldown Monk resolves");
	if (zeroRestored != nullptr) {
		checkBits(static_cast<mobs::Monk*>(zeroRestored.get())->focusCooldown,
		          bits(0.0f), "zero focus_cooldown round-trips");
	}
}

}  // namespace

int main() {
	testDefaults();
	testDamageRoll();
	testCombatNumbers();
	testFocusBuff();
	testDefenseSkill();
	testDefenseVerb();
	testMove();
	testSpendShadow();
	testActGrantsFocus();
	testBundleAndRegistry();

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
