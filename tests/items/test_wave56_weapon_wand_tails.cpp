// Wave 56 lane B tests: Weapon's random/enchant/true-upgrade tails, the
// Enchantment content factories, a Wand buffedLvl tail and Char::die's Chasm
// cause token.
//
// WHAT THIS PINS, and why each check would fail if the port drifted:
//  1. Weapon::random() with a fixed seed: the +2 level roll (two draws), the
//     separate sub-generator for the enchant roll (pushed from Random.Long and
//     popped again), and a plain effect roll that leaves no enchantment and no
//     curse. The expected numbers come from OpenJDK's LCG + MX3 scramble, so
//     they are the Java oracle's, not this port's.
//  2. The Enchantment content factories: a table with every entry but one
//     ignored returns exactly that entry, through the class registry (the same
//     Reflection.newInstance path a save uses).
//  3. Weapon::enchant(): a non-curse clears curseInfusionBonus, a curse keeps
//     it; and upgrade(true) with an existing enchantment keeps it while still
//     upgrading, upgrade(false) loses a harden buff at +10 deterministically,
//     removes a curse on a fixed seed, and repairs a Crystal enchant.
//  4. Wand::buffedLvl(): ScrollEmpower adds 2, and MagicCharge's own level is
//     the floor.
//  5. Char::die(): a Chasm cause skips sprite.die() and the chasm fall, a
//     non-Chasm cause runs both, damage() forwards its source, and
//     Chasm::mobFall() carries the cause into Mob::die() while still starting
//     the explicit fall.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "compat/java_random.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ScrollEmpower.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Rat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wayward.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Blazing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Chilling.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Kinetic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Shocking.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Venomous.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/Chasm.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatSprite.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/utils/Random.h"

namespace {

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

}  // namespace

// ---------------------------------------------------------------------------
// Test doubles, inside the real namespaces. Every name carries a test-only
// Wave56 prefix so nothing can collide with a production class.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {

// A bare Char that records the cause visible inside its die() override.
class Wave56TestChar : public Char {
public:
	std::string causeSeen;

	bool act() override { return false; }

	const char* javaClassName() const override {
		return "com.spdtest.wave56.TestChar";
	}

	void die() override {
		const DamageSource* const cause = deathCause();
		causeSeen = cause != nullptr ? cause->className : "";
		Char::die();
	}
};

namespace sprites {

// A mob sprite whose die() is observable.
class Wave56RecordingRatSprite : public RatSprite {
public:
	int dieCalls = 0;

	void die() override {
		++dieCalls;
		RatSprite::die();
	}
};

}  // namespace sprites

}  // namespace actors

namespace levels {

// The smallest concrete Level (Level is abstract in Java too).
class Wave56TestLevel : public Level {
public:
	int mobLimit() const override { return 20; }
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.wave56.TestLevel";
	}
};

}  // namespace levels

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;
namespace items = spdn::items;
namespace levels = spdn::levels;
namespace mobs = actors::mobs;
namespace sprites = actors::sprites;
namespace watabou = spd::game::com::watabou::utils;
namespace noosa = spd::game::com::watabou::noosa;

using actors::Char;

const char* const kChasmName =
	"com.shatteredpixel.shatteredpixeldungeon.levels.features.Chasm";
const char* const kChillingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
	"Chilling";
const char* const kWaywardName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wayward";
const char* const kScrollEmpowerName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.ScrollEmpower";
const char* const kMagicChargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfMagicMissile$MagicCharge";

// Every test starts from a blank world.
void resetWorld() {
	actors::Actor::clear();
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::setHeroCharProvider(nullptr);
	watabou::Random::resetGenerators();
}

// w x h fully open floor, every flag map rebuilt.
void makeOpen(levels::Level& level, int w, int h) {
	level.setSize(w, h);
	for (int i = 0; i < w * h; ++i) {
		level.map[static_cast<size_t>(i)] = levels::Terrain::EMPTY;
	}
	level.buildFlagMaps();
}

