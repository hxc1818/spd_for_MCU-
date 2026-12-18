// Wave 53 lane B: identify with a live hero.
//
// WHAT THIS PINS
//  1. Item::identify(boolean) (Item.java:463-475): a live hero records the
//     item's Class in Catalog and Statistics.itemTypesDiscovered; a dead hero
//     (or identify(false)) records nothing; the known flags are set either way.
//  2. Weapon::identify(boolean) (Weapon.java:272-278): an attached enchantment
//     is recorded too, and identifying reveals a curse's name (cursedKnown
//     flips).
//  3. Armor::identify(boolean) (Armor.java:215-221): the same for an attached
//     glyph.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/AntiEntropy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/curses/Wayward.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace weapon_ns = items::weapon;
namespace weapon_curses = weapon_ns::curses;
namespace melee = weapon_ns::melee;
namespace armor_ns = items::armor;
namespace armor_curses = armor_ns::curses;
namespace heroes = spdn::actors::hero;
namespace journal = spdn::journal;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

// Java's Catalog/Statistics are process-wide statics; start every test from
// the empty state so "seen after identify" really means this call did it.
void resetWorld() {
	spdn::Dungeon::hero = nullptr;
	spdn::actors::Actor::clear();
	journal::Catalog::unload();
	spdn::Statistics::itemTypesDiscovered.clear();
}

spd::Ref<heroes::Hero> installHero(bool alive) {
	const spd::Ref<heroes::Hero> hero = spd::makeRef<heroes::Hero>();
	if (!alive) {
		hero->HP = 0;
	}
	spdn::Dungeon::hero = hero;
	return hero;
}

// ---------------------------------------------------------------------------
// 1. Item::identify
// ---------------------------------------------------------------------------

void testItemIdentifyLiveHero() {
	resetWorld();
	installHero(true);

	items::Item item;
	const spd::Class* const cls = spd::findClass(item.javaClassName());
	check(cls != nullptr, "Item is in the class registry");
	check(!spdn::Statistics::itemTypesDiscovered.contains(cls),
	      "statistics empty before identify");
	check(!item.isIdentified(), "plain item starts unidentified");

	item.identify();

	check(item.levelKnown, "identify sets levelKnown");
	check(item.cursedKnown, "identify sets cursedKnown");
	check(item.isIdentified(), "identify makes the item identified");
	check(spdn::Statistics::itemTypesDiscovered.contains(cls),
	      "a live hero records the item type in Statistics");
}

void testItemIdentifyDeadHero() {
	resetWorld();
	installHero(false);

	items::Item item;
	const spd::Class* const cls = spd::findClass(item.javaClassName());
	item.identify();
	check(item.isIdentified(), "a dead hero still identifies the item");
	check(!spdn::Statistics::itemTypesDiscovered.contains(cls),
	      "a dead hero records nothing (Java's isAlive guard)");
}

void testItemIdentifyNotByHero() {
	resetWorld();
	installHero(true);

	items::Item item;
	const spd::Class* const cls = spd::findClass(item.javaClassName());
	item.identify(false);
	check(item.isIdentified(), "identify(false) still sets the known flags");
	check(!spdn::Statistics::itemTypesDiscovered.contains(cls),
	      "identify(false) records nothing (Java's byHero guard)");
}

// ---------------------------------------------------------------------------
// 2. Weapon::identify with an enchantment
// ---------------------------------------------------------------------------

