// Unit tests for com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock
// and the Degrade buff it applies.
//
// WHAT THIS PINS (Warlock.java v4.0.3, 153 lines; Degrade.java, 80 lines)
//  1. Warlock's instance initializer (:47-60): HP == HT == 70, defenseSkill
//     18, EXP 11, maxLvl 21, the POTION loot category, lootChance 0.5f, the
//     UNDEAD property, ENEMY alignment and the WarlockSprite dotted name.
//  2. damageRoll(): exactly one NormalIntRange(12,18) draw per call (:62-65).
//  3. attackSkill(nullptr) == 25 (:67-70).
//  4. drRoll(): Char::drRoll() FIRST, then NormalIntRange(0,8), with the
//     following draw pinned so nothing else is consumed (:72-75).
//  5. canAttack(): adjacent is true through Mob::canAttack; a non-adjacent
//     enemy on a clear MAGIC_BOLT line is true through the ported Ballistica;
//     a char between them blocks the bolt and makes it false (:77-81).
//  6. doAttack(): an adjacent enemy takes the melee path (Mob::doAttack, no
//     Degrade); a non-adjacent enemy on the bolt line takes zap(), whose exact
//     RNG replay proves the bolt damage (:83-100, :105-130).
//  7. zap() against the hero: the Int(2) coin flip controls Degrade, which is
//     prolonged for its 30-turn DURATION. This also proves the kLinkDegrade
//     anchor kept Degrade.cpp's registration in the link.
//  8. createLoot(): with WARLOCK_HP.count 0, a seed whose Int(3)==0 and
//     Int(8)>0 returns a PotionOfHealing and increments the counter
//     (:137-152); at the counter ceiling the same first draw falls through to
//     Generator and leaves the counter alone.
//  9. Degrade: the NEGATIVE/announced initializer, icon 48, the exact
//     remaining-time fade, reduceLevel's documented 1/2/3/3/4/4/4/5 curve,
//     act()'s detach, and attachTo/detach refreshing the hero's HT.
// 10. Both JVM names are registered and a bundle round-trips through them.
//
// FATAL PATH, NOT RUN IN-PROCESS
//   * doAttack(null) refuses with a NullPointerException; covered by re-exec,
//     never in process (same plumbing as tests/mobs/test_shaman.cpp).
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Degrade.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Warlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfExperience.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfFrost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHaste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfInvisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLevitation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfLiquidFlame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfMindVision.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfParalyticGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfStrength.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfToxicGas.h"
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

using testmobs::TestEnemy;
using testmobs::TestHero;
using testmobs::TestLevel;

const char* const kWarlockName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Warlock";
const char* const kDegradeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Degrade";
const char* const kPotionOfHealing =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHealing";
const char* const kFlavourBuffName = "com.shatteredpixel.shatteredpixeldungeon."
                                    "actors.buffs.FlavourBuff";
const char* const kBuffName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Buff";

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

// Dungeon::heroChar() needs a provider whenever Dungeon::hero is set. The
// hero in testDegradeHeroHooks() is a real Hero, not a testmobs::TestHero, so
// resolve the seam to Dungeon.hero itself (same helper as test_mob_die.cpp).
actors::Char* dungeonHeroAsChar() {
	return game::Dungeon::hero.get();
}

// The open 8x8 level, installed as Dungeon.level (same helper shape as
// tests/mobs/test_shaman.cpp).
spd::Ref<TestLevel> openLevel() {
	resetWorld();
	const auto level = spd::makeRef<TestLevel>();
	testmobs::makeOpen(*level, 8, 8);
	game::Dungeon::level = level;
	return level;
}

// A Degrade whose protected Actor::postpone is public, so the fade can be
// driven to a known cooldown.
class ExposedDegrade : public buffs::Degrade {
public:
	using actors::Actor::postpone;
};

// ---------------------------------------------------------------------------
// 1. Constructor defaults
// ---------------------------------------------------------------------------