// ---------------------------------------------------------------------------
// 1. Weapon::random() with a fixed seed.
//
// Seed 21 replayed on OpenJDK's LCG (with the MX3 seed scramble) gives
// n = 2 and effect roll 0.345434189 -- a plain roll (0.3 <= roll < 0.9).
// ---------------------------------------------------------------------------
void testWeaponRandomRoll() {
	resetWorld();

	const int64_t seed = 21;
	const spd::Ref<items::weapon::melee::WornShortsword> weapon =
		spd::makeRef<items::weapon::melee::WornShortsword>();

	watabou::Random::pushGenerator(seed);
	weapon->random();
	// random() pushed its own generator for the enchant roll and popped it.
	checkEq(static_cast<long long>(watabou::Random::generatorDepth()), 2,
	        "Weapon::random() balances its generator push/pop");
	watabou::Random::popGenerator();

	// The same draw order on the reference RNG (OpenJDK LCG + MX3 scramble).
	spd::compat::JavaRandom rng(watabou::Random::scrambleSeed(seed));
	int expectedLevel = 0;
	if (rng.nextInt(4) == 0) {
		++expectedLevel;
		if (rng.nextInt(5) == 0) {
			++expectedLevel;
		}
	}
	const int64_t subSeed = rng.nextLong();
	spd::compat::JavaRandom sub(watabou::Random::scrambleSeed(subSeed));
	const float effectRoll = sub.nextFloat();

	checkEq(expectedLevel, 2, "seed 21 pins the +2 level roll");
	check(effectRoll >= 0.3f && effectRoll < 0.9f,
	      "seed 21 pins a plain effect roll (no curse, no enchant)");
	checkEq(weapon->level(), 2, "Weapon::random() applies the level roll");
	check(weapon->enchantment == nullptr,
	      "a plain effect roll leaves no enchantment");
	check(!weapon->cursed, "a plain effect roll is not cursed");
}

// ---------------------------------------------------------------------------
// 2. The Enchantment content factories.
// ---------------------------------------------------------------------------
void testEnchantmentFactories() {
	// Anchor the content classes this test instantiates: a static archive
	// only links a translation unit that something references, and its
	// SPD_REGISTER_CLASS initializer is what the registry factory needs.
	(void)spd::makeRef<items::weapon::enchantments::Blazing>();
	(void)spd::makeRef<items::weapon::enchantments::Chilling>();
	(void)spd::makeRef<items::weapon::enchantments::Kinetic>();
	(void)spd::makeRef<items::weapon::enchantments::Shocking>();
	(void)spd::makeRef<items::weapon::enchantments::Venomous>();
	(void)spd::makeRef<items::weapon::curses::Wayward>();

	namespace weapon = items::weapon;

	// Every common entry but Chilling ignored -> exactly Chilling.
	const std::vector<const char*> keepChilling = {
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Blazing",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Kinetic",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Shocking",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments."
		"Venomous"};
	const spd::Ref<weapon::Weapon::Enchantment> chilling =
		weapon::Weapon::Enchantment::randomCommon(keepChilling);
	check(chilling != nullptr, "randomCommon returns an instance");
	if (chilling != nullptr) {
		check(std::strcmp(chilling->javaClassName(), kChillingName) == 0,
		      "randomCommon honours the ignore list");
	}

	// Same for the curse table: every curse but Wayward ignored.
	const std::vector<const char*> keepWayward = {
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Annoying",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Displacing",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Dazzling",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Explosive",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Friendly",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Polarized",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Pressurized",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Sacrificial",
		"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses."
		"Wondrous"};
	const spd::Ref<weapon::Weapon::Enchantment> curse =
		weapon::Weapon::Enchantment::randomCurse(keepWayward);
	check(curse != nullptr, "randomCurse returns an instance");
	if (curse != nullptr) {
		check(std::strcmp(curse->javaClassName(), kWaywardName) == 0,
		      "randomCurse honours the ignore list");
		check(curse->curse(), "the Wayward curse answers curse()");
	}

	// A null ignore entry is Java's varargs null Class: it removes nothing.
	const spd::Ref<weapon::Weapon::Enchantment> withNull =
		weapon::Weapon::Enchantment::randomCommon(
			{nullptr, keepChilling[0], keepChilling[1], keepChilling[2],
			 keepChilling[3]});
	check(withNull != nullptr && std::strcmp(withNull->javaClassName(),
	                                        kChillingName) == 0,
	      "a null ignore entry removes nothing");
}