void testWeaponIdentifyWithEnchantment() {
	resetWorld();
	installHero(true);

	const spd::Ref<melee::Dagger> weapon = spd::makeRef<melee::Dagger>();
	weapon->enchantment = spd::makeRef<weapon_curses::Wayward>();

	const spd::Class* const weaponCls =
		spd::findClass(weapon->javaClassName());
	const spd::Class* const enchantCls =
		spd::findClass(weapon->enchantment->javaClassName());
	check(weaponCls != nullptr, "weapon is in the class registry");
	check(enchantCls != nullptr, "enchantment is in the class registry");
	check(!journal::Catalog::isSeen(enchantCls),
	      "enchantment unseen before identify");
	check(!spdn::Statistics::itemTypesDiscovered.contains(enchantCls),
	      "enchantment not in Statistics before identify");

	const spd::String plainName = weapon->name();
	check(!weapon->isIdentified(), "weapon starts unidentified");

	// Through Item&, so Java's final no-arg identify() delegates to the
	// virtual Weapon::identify(true) under test.
	items::Item& weaponItem = *weapon;
	weaponItem.identify();

	check(weapon->isIdentified(), "weapon identified");
	check(journal::Catalog::isSeen(enchantCls),
	      "a live hero marks the enchantment seen in the Catalog");
	check(spdn::Statistics::itemTypesDiscovered.contains(enchantCls),
	      "a live hero records the enchantment in Statistics");
	check(spdn::Statistics::itemTypesDiscovered.contains(weaponCls),
	      "a live hero records the weapon in Statistics");
	check(weapon->name() != plainName,
	      "identifying reveals the curse enchantment's name");
}

void testWeaponIdentifyNotByHero() {
	resetWorld();
	installHero(true);

	const spd::Ref<melee::Dagger> weapon = spd::makeRef<melee::Dagger>();
	weapon->enchantment = spd::makeRef<weapon_curses::Wayward>();
	const spd::Class* const enchantCls =
		spd::findClass(weapon->enchantment->javaClassName());

	weapon->identify(false);

	check(weapon->isIdentified(), "identify(false) identifies the weapon");
	check(!journal::Catalog::isSeen(enchantCls),
	      "identify(false) leaves the enchantment unseen");
	check(!spdn::Statistics::itemTypesDiscovered.contains(enchantCls),
	      "identify(false) records no enchantment");
}

// ---------------------------------------------------------------------------
// 3. Armor::identify with a glyph
// ---------------------------------------------------------------------------

void testArmorIdentifyWithGlyph() {
	resetWorld();
	installHero(true);

	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	armor->glyph = spd::makeRef<armor_curses::AntiEntropy>();

	const spd::Class* const armorCls =
		spd::findClass(armor->javaClassName());
	const spd::Class* const glyphCls =
		spd::findClass(armor->glyph->javaClassName());
	check(armorCls != nullptr, "armor is in the class registry");
	check(glyphCls != nullptr, "glyph is in the class registry");
	check(!journal::Catalog::isSeen(glyphCls),
	      "glyph unseen before identify");

	const spd::String plainName = armor->name();
	check(!armor->isIdentified(), "armor starts unidentified");

	// Through Item&, so Java's final no-arg identify() delegates to the
	// virtual Armor::identify(true) under test.
	items::Item& armorItem = *armor;
	armorItem.identify();

	check(armor->isIdentified(), "armor identified");
	check(journal::Catalog::isSeen(glyphCls),
	      "a live hero marks the glyph seen in the Catalog");
	check(spdn::Statistics::itemTypesDiscovered.contains(glyphCls),
	      "a live hero records the glyph in Statistics");
	check(spdn::Statistics::itemTypesDiscovered.contains(armorCls),
	      "a live hero records the armor in Statistics");
	check(armor->name() != plainName,
	      "identifying reveals the curse glyph's name");
}

void testArmorIdentifyDeadHero() {
	resetWorld();
	installHero(false);

	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	armor->glyph = spd::makeRef<armor_curses::AntiEntropy>();
	const spd::Class* const glyphCls =
		spd::findClass(armor->glyph->javaClassName());

	static_cast<items::Item&>(*armor).identify();

	check(armor->isIdentified(), "a dead hero still identifies the armor");
	check(!journal::Catalog::isSeen(glyphCls),
	      "a dead hero leaves the glyph unseen");
	check(!spdn::Statistics::itemTypesDiscovered.contains(glyphCls),
	      "a dead hero records no glyph");
}

}  // namespace

int main() {
	testItemIdentifyLiveHero();
	testItemIdentifyDeadHero();
	testItemIdentifyNotByHero();
	testWeaponIdentifyWithEnchantment();
	testWeaponIdentifyNotByHero();
	testArmorIdentifyWithGlyph();
	testArmorIdentifyDeadHero();

	spdn::Dungeon::hero = nullptr;

	if (g_failures == 0) {
		std::printf("test_wave53_identify: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave53_identify: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
