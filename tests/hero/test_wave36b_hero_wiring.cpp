// Wave 36B wiring tests for Hero/Belongings/HeroClass.
//
// WHAT THIS PINS (the wiring this wave added on top of the earlier ports)
//  1. Hero::updateHT reads the real RingOfMight multiplier and the
//     ElixirOfMight::HTBoost buff (both were loud refusals before).
//  2. Hero::STR reads AdrenalineSurge's boost (plus RingOfMight's bonus).
//  3. Hero::bonusTalentPoints answers from PotionOfDivineInspiration's
//     DivineInspirationTracker instead of refusing.
//  4. Hero::preview fills GamesInProgress::Info (the reduced Bundle overload
//     is the port-only fatal path and is left alone).
//  5. HeroClass::armorAbilities returns the three concrete abilities for all
//     six classes.
//  6. Belongings stores/restores the Backpack (Bag's save block is ported) and
//     the Backpack is registered as a Bundlable.
//  7. Hero::checkVisibleMobs runs on a level with no mobs/blob landmarks.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "HeroFixture.h"
#include "TestLevel.h"
#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GamesInProgress.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AdrenalineSurge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/ArmorAbility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/ElixirOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/PotionOfDivineInspiration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/RingOfMight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace hero = actors::hero;
namespace items = game::items;

using actors::Char;
using buffs::Buff;
using hero::Hero;
using hero::HeroClass;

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