void testDefaults() {
	resetWorld();

	const auto warlock = spd::makeRef<mobs::Warlock>();
	checkEq(warlock->HP, 70, "Warlock HP");
	checkEq(warlock->HT, 70, "Warlock HT");
	checkEq(warlock->defenseSkill_, 18, "Warlock defenseSkill field");
	checkEq(warlock->EXP, 11, "Warlock EXP");
	checkEq(warlock->maxLvl, 21, "Warlock maxLvl");
	check(warlock->loot == nullptr, "Warlock Class loot slot stays null");
	check(warlock->lootCategory.has_value() &&
	          *warlock->lootCategory == items::Generator::Category::POTION,
	      "Warlock lootCategory is POTION");
	check(warlock->lootChance_ == 0.5f, "Warlock lootChance is 0.5f");
	check(warlock->alignment == actors::Char::Alignment::ENEMY,
	      "Warlock alignment ENEMY (Mob's constructor)");
	check(warlock->properties().contains(actors::Char::Property::UNDEAD),
	      "Warlock has the UNDEAD property");
	check(std::strcmp(warlock->javaClassName(), kWarlockName) == 0,
	      "Warlock javaClassName");
	check(warlock->spriteClass != nullptr &&
	          std::strcmp(warlock->spriteClass,
	                      "com.shatteredpixel.shatteredpixeldungeon.sprites."
	                      "WarlockSprite") == 0,
	      "Warlock spriteClass is WarlockSprite");
}

// ---------------------------------------------------------------------------
// 2. damageRoll: exactly NormalIntRange(12,18)
// ---------------------------------------------------------------------------

void testDamageRoll() {
	resetWorld();
	const auto warlock = spd::makeRef<mobs::Warlock>();
	const int64_t seed = 0x7a2101;
	constexpr int kDraws = 200;

	std::vector<int32_t> first;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) first.push_back(warlock->damageRoll());
	watabou::Random::popGenerator();

	std::vector<int32_t> second;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) second.push_back(warlock->damageRoll());
	watabou::Random::popGenerator();

	bool inRange = true;
	for (const int32_t v : first) inRange = inRange && v >= 12 && v <= 18;
	check(inRange, "damageRoll stays in [12,18] over 200 draws");
	check(first == second, "damageRoll is deterministic under one seed");

	std::vector<int32_t> expected;
	watabou::Random::pushGenerator(seed);
	for (int i = 0; i < kDraws; i++) {
		expected.push_back(watabou::Random::NormalIntRange(12, 18));
	}
	watabou::Random::popGenerator();
	check(first == expected, "damageRoll is exactly NormalIntRange(12,18)");
}

// ---------------------------------------------------------------------------
// 3-4. attackSkill and drRoll draw order
// ---------------------------------------------------------------------------

void testAttackSkillAndDrRoll() {
	resetWorld();
	const auto warlock = spd::makeRef<mobs::Warlock>();

	checkEq(warlock->attackSkill(nullptr), 25, "Warlock attackSkill(null)");

	const int64_t seed = 0x7a2d401;
	// Java evaluates `super.drRoll() + Random.NormalIntRange(0, 8)` left to
	// right. Char::drRoll() itself consumes two draws (Barkskin's empty
	// range), so the qualified replay is the only faithful order.
	watabou::Random::pushGenerator(seed);
	const int32_t base = warlock->Char::drRoll();
	const int32_t extra = watabou::Random::NormalIntRange(0, 8);
	const int32_t nextExpected = watabou::Random::NormalIntRange(0, 9);
	watabou::Random::popGenerator();

	watabou::Random::pushGenerator(seed);
	const int32_t got = warlock->drRoll();
	const int32_t nextGot = watabou::Random::NormalIntRange(0, 9);
	watabou::Random::popGenerator();

	checkEq(got, base + extra,
	        "drRoll = Char::drRoll() then NormalIntRange(0,8)");
	checkEq(nextGot, nextExpected,
	        "drRoll consumes exactly the base and extra draws");
}

// ---------------------------------------------------------------------------
// 5. canAttack: melee reach or a clear MAGIC_BOLT line
// ---------------------------------------------------------------------------