// ---------------------------------------------------------------------------
// 3. enchant() and the upgrade() tails.
// ---------------------------------------------------------------------------
void testEnchantAndUpgradeTails() {
	resetWorld();

	namespace weapon = items::weapon;
	const spd::Ref<weapon::melee::WornShortsword> w =
		spd::makeRef<weapon::melee::WornShortsword>();
	const spd::Ref<weapon::enchantments::Chilling> chilling =
		spd::makeRef<weapon::enchantments::Chilling>();

	w->curseInfusionBonus = true;
	w->enchant(chilling);
	check(w->enchantment == chilling, "enchant() stores the enchantment");
	check(!w->curseInfusionBonus,
	      "a non-curse enchant clears curseInfusionBonus");

	// upgrade(true) with an existing enchantment keeps it and upgrades.
	const int lvlBefore = w->level();
	w->upgrade(true);
	check(w->enchantment == chilling,
	      "upgrade(true) keeps an existing enchantment");
	checkEq(w->level(), lvlBefore + 1, "upgrade(true) still upgrades the level");

	// upgrade(false) loses a harden buff at +10 deterministically
	// (Random.Float(10) < 2^(10-6) = 16 always holds).
	w->level(10);
	w->enchantHardened = true;
	w->upgrade(false);
	check(!w->enchantHardened, "the harden buff is always lost at +10");

	// upgrade(false) removes a curse on the fixed seed 1 (Int(3) == 0).
	const spd::Ref<weapon::curses::Wayward> wayward =
		spd::makeRef<weapon::curses::Wayward>();
	const spd::Ref<weapon::Weapon::Enchantment> curseRef = wayward;
	w->curseInfusionBonus = true;
	w->enchant(curseRef);
	check(w->curseInfusionBonus,
	      "a curse enchant keeps curseInfusionBonus");
	check(w->hasCurseEnchant(), "hasCurseEnchant() sees the curse");

	w->level(0);
	// Replay only, so the check does not consume the draw upgrade() needs.
	spd::compat::JavaRandom curseRng(watabou::Random::scrambleSeed(1));
	checkEq(curseRng.nextInt(3), 0, "seed 1 pins Int(3) == 0");
	watabou::Random::pushGenerator(1);
	w->upgrade(false);
	watabou::Random::popGenerator();
	check(w->enchantment == nullptr,
	      "upgrade(false) removes the curse when Int(3) == 0");

	// upgrade(false) repairs a Crystal enchant (no loss branch below +4).
	const spd::Ref<weapon::enchantments::Crystal> crystal =
		spd::makeRef<weapon::enchantments::Crystal>();
	crystal->durability = 1.0f;
	crystal->visualDurability = 1.0f;
	w->level(0);
	w->enchant(crystal);
	w->upgrade(false);
	check(crystal->durability > 1.0f,
	      "upgrade(false) repairs a Crystal enchant");
}

// ---------------------------------------------------------------------------
// 4. Wand::buffedLvl()'s target-buff tail.
// ---------------------------------------------------------------------------
void testWandBuffedLvlTail() {
	resetWorld();

	const spd::Ref<actors::Wave56TestChar> ch =
		spd::makeRef<actors::Wave56TestChar>();
	const spd::Ref<items::wands::Wand> wand =
		spd::makeRef<items::wands::Wand>();
	wand->charger = spd::makeRef<items::wands::Wand::Charger>(*wand);
	wand->charger->target = ch.get();

	const int base = wand->buffedLvl();

	buffs::Buff::affect<buffs::ScrollEmpower>(ch, kScrollEmpowerName);
	checkEq(wand->buffedLvl(), base + 2, "ScrollEmpower adds 2 buffed levels");

	// MagicCharge's level is the floor once it is higher.
	const spd::Ref<items::wands::WandOfMagicMissile::MagicCharge> charge =
		buffs::Buff::affect<items::wands::WandOfMagicMissile::MagicCharge>(
			ch, kMagicChargeName);
	charge->setup(*wand);  // level_ = the +2 buffed level
	ch->remove(kScrollEmpowerName);
	checkEq(wand->buffedLvl(), base + 2,
	        "MagicCharge's level is the buffed-level floor");
}