void checkNear(float got, float want, const char* what) {
	++g_checks;
	if (std::fabs(got - want) > 1e-6f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// 1. updateHT: base formula, then the RingOfMight multiplier and the
// ElixirOfMight HTBoost buff.
void testUpdateHT() {
	Hero h;
	h.lvl = 5;
	h.HTBoost = 3;
	h.updateHT(false);
	// 20 + 5*(5-1) + 3, no ring, no elixir.
	checkEq(h.HT, 43, "updateHT base formula");

	// The ring's static multiplier is the real formula: 1.05^bonus.
	checkNear(items::rings::RingOfMight::HTMultiplier(0), 1.0f,
	          "RingOfMight HTMultiplier(0)");
	checkNear(items::rings::RingOfMight::HTMultiplier(2), 1.1025f,
	          "RingOfMight HTMultiplier(2)");
	checkEq(items::rings::RingOfMight::strengthBonus(2), 2,
	        "RingOfMight strengthBonus(2)");

	// HTBoost adds round(left * boost(15 + 5*lvl) / 5): with left=5 and
	// lvl=5, boost(40) = 6, so 6 HP.
	const spd::Ref<Hero> owned = spd::makeRef<Hero>();
	owned->lvl = 5;
	const spd::Ref<items::potions::elixirs::ElixirOfMight::HTBoost> boost =
		Buff::affect<items::potions::elixirs::ElixirOfMight::HTBoost>(
			owned,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs."
			"ElixirOfMight$HTBoost");
	boost->reset();
	owned->updateHT(false);
	checkEq(owned->HT, 20 + 5 * 4 + 6, "updateHT with ElixirOfMight HTBoost");
}

// 2. STR: the ring bonus is 0 with no ring buff, and AdrenalineSurge adds its
// boost.
void testStr() {
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	checkEq(h->STR(), 10, "STR with no gear/buffs");

	Buff::affect<buffs::AdrenalineSurge>(
		h, "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		   "AdrenalineSurge")
		->reset(2, 10.0f);
	checkEq(h->STR(), 12, "STR with AdrenalineSurge boost 2");
}

// 3. bonusTalentPoints: the Divine Inspiration tracker boosts a tier by 2.
void testBonusTalentPoints() {
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	h->lvl = 1;
	checkEq(h->bonusTalentPoints(1), 0, "bonusTalentPoints without tracker");

	const spd::Ref<
		items::potions::exotic::PotionOfDivineInspiration::
			DivineInspirationTracker>
		tracker = Buff::affect<
			items::potions::exotic::PotionOfDivineInspiration::
				DivineInspirationTracker>(
			h,
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic."
			"PotionOfDivineInspiration$DivineInspirationTracker");
	tracker->setBoosted(1);
	checkEq(h->bonusTalentPoints(1), 2, "bonusTalentPoints boosted tier 1");
	checkEq(h->bonusTalentPoints(2), 0,
	        "bonusTalentPoints unboosted tier 2");

	// talentPointsAvailable adds the bonus to the tier's budget: tier 1 at
	// level 1 has 1 point (1 + lvl - threshold) plus the 2 bonus.
	h->talents.add(spd::LinkedHashMap<hero::Talent, int32_t>());
	checkEq(h->talentPointsAvailable(1), 3,
	        "talentPointsAvailable includes the Divine Inspiration bonus");
}

// 4. preview fills the Info struct from the same save keys Hero writes.
void testPreview() {
	spd::Bundle b;
	b.putInt("lvl", 7);
	b.putInt("STR", 13);
	b.putInt("STR_BONUS", 2);
	b.putInt("exp", 42);
	b.putInt("HP", 30);
	b.putInt("HT", 40);
	b.putInt("SHLD", 5);
	b.putEnum("class", hero::HERO_CLASS_NAMES,
	          static_cast<int>(HeroClass::MAGE));
	b.putEnum("subClass", hero::HERO_SUB_CLASS_NAMES,
	          static_cast<int>(hero::HeroSubClass::BATTLEMAGE));

	game::GamesInProgress::Info info;
	Hero::preview(info, b);
	checkEq(info.level, 7, "preview level");
	checkEq(info.str, 13, "preview str");
	checkEq(info.strBonus, 2, "preview strBonus");
	checkEq(info.exp, 42, "preview exp");
	checkEq(info.hp, 30, "preview hp");
	checkEq(info.ht, 40, "preview ht");
	checkEq(info.shld, 5, "preview shld");
	check(info.heroClass.has_value() &&
	          *info.heroClass == HeroClass::MAGE,
	      "preview heroClass");
	check(info.subClass.has_value() &&
	          *info.subClass == hero::HeroSubClass::BATTLEMAGE,
	      "preview subClass");
	checkEq(info.armorTier, 0, "preview armorTier without armor");
}

// 5. Every class has its three concrete armor abilities.
void testArmorAbilities() {
	for (int i = 0; i < hero::HERO_CLASS_COUNT; ++i) {
		const HeroClass c = static_cast<HeroClass>(i);
		const auto list = hero::armorAbilities(c);
		checkEq(static_cast<long long>(list.size()), 3,
		        "armorAbilities size");
		for (const spd::Ref<hero::abilities::ArmorAbility>& a : list) {
			check(a != nullptr, "armorAbilities entry non-null");
		}
	}
	check(std::strcmp(hero::armorAbilities(HeroClass::WARRIOR)[0]
	                      ->javaClassName(),
	                  "com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	                  "abilities.warrior.HeroicLeap") == 0,
	      "Warrior ability 0 is HeroicLeap");
}

// 6. The backpack round-trips through Belongings' save block, and the
// registry can rebuild Belongings$Backpack by its Java name.
void testBelongingsBackpack() {
	const spd::Ref<Hero> h = spd::makeRef<Hero>();
	h->belongings.backpack.items.add(
		spd::makeRef<items::weapon::melee::Dagger>());

	spd::Bundle b;
	h->belongings.storeInBundle(b);

	const spd::Ref<Hero> h2 = spd::makeRef<Hero>();
	h2->belongings.restoreFromBundle(b);
	checkEq(h2->belongings.backpack.items.size(), 1,
	        "backpack item count after round-trip");
	check(h2->belongings.backpack.items.get(0)->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee."
	          "Dagger"),
	      "backpack item class after round-trip");

	spd::Class* const cls = spd::findClass(
		"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$"
		"Backpack");
	check(cls != nullptr, "Backpack is registered");
}

// 7. checkVisibleMobs on an empty level: no abort, empty visible list.
void testCheckVisibleMobs() {
	testhero::resetWorld();
	const spd::Ref<testhero::TestLevel> level = testhero::makeOpenLevel(8, 8);

	Hero h;
	h.pos = 27;
	h.fieldOfView = level->heroFOV;
	h.checkVisibleMobs();
	checkEq(h.visibleEnemies(), 0,
	        "checkVisibleMobs leaves an empty visible list");
}

}  // namespace

int main() {
	testUpdateHT();
	testStr();
	testBonusTalentPoints();
	testPreview();
	testArmorAbilities();
	testBelongingsBackpack();
	testCheckVisibleMobs();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d/%d checks failed\n", g_failures, g_checks);
		return 1;
	}
	std::printf("all %d checks passed\n", g_checks);
	return 0;
}