void testCanAttack() {
	openLevel();
	const auto warlock = spd::makeRef<mobs::Warlock>();
	// Interior cells: Level::buildFlagMaps marks the outer ring solid and
	// Level::insideMap excludes it, so a bolt starting on cell 0 (the top-left
	// corner of an 8x8 level) has an empty path and collides with its source.
	warlock->pos = 9;  // (1,1)

	const auto adjacent = spd::makeRef<TestEnemy>();
	adjacent->pos = 10;
	check(warlock->canAttack(adjacent.get()),
	      "adjacent enemy is attackable via Mob::canAttack");

	// `far` is an empty macro in the Win32 headers, so the variable is
	// farEnemy (same for `near`, which this file does not use).
	const auto farEnemy = spd::makeRef<TestEnemy>();
	farEnemy->pos = 14;  // (6,1): five cells away, clear line
	actors::Actor::add(farEnemy);
	check(warlock->canAttack(farEnemy.get()),
	      "non-adjacent enemy on a clear MAGIC_BOLT line is attackable");

	// A char on the line stops the bolt before the target.
	const auto blocker = spd::makeRef<TestEnemy>();
	blocker->pos = 11;  // (3,1), between the warlock and farEnemy
	actors::Actor::add(blocker);
	check(!warlock->canAttack(farEnemy.get()),
	      "a char between warlock and enemy blocks the bolt, so canAttack "
	      "is false");
}

// ---------------------------------------------------------------------------
// 6. doAttack: melee on adjacent, zap on the bolt line
// ---------------------------------------------------------------------------

void testDoAttackMelee() {
	openLevel();
	const auto warlock = spd::makeRef<mobs::Warlock>();
	warlock->pos = 9;  // (1,1): interior, like every test actor here
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 10;  // (2,1): adjacent
	enemy->HP = 100;
	enemy->HT = 100;

	watabou::Random::pushGenerator(0x7a3e11e);
	const bool returned = warlock->doAttack(enemy.get());
	watabou::Random::popGenerator();

	check(returned, "adjacent doAttack returns Mob::doAttack's true");
	check(enemy->isAlive(), "adjacent enemy survives the melee hit");
	check(enemy->HP >= 82 && enemy->HP <= 88,
	      "adjacent enemy lost NormalIntRange(12,18) melee HP");
	check(enemy->buff(kDegradeName) == nullptr,
	      "melee doAttack applies no Degrade");
	check(warlock->cooldown() == 1.0f,
	      "doAttack spends attackDelay() (1f with no Adrenaline)");
}

void testDoAttackZap() {
	openLevel();
	const auto warlock = spd::makeRef<mobs::Warlock>();
	// Interior cells, same reason as testCanAttack: the outer ring of a level
	// is solid and outside Level::insideMap, so a bolt cannot start or end
	// there.
	warlock->pos = 9;  // (1,1)
	const auto enemy = spd::makeRef<TestEnemy>();
	enemy->pos = 14;  // (6,1): five cells away, clear line
	enemy->HP = 100;
	enemy->HT = 100;
	actors::Actor::add(enemy);
	// zap() reads this.enemy (Warlock.java:109), which the AI normally sets
	// before doAttack; aggro() is the public setter (Mob.java:922-927).
	warlock->aggro(enemy.get());

	// Find a seed whose bolt damage differs from the melee damageRoll, so the
	// HP loss proves which branch ran. Deterministic: both sequences are the
	// exact draws the two paths would consume.
	int64_t seed = 1;
	int32_t boltDmg = 0;
	int32_t meleeDmg = 0;
	while (seed < 100000) {
		watabou::Random::pushGenerator(seed);
		(void)watabou::Random::Float();  // hit: Float(attackSkill)
		(void)watabou::Random::Float();  // hit: Float(defenseSkill)
		boltDmg = watabou::Random::NormalIntRange(12, 18);
		watabou::Random::popGenerator();

		// Char::attack draws the target's drRoll() BEFORE damageRoll().
		watabou::Random::pushGenerator(seed);
		(void)watabou::Random::Float();
		(void)watabou::Random::Float();
		(void)watabou::Random::NormalIntRange(0, 0);  // enemy drRoll
		meleeDmg = watabou::Random::NormalIntRange(12, 18);
		watabou::Random::popGenerator();

		if (boltDmg != meleeDmg) break;
		++seed;
	}
	check(seed < 100000, "found a seed that distinguishes bolt from melee");
	if (seed >= 100000) return;

	watabou::Random::pushGenerator(seed);
	const bool returned = warlock->doAttack(enemy.get());
	watabou::Random::popGenerator();

	check(returned, "bolt doAttack returns true (headless zap branch)");
	checkEq(100 - enemy->HP, boltDmg,
	        "non-adjacent doAttack dealt the bolt NormalIntRange(12,18), "
	        "not the melee damageRoll");
	check(enemy->buff(kDegradeName) == nullptr,
	      "a non-hero enemy never gets Degrade");
	check(warlock->cooldown() == 1.0f, "zap spends 1f");
}