// ---------------------------------------------------------------------------
// 5. Char::die()'s Chasm cause token.
// ---------------------------------------------------------------------------
void testChasmCauseDeath() {
	resetWorld();

	const spd::Ref<levels::Wave56TestLevel> level =
		spd::makeRef<levels::Wave56TestLevel>();
	makeOpen(*level, 9, 9);
	spdn::Dungeon::level = level;

	const int chasmCell = 27;
	level->map[static_cast<size_t>(chasmCell)] = levels::Terrain::CHASM;

	// --- a Chasm cause: no sprite death, no fall -------------------------
	{
		const spd::Ref<noosa::Group> parent = spd::makeRef<noosa::Group>();
		const spd::Ref<sprites::Wave56RecordingRatSprite> sprite =
			spd::makeRef<sprites::Wave56RecordingRatSprite>();
		parent->add(sprite);

		const spd::Ref<actors::Wave56TestChar> ch =
			spd::makeRef<actors::Wave56TestChar>();
		ch->pos = chasmCell;
		ch->sprite = sprite.get();
		sprite->ch = ch.get();

		// The token overload is hidden by the subclass's die() override,
		// exactly like Mob's; the Char base is the Java-typed call.
		static_cast<Char&>(*ch).die(Char::DamageSource(kChasmName));

		checkEq(sprite->dieCalls, 0, "a Chasm cause skips sprite.die()");
		check(sprite->angularSpeed == 0.0f,
		      "a Chasm cause skips the chasm fall");
		check(ch->causeSeen == kChasmName,
		      "the die() override sees the Chasm cause");
		check(ch->deathCause() == nullptr,
		      "the cause token is restored after die()");
	}

	// --- a non-Chasm cause: sprite death + fall --------------------------
	{
		const spd::Ref<noosa::Group> parent = spd::makeRef<noosa::Group>();
		const spd::Ref<sprites::Wave56RecordingRatSprite> sprite =
			spd::makeRef<sprites::Wave56RecordingRatSprite>();
		parent->add(sprite);

		const spd::Ref<actors::Wave56TestChar> ch =
			spd::makeRef<actors::Wave56TestChar>();
		ch->pos = chasmCell;
		ch->sprite = sprite.get();
		sprite->ch = ch.get();

		static_cast<Char&>(*ch).die(
			Char::DamageSource("com.spdtest.wave56.Other"));

		checkEq(sprite->dieCalls, 1, "a non-Chasm cause plays sprite.die()");
		check(sprite->angularSpeed != 0.0f,
		      "dying on a chasm cell still starts the fall");
		check(ch->causeSeen == "com.spdtest.wave56.Other",
		      "the override sees the non-Chasm cause");
	}

	// --- damage() forwards its source to die() --------------------------
	{
		const spd::Ref<noosa::Group> parent = spd::makeRef<noosa::Group>();
		const spd::Ref<sprites::Wave56RecordingRatSprite> sprite =
			spd::makeRef<sprites::Wave56RecordingRatSprite>();
		parent->add(sprite);

		const spd::Ref<actors::Wave56TestChar> ch =
			spd::makeRef<actors::Wave56TestChar>();
		ch->pos = chasmCell;
		ch->HP = 1;
		ch->HT = 10;
		ch->sprite = sprite.get();
		sprite->ch = ch.get();

		ch->damage(5, Char::DamageSource(kChasmName));

		checkEq(ch->HP, 0, "the Chasm-sourced damage kills");
		checkEq(sprite->dieCalls, 0,
		        "damage() forwards its Chasm cause to die()");
		check(sprite->angularSpeed == 0.0f,
		      "the damage() path also skips the fall");
	}

	// --- Chasm::mobFall carries the cause, then falls explicitly --------
	{
		const spd::Ref<noosa::Group> parent = spd::makeRef<noosa::Group>();
		const spd::Ref<sprites::Wave56RecordingRatSprite> sprite =
			spd::makeRef<sprites::Wave56RecordingRatSprite>();
		parent->add(sprite);

		const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
		rat->pos = 10;
		rat->HP = rat->HT = 1;
		rat->EXP = 4;
		rat->alignment = Char::Alignment::ALLY;
		level->mobs.add(rat);
		actors::Actor::add(rat);
		// Mob::sprite() hides Char's field; the base is the Java-typed access.
		static_cast<Char&>(*rat).sprite = sprite.get();
		sprite->ch = rat.get();

		levels::features::Chasm::mobFall(rat);

		checkEq(sprite->dieCalls, 0,
		        "Chasm::mobFall carries the Chasm cause into Mob::die()");
		check(sprite->angularSpeed != 0.0f,
		      "Chasm::mobFall still starts the explicit fall");
		checkEq(rat->EXP, 2,
		        "a Chasm death halves the mob's EXP (Mob.java:1025-1029)");
	}

	// --- the same death without a Chasm cause keeps EXP ------------------
	{
		const spd::Ref<mobs::Rat> rat = spd::makeRef<mobs::Rat>();
		rat->pos = 11;
		rat->HP = rat->HT = 1;
		rat->EXP = 4;
		rat->alignment = Char::Alignment::ALLY;
		level->mobs.add(rat);
		actors::Actor::add(rat);

		static_cast<Char&>(*rat).die(
			Char::DamageSource("com.spdtest.wave56.Other"));

		checkEq(rat->EXP, 4, "a non-Chasm mob death keeps EXP");
	}
}

}  // namespace

int main() {
	testWeaponRandomRoll();
	testEnchantmentFactories();
	testEnchantAndUpgradeTails();
	testWandBuffedLvlTail();
	testChasmCauseDeath();

	if (g_failures == 0) {
		std::printf("test_wave56_weapon_wand_tails: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr,
	             "test_wave56_weapon_wand_tails: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