// ---------------------------------------------------------------------------
// 7. zap against the hero: the Int(2) coin flip prolongs Degrade
// ---------------------------------------------------------------------------

void testZapHeroDegrade() {
	openLevel();
	const auto hero = spd::makeRef<TestHero>();
	hero->pos = 14;  // (6,1)
	hero->HP = 100;
	hero->HT = 100;
	actors::Actor::add(hero);
	testmobs::heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&testmobs::heroProvider);

	const auto warlock = spd::makeRef<mobs::Warlock>();
	warlock->pos = 9;  // (1,1)
	warlock->aggro(hero.get());

	// Find a seed whose coin flip attaches the buff (Int(2) == 0).
	int64_t seed = 1;
	while (seed < 100000) {
		watabou::Random::pushGenerator(seed);
		(void)watabou::Random::Float();  // hit: Float(attackSkill)
		(void)watabou::Random::Float();  // hit: Float(defenseSkill)
		const int32_t flip = watabou::Random::Int(2);
		watabou::Random::popGenerator();
		if (flip == 0) break;
		++seed;
	}
	check(seed < 100000, "found a seed whose Int(2) coin flip is 0");
	if (seed >= 100000) return;

	watabou::Random::pushGenerator(seed);
	const bool returned = warlock->doAttack(hero.get());
	watabou::Random::popGenerator();

	check(returned, "hero bolt doAttack returns true");
	const spd::Ref<buffs::Buff> degrade = hero->buff(kDegradeName);
	check(degrade != nullptr, "Int(2)==0 attaches Degrade to the hero");
	if (degrade != nullptr) {
		check(degrade->cooldown() == buffs::Degrade::DURATION,
		      "Degrade is prolonged for Degrade.DURATION");
		degrade->detach();
	}

	// The other coin flip attaches nothing: replay the next seed with
	// Int(2) == 1.
	int64_t other = seed + 1;
	while (other < 100000) {
		watabou::Random::pushGenerator(other);
		(void)watabou::Random::Float();
		(void)watabou::Random::Float();
		const int32_t flip = watabou::Random::Int(2);
		watabou::Random::popGenerator();
		if (flip == 1) break;
		++other;
	}
	check(other < 100000, "found a seed whose Int(2) coin flip is 1");
	if (other >= 100000) return;

	watabou::Random::pushGenerator(other);
	(void)warlock->doAttack(hero.get());
	watabou::Random::popGenerator();
	check(hero->buff(kDegradeName) == nullptr,
	      "Int(2)==1 leaves the hero without Degrade");
}

// ---------------------------------------------------------------------------
// 8. createLoot: the WARLOCK_HP limited drop
// ---------------------------------------------------------------------------

void testCreateLootHealing() {
	resetWorld();
	const auto warlock = spd::makeRef<mobs::Warlock>();
	int& count = game::Dungeon::LimitedDrops::WARLOCK_HP.count;
	const int saved = count;
	count = 0;

	// A seed whose Int(3) is 0 and whose short-circuited Int(8) is > 0.
	int64_t seed = 1;
	while (seed < 100000) {
		watabou::Random::pushGenerator(seed);
		const int32_t roll3 = watabou::Random::Int(3);
		const int32_t roll8 =
			roll3 == 0 ? watabou::Random::Int(8) : -1;
		watabou::Random::popGenerator();
		if (roll3 == 0 && roll8 > 0) break;
		++seed;
	}
	check(seed < 100000, "found a seed for the WARLOCK_HP healing drop");
	if (seed >= 100000) {
		count = saved;
		return;
	}

	watabou::Random::pushGenerator(seed);
	const spd::Ref<items::Item> loot = warlock->createLoot();
	watabou::Random::popGenerator();

	check(loot != nullptr && loot->isInstanceOf(kPotionOfHealing),
	      "createLoot returns a PotionOfHealing on the limited drop");
	checkEq(count, 1, "createLoot increments WARLOCK_HP.count");
	count = saved;
}

namespace {

// The selection observer must be a plain function pointer, so the scan's
// captured name lives at namespace scope.
const char* g_selectedPotion = nullptr;

void recordPotionSelection(items::Generator::Category, const char* name, int) {
	g_selectedPotion = name;
}

}  // namespace

void testCreateLootCeiling() {
	resetWorld();
	const auto warlock = spd::makeRef<mobs::Warlock>();
	int& count = game::Dungeon::LimitedDrops::WARLOCK_HP.count;
	const int saved = count;
	count = 8;  // Int(8) is in [0,7], so the healing branch can never run

	// Every concrete potion has its own hand-ported TU now; construct one of
	// each so all 11 are in this link. A selection observer reports the class
	// without constructing it, so the scan never aborts on an unported pick.
	const auto experienceProbe =
		spd::makeRef<items::potions::PotionOfExperience>();
	const auto frostProbe = spd::makeRef<items::potions::PotionOfFrost>();
	const auto hasteProbe = spd::makeRef<items::potions::PotionOfHaste>();
	const auto healingProbe = spd::makeRef<items::potions::PotionOfHealing>();
	const auto invisibilityProbe =
		spd::makeRef<items::potions::PotionOfInvisibility>();
	const auto levitationProbe =
		spd::makeRef<items::potions::PotionOfLevitation>();
	const auto liquidFlameProbe =
		spd::makeRef<items::potions::PotionOfLiquidFlame>();
	const auto mindVisionProbe =
		spd::makeRef<items::potions::PotionOfMindVision>();
	const auto paralyticGasProbe =
		spd::makeRef<items::potions::PotionOfParalyticGas>();
	const auto strengthProbe = spd::makeRef<items::potions::PotionOfStrength>();
	const auto toxicGasProbe = spd::makeRef<items::potions::PotionOfToxicGas>();
	(void)experienceProbe;
	(void)frostProbe;
	(void)hasteProbe;
	(void)healingProbe;
	(void)invisibilityProbe;
	(void)levitationProbe;
	(void)liquidFlameProbe;
	(void)mindVisionProbe;
	(void)paralyticGasProbe;
	(void)strengthProbe;
	(void)toxicGasProbe;

	const char* const kLinkedPotions[] = {
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfExperience",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfFrost",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfHaste",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfInvisibility",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLevitation",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfLiquidFlame",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfMindVision",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfParalyticGas",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfStrength",
		"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfToxicGas",
	};
	constexpr int kLinkedPotionCount =
		static_cast<int>(sizeof(kLinkedPotions) / sizeof(kLinkedPotions[0]));

	const char* selected = nullptr;
	items::Generator::setSelectionObserverForTest(&recordPotionSelection);

	// Int(3) != 0 keeps the healing branch's && from drawing Int(8); the first
	// Generator pick is then the item the real call returns.
	int64_t seed = 1;
	const char* expected = nullptr;
	while (seed < 100000) {
		watabou::Random::pushGenerator(seed);
		const int32_t roll3 = watabou::Random::Int(3);
		if (roll3 == 0) {
			watabou::Random::popGenerator();
			++seed;
			continue;
		}
		g_selectedPotion = nullptr;
		(void)items::Generator::randomUsingDefaults(
			items::Generator::Category::POTION);
		watabou::Random::popGenerator();
		selected = g_selectedPotion;
		for (int i = 0; i < kLinkedPotionCount; i++) {
			if (selected != nullptr &&
			    std::strcmp(selected, kLinkedPotions[i]) == 0) {
				expected = kLinkedPotions[i];
				break;
			}
		}
		if (expected != nullptr) break;
		++seed;
	}

	items::Generator::setSelectionObserverForTest(nullptr);
	check(expected != nullptr,
	      "found a seed whose first potion pick is a linked class");
	if (expected == nullptr) {
		count = saved;
		return;
	}

	watabou::Random::pushGenerator(seed);
	const spd::Ref<items::Item> loot = warlock->createLoot();
	watabou::Random::popGenerator();

	check(loot != nullptr && loot->isInstanceOf(expected),
	      "at the counter ceiling createLoot falls through to Generator");
	check(loot == nullptr || !loot->isInstanceOf(kPotionOfHealing),
	      "the ceiling never yields the limited healing drop");
	checkEq(count, 8, "the ceiling leaves WARLOCK_HP.count unchanged");
	count = saved;
}

// ---------------------------------------------------------------------------
// 9. Degrade: identity, icon, fade, reduceLevel, act, hero HT hooks
// ---------------------------------------------------------------------------

void testDegradeBasics() {
	resetWorld();
	const auto degrade = spd::makeRef<buffs::Degrade>();

	check(degrade->type == buffs::Buff::buffType::NEGATIVE,
	      "Degrade is a NEGATIVE buff");
	check(degrade->announced, "Degrade is announced");
	check(degrade->icon() == game::ui::BuffIndicator::DEGRADE,
	      "Degrade's icon is BuffIndicator.DEGRADE");
	checkEq(game::ui::BuffIndicator::DEGRADE, 48, "BuffIndicator.DEGRADE == 48");
	check(std::strcmp(degrade->javaClassName(), kDegradeName) == 0,
	      "Degrade javaClassName");
	check(degrade->isInstanceOf(kDegradeName), "Degrade isInstanceOf itself");
	check(degrade->isInstanceOf(kFlavourBuffName),
	      "Degrade isInstanceOf FlavourBuff");
	check(degrade->isInstanceOf(kBuffName), "Degrade isInstanceOf Buff");
	check(!degrade->isInstanceOf(kWarlockName),
	      "Degrade is not a Warlock");

	const auto ex = spd::makeRef<ExposedDegrade>();
	ex->postpone(5.0f);
	checkBits(ex->iconFadePercent(), (30.0f - 6.0f) / 30.0f,
	          "iconFadePercent = (DURATION - visualcooldown)/DURATION");
}

void testDegradeReduceLevel() {
	// The Java comment's own curve: 1/2/3/4/5/6/7/8/9/10/11/12 become
	// 1/2/3/3/4/4/4/5/5/ 5/ 5/ 6.
	const int32_t levels[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
	const int32_t reduced[] = {1, 2, 3, 3, 4, 4, 4, 5, 5, 5, 5, 6};
	for (int i = 0; i < 12; i++) {
		checkEq(buffs::Degrade::reduceLevel(levels[i]), reduced[i],
		        "reduceLevel matches the documented curve");
	}
	checkEq(buffs::Degrade::reduceLevel(0), 0, "reduceLevel(0) is 0");
	checkEq(buffs::Degrade::reduceLevel(-7), -7,
	        "reduceLevel keeps negative levels");
}

void testDegradeActDetaches() {
	resetWorld();
	const auto ch = spd::makeRef<TestEnemy>();
	const auto degrade = spd::makeRef<buffs::Degrade>();
	check(degrade->attachTo(*ch), "Degrade attaches to a plain char");
	check(ch->buff(kDegradeName) != nullptr, "the char holds Degrade");
	check(degrade->act(), "FlavourBuff::act returns true");
	check(ch->buff(kDegradeName) == nullptr,
	      "act() detaches the expired buff");
}

void testDegradeHeroHooks() {
	resetWorld();
	const auto hero = spd::makeRef<actors::hero::Hero>();
	game::Dungeon::hero = hero;
	game::Dungeon::setHeroCharProvider(&dungeonHeroAsChar);

	hero->lvl = 3;  // HT is still the constructor's 20 here
	const auto degrade = spd::makeRef<buffs::Degrade>();
	check(degrade->attachTo(*hero), "Degrade attaches to the hero");
	checkEq(hero->HT, 30, "attachTo refreshes HT: 20 + 5*(3-1)");

	hero->lvl = 4;
	degrade->detach();
	checkEq(hero->HT, 35, "detach refreshes HT: 20 + 5*(4-1)");

	game::Dungeon::setHeroCharProvider(nullptr);
	game::Dungeon::hero = nullptr;
}

// ---------------------------------------------------------------------------
// 10. Registry round-trips
// ---------------------------------------------------------------------------

void testRegistryRoundTrip() {
	resetWorld();
	// Force both TUs into this link: their registrations live there and
	// nothing else references their symbols at link time.
	const auto warlockProbe = spd::makeRef<mobs::Warlock>();
	const auto degradeProbe = spd::makeRef<buffs::Degrade>();
	(void)warlockProbe;
	(void)degradeProbe;

	spd::Bundlable* const rawMob = spd::newInstance(kWarlockName);
	check(rawMob != nullptr, "Warlock is registered");
	if (rawMob != nullptr) {
		auto* const mob = static_cast<mobs::Mob*>(rawMob);
		check(std::strcmp(mob->javaClassName(), kWarlockName) == 0,
		      "registry built the Warlock");
		mob->maxLvl = 42;
		spd::Bundle parent;
		parent.putBundlable("mob", mob);
		spd::Bundlable* const raw2 = parent.get("mob");
		check(raw2 != nullptr, "Warlock registry name resolves");
		if (raw2 != nullptr) {
			spd::Bundle inner = parent.getBundle("mob");
			raw2->restoreFromBundle(inner);
			checkEq(static_cast<mobs::Mob*>(raw2)->maxLvl, 42,
			        "Warlock bundle field round-trips");
			checkEq(static_cast<mobs::Mob*>(raw2)->HT, 70,
			        "Warlock bundle HT");
		}
	}

	spd::Bundlable* const rawBuff = spd::newInstance(kDegradeName);
	check(rawBuff != nullptr, "Degrade is registered");
	if (rawBuff != nullptr) {
		auto* const buff = static_cast<buffs::Buff*>(rawBuff);
		check(std::strcmp(buff->javaClassName(), kDegradeName) == 0,
		      "registry built the Degrade");
		check(buff->icon() == game::ui::BuffIndicator::DEGRADE,
		      "restored Degrade keeps its icon");
	}
}

// ---------------------------------------------------------------------------
// Fatal case: doAttack(null) refuses (re-exec)
// ---------------------------------------------------------------------------

void caseDoAttackNullEnemy() {
	openLevel();
	const auto warlock = spd::makeRef<mobs::Warlock>();
	warlock->doAttack(nullptr);
}

struct Case {
	const char* name;
	void (*fn)();
};

const Case kCases[] = {
	{"do-attack-null-enemy", caseDoAttackNullEnemy},
};

// -- re-exec plumbing (same shape as tests/mobs/test_shaman.cpp) -------------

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
		// Never rc > 0: Windows aborts can return negative NTSTATUS values.
		const bool died =
			rc != 0 && rc != -1 && rc != kSurvived && rc != kBadCase;
		std::printf("  %-24s -> child exit %d (%s)\n", c.name, rc,
		            died ? "aborted as expected" : "DID NOT ABORT");
		if (!died) ++failures;
	}
	return failures == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1) return runChild(argv[1]);

	testDefaults();
	testDamageRoll();
	testAttackSkillAndDrRoll();
	testCanAttack();
	testDoAttackMelee();
	testDoAttackZap();
	testZapHeroDegrade();
	testCreateLootHealing();
	testCreateLootCeiling();
	testDegradeBasics();
	testDegradeReduceLevel();
	testDegradeActDetaches();
	testDegradeHeroHooks();
	testRegistryRoundTrip();

	const std::string exe = selfExePath();
	if (exe.empty()) {
		std::fprintf(stderr, "FAIL: cannot locate this binary for re-exec\n");
		return 1;
	}
	g_failures += runParent(exe);

	std::printf("%d checks, %d failure(s)\n", g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
