// Wave 54 lane B: collect / enchant / setKnown / bag restore / vault.
//
// WHAT THIS PINS
//  1. Item::collect (Item.java:206-280): with a live hero an identified item is
//     recorded in Catalog and Statistics, a dead hero records nothing, an
//     unidentified item records nothing, and the stackable merge branch still
//     merges and records.
//  2. Weapon::collect (Weapon.java:258-269) and Armor::collect (:201-212): the
//     attached enchantment / glyph is recorded once the item is identified.
//  3. Weapon::enchant (Weapon.java:454-464): the enchantment is recorded only
//     when the weapon is identified, the hero is alive and the weapon is in the
//     hero's belongings; a non-cursing enchant clears curseInfusionBonus.
//  4. Potion::setKnown / Scroll::setKnown (Potion.java:353-365,
//     Scroll.java:215-227): the class is recorded with a live hero, the
//     known flag flips, and a dead hero records nothing.
//  5. Bag::restoreFromBundle (Bag.java:163-180): a save round trip rebuilds the
//     contents through collect(this), and an item a full bag cannot hold is
//     force-added (Java's post-update fallback).
//  6. EscapeCrystal's vault belongings path (EscapeCrystal.java:311-356):
//     storeHeroBelongings stashes the hero's items/gold/energy and empties
//     them, restoreHeroBelongings puts them back.
//
// No gtest, no exceptions, no RTTI: plain checks and a nonzero exit on failure.

#include <cstdint>
#include <cstdio>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/AntiEntropy.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfHealing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfStrength.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/EscapeCrystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Projecting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/Dagger.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace heroes = actors::hero;
namespace items = spdn::items;
namespace bags = items::bags;
namespace armor_ns = items::armor;
namespace potions = items::potions;
namespace scrolls = items::scrolls;
namespace weapon_ns = items::weapon;
namespace enchantments = weapon_ns::enchantments;
namespace melee = weapon_ns::melee;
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

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
		++g_failures;
	}
}

// A full class reset: Catalog/Statistics are process-wide statics, so "seen
// after collect" must be caused by the call under test, not an earlier case.
void resetWorld() {
	spdn::Dungeon::hero = nullptr;
	spdn::Dungeon::level = nullptr;
	spdn::Dungeon::depth = 1;
	spdn::Dungeon::quickslot.reset();
	actors::Actor::clear();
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

const spd::Class* classOf(const spd::Bundlable& object) {
	return spd::findClass(object.javaClassName());
}

bool statsHas(const spd::Class* cls) {
	return cls != nullptr &&
	       spdn::Statistics::itemTypesDiscovered.contains(cls);
}

// The bag sorts on insertion (Generator order), so tests look items up by
// their Java class name instead of by index.
spd::Ref<items::Item> findItem(bags::Bag& bag, const char* javaClassName) {
	for (const spd::Ref<items::Item>& item : bag.items) {
		if (item->isInstanceOf(javaClassName)) {
			return item;
		}
	}
	return nullptr;
}

const char* const kDaggerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";
const char* const kGoldName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Gold";
const char* const kBagName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";

// A concrete bag with a one-item capacity: restoring two items proves the
// force-add fallback.
class TinyBag : public bags::Bag {
public:
	int32_t capacity() override { return 1; }
};

// ---------------------------------------------------------------------------
// 1. Item::collect
// ---------------------------------------------------------------------------

void testItemCollectLiveHero() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero(true);

	const spd::Ref<melee::Dagger> item = spd::makeRef<melee::Dagger>();
	item->levelKnown = true;
	item->cursedKnown = true;
	const spd::Class* const cls = classOf(*item);
	check(cls != nullptr, "Dagger is in the class registry");
	check(!journal::Catalog::isSeen(cls), "Dagger unseen before collect");
	check(!statsHas(cls), "Dagger not in Statistics before collect");

	check(item->collect(&hero->belongings.backpack), "collect succeeds");
	check(hero->belongings.backpack.items.size() == 1, "item in backpack");
	check(journal::Catalog::isSeen(cls), "live hero marks Dagger seen");
	check(statsHas(cls), "live hero records Dagger in Statistics");
}

void testItemCollectDeadHero() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero(false);

	const spd::Ref<melee::Dagger> item = spd::makeRef<melee::Dagger>();
	item->levelKnown = true;
	item->cursedKnown = true;
	const spd::Class* const cls = classOf(*item);

	check(item->collect(&hero->belongings.backpack),
	      "a dead hero still collects the item");
	check(!journal::Catalog::isSeen(cls), "dead hero records no Catalog");
	check(!statsHas(cls), "dead hero records no Statistics");
}

void testItemCollectUnidentified() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero(true);

	const spd::Ref<melee::Dagger> item = spd::makeRef<melee::Dagger>();
	const spd::Class* const cls = classOf(*item);
	check(!item->isIdentified(), "Dagger starts unidentified");

	check(item->collect(&hero->belongings.backpack), "collect succeeds");
	check(!journal::Catalog::isSeen(cls),
	      "unidentified item is not recorded in the Catalog");
	check(!statsHas(cls), "unidentified item is not in Statistics");
}

void testStackableMerge() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero(true);

	const spd::Ref<items::Gold> first = spd::makeRef<items::Gold>();
	first->quantity(5);
	check(first->collect(&hero->belongings.backpack), "first stack collects");

	const spd::Ref<items::Gold> second = spd::makeRef<items::Gold>();
	second->quantity(3);
	check(second->collect(&hero->belongings.backpack),
	      "similar stack merges instead of adding");
	checkEq(hero->belongings.backpack.items.size(), 1,
	        "the merge leaves one stack");
	checkEq(hero->belongings.backpack.items.get(0)->quantity(), 8,
	        "merged quantity is 5 + 3");
	checkEq(second->quantity(), 0, "the merged-away stack is emptied");
}

// ---------------------------------------------------------------------------
// 2. Weapon::collect / Armor::collect
// ---------------------------------------------------------------------------

void testWeaponCollect() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero(true);

	const spd::Ref<melee::Dagger> weapon = spd::makeRef<melee::Dagger>();
	weapon->levelKnown = true;
	weapon->cursedKnown = true;
	weapon->enchantment = spd::makeRef<enchantments::Projecting>();

	const spd::Class* const weaponCls = classOf(*weapon);
	const spd::Class* const enchCls = classOf(*weapon->enchantment);
	check(enchCls != nullptr, "Projecting is in the class registry");
	check(!journal::Catalog::isSeen(enchCls), "enchantment unseen before");

	check(weapon->collect(&hero->belongings.backpack),
	      "weapon collect succeeds");
	check(journal::Catalog::isSeen(weaponCls), "weapon recorded");
	check(journal::Catalog::isSeen(enchCls), "enchantment recorded");
	check(statsHas(enchCls), "enchantment in Statistics");
}

void testArmorCollect() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero(true);

	const spd::Ref<armor_ns::ClothArmor> armor =
		spd::makeRef<armor_ns::ClothArmor>();
	armor->levelKnown = true;
	armor->cursedKnown = true;
	armor->glyph = spd::makeRef<armor_ns::curses::AntiEntropy>();

	const spd::Class* const armorCls = classOf(*armor);
	const spd::Class* const glyphCls = classOf(*armor->glyph);
	check(glyphCls != nullptr, "AntiEntropy is in the class registry");
	check(!journal::Catalog::isSeen(glyphCls), "glyph unseen before");

	check(armor->collect(&hero->belongings.backpack),
	      "armor collect succeeds");
	check(journal::Catalog::isSeen(armorCls), "armor recorded");
	check(journal::Catalog::isSeen(glyphCls), "glyph recorded");
	check(statsHas(glyphCls), "glyph in Statistics");
}

// ---------------------------------------------------------------------------
// 3. Weapon::enchant
// ---------------------------------------------------------------------------

void testEnchantRecords() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero(true);

	const spd::Ref<melee::Dagger> weapon = spd::makeRef<melee::Dagger>();
	weapon->levelKnown = true;
	weapon->cursedKnown = true;
	weapon->curseInfusionBonus = true;
	hero->belongings.backpack.items.add(weapon);

	const spd::Ref<enchantments::Projecting> ench =
		spd::makeRef<enchantments::Projecting>();
	const spd::Class* const enchCls = classOf(*ench);

	weapon->enchant(ench);

	check(!weapon->curseInfusionBonus,
	      "a non-curse enchant clears curseInfusionBonus");
	check(journal::Catalog::isSeen(enchCls),
	      "enchant in belongings is recorded in the Catalog");
	check(statsHas(enchCls), "enchant in belongings is in Statistics");
}

void testEnchantNotRecordedOutsideBelongings() {
	resetWorld();
	installHero(true);

	const spd::Ref<melee::Dagger> weapon = spd::makeRef<melee::Dagger>();
	weapon->levelKnown = true;
	weapon->cursedKnown = true;
	const spd::Ref<enchantments::Projecting> ench =
		spd::makeRef<enchantments::Projecting>();
	const spd::Class* const enchCls = classOf(*ench);

	weapon->enchant(ench);

	check(!journal::Catalog::isSeen(enchCls),
	      "an enchant outside the hero's belongings is not recorded");
	check(!statsHas(enchCls), "and not added to Statistics");
}

// ---------------------------------------------------------------------------
// 4. Potion::setKnown / Scroll::setKnown
// ---------------------------------------------------------------------------

void testPotionSetKnown() {
	resetWorld();
	installHero(true);

	const spd::Ref<potions::PotionOfHealing> potion =
		spd::makeRef<potions::PotionOfHealing>();
	const spd::Class* const cls = classOf(*potion);
	check(!potion->isKnown(), "potion starts unknown");

	potion->setKnown();

	check(potion->isKnown(), "setKnown flips isKnown");
	check(journal::Catalog::isSeen(cls), "potion recorded in the Catalog");
	check(statsHas(cls), "potion recorded in Statistics");
}

void testPotionSetKnownDeadHero() {
	resetWorld();
	installHero(false);

	const spd::Ref<potions::PotionOfStrength> potion =
		spd::makeRef<potions::PotionOfStrength>();
	const spd::Class* const cls = classOf(*potion);

	potion->setKnown();

	check(potion->isKnown(), "the known flag still flips");
	check(!journal::Catalog::isSeen(cls), "dead hero records no Catalog");
	check(!statsHas(cls), "dead hero records no Statistics");
}

void testScrollSetKnown() {
	resetWorld();
	installHero(true);

	const spd::Ref<scrolls::ScrollOfIdentify> scroll =
		spd::makeRef<scrolls::ScrollOfIdentify>();
	const spd::Class* const cls = classOf(*scroll);
	check(!scroll->isKnown(), "scroll starts unknown");

	scroll->setKnown();

	check(scroll->isKnown(), "setKnown flips isKnown");
	check(journal::Catalog::isSeen(cls), "scroll recorded in the Catalog");
	check(statsHas(cls), "scroll recorded in Statistics");
}

void testScrollSetKnownDeadHero() {
	resetWorld();
	installHero(false);

	const spd::Ref<scrolls::ScrollOfMagicMapping> scroll =
		spd::makeRef<scrolls::ScrollOfMagicMapping>();
	const spd::Class* const cls = classOf(*scroll);

	scroll->setKnown();

	check(scroll->isKnown(), "the known flag still flips");
	check(!journal::Catalog::isSeen(cls), "dead hero records no Catalog");
	check(!statsHas(cls), "dead hero records no Statistics");
}

// ---------------------------------------------------------------------------
// 5. Bag::restoreFromBundle
// ---------------------------------------------------------------------------

void testBagRoundTrip() {
	resetWorld();

	const spd::Ref<melee::Dagger> sword = spd::makeRef<melee::Dagger>();
	sword->quantity(2);
	sword->level(3);
	sword->levelKnown = true;

	const spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>();
	gold->quantity(11);

	bags::Bag bag;
	bag.items.add(sword);
	bag.items.add(gold);

	spd::Bundle bundle;
	bag.storeInBundle(bundle);
	std::string bytes;
	check(bundle.write(bytes), "bag bundle writes");
	spd::Bundle readBack;
	check(spd::Bundle::read(bytes, readBack), "bag bundle reads back");

	bags::Bag restored;
	restored.restoreFromBundle(readBack);

	checkEq(restored.items.size(), 2, "restored both saved entries");
	const spd::Ref<items::Item> restoredSword =
		findItem(restored, kDaggerName);
	check(restoredSword != nullptr, "the Dagger was restored");
	check(restoredSword != sword,
	      "restore rebuilds the item through the registry");
	checkEq(restoredSword != nullptr ? restoredSword->quantity() : -1, 2,
	        "restored quantity");
	checkEq(restoredSword != nullptr ? restoredSword->level() : -1, 3,
	        "restored level");
	const spd::Ref<items::Item> restoredGold =
		findItem(restored, kGoldName);
	check(restoredGold != nullptr, "the Gold stack was restored");
	checkEq(restoredGold != nullptr ? restoredGold->quantity() : -1, 11,
	        "restored stack quantity");
}

// Java's Bag.collect() runs grabItems() on the destination first, so a nested
// bag restored AFTER an item absorbs that item: the outer bag then holds only
// the nested bag.
void testBagRestoreNestedBagAbsorbs() {
	resetWorld();

	bags::Bag outer;
	outer.items.add(spd::makeRef<melee::Dagger>());
	outer.items.add(spd::makeRef<bags::Bag>());

	spd::Bundle bundle;
	outer.storeInBundle(bundle);
	std::string bytes;
	check(bundle.write(bytes), "nested bag bundle writes");
	spd::Bundle readBack;
	check(spd::Bundle::read(bytes, readBack), "nested bag bundle reads back");

	bags::Bag restored;
	restored.restoreFromBundle(readBack);

	checkEq(restored.items.size(), 1,
	        "the outer bag keeps only the nested bag");
	check(restored.items.get(0)->isInstanceOf(kBagName),
	      "the survivor is the nested bag");
	bags::Bag* const inner = static_cast<bags::Bag*>(
	    restored.items.get(0).get());
	checkEq(inner->items.size(), 1,
	        "the nested bag absorbed the earlier item");
	check(inner->items.get(0)->isInstanceOf(kDaggerName),
	      "the absorbed item is the Dagger");
}

void testBagRestoreForceAddsFullBag() {
	resetWorld();

	TinyBag saved;
	saved.items.add(spd::makeRef<melee::Dagger>());
	saved.items.add(spd::makeRef<melee::Dagger>());

	spd::Bundle bundle;
	saved.storeInBundle(bundle);

	TinyBag restored;
	restored.restoreFromBundle(bundle);

	// The first item collects; the second cannot fit and is force-added.
	checkEq(restored.items.size(), 2,
	        "an item the full bag cannot hold is force-added");
}

// ---------------------------------------------------------------------------
// 6. EscapeCrystal's vault belongings path
// ---------------------------------------------------------------------------

void testVaultBelongings() {
	resetWorld();
	const spd::Ref<heroes::Hero> hero = installHero(true);

	const spd::Ref<melee::Dagger> sword = spd::makeRef<melee::Dagger>();
	sword->quantity(2);
	hero->belongings.backpack.items.add(sword);
	spdn::Dungeon::gold = 123;
	spdn::Dungeon::energy = 7;

	const spd::Ref<items::quest::EscapeCrystal> crystal =
		spd::makeRef<items::quest::EscapeCrystal>();

	crystal->storeHeroBelongings(*hero);

	check(crystal->storedItems.has_value(), "belongings were stashed");
	check(crystal->storedItems->contains(
	          items::quest::EscapeCrystal::BELONGINGS),
	      "the stash has Java's belongings key");
	checkEq(hero->belongings.backpack.items.size(), 0,
	        "stashing empties the backpack");
	checkEq(spdn::Dungeon::gold, 0, "stashing zeroes gold");
	checkEq(spdn::Dungeon::energy, 0, "stashing zeroes energy");

	crystal->restoreHeroBelongings(*hero, nullptr);

	check(!crystal->storedItems.has_value(), "the stash is consumed");
	checkEq(spdn::Dungeon::gold, 123, "gold restored");
	checkEq(spdn::Dungeon::energy, 7, "energy restored");
	checkEq(hero->belongings.backpack.items.size(), 1,
	        "the backpack came back");
	const spd::Ref<items::Item> restored =
	    hero->belongings.backpack.items.isEmpty()
	        ? nullptr
	        : hero->belongings.backpack.items.get(0);
	check(restored != nullptr && restored->isInstanceOf(kDaggerName),
	      "the same item type was restored");
	checkEq(restored != nullptr ? restored->quantity() : -1, 2,
	        "the item's quantity survived the vault trip");
}

}  // namespace

int main() {
	// Badges.validateItemLevelAquired() asks Badges.isUnlocked() before its
	// null-hero short-circuit, exactly like Java, so the real game's loaded
	// profile set must exist. An empty in-memory profile avoids file I/O.
	spd::Bundle emptyBadges;
	spdn::Badges::loadGlobal(emptyBadges);

	testItemCollectLiveHero();
	testItemCollectDeadHero();
	testItemCollectUnidentified();
	testStackableMerge();
	testWeaponCollect();
	testArmorCollect();
	testEnchantRecords();
	testEnchantNotRecordedOutsideBelongings();
	testPotionSetKnown();
	testPotionSetKnownDeadHero();
	testScrollSetKnown();
	testScrollSetKnownDeadHero();
	testBagRoundTrip();
	testBagRestoreNestedBagAbsorbs();
	testBagRestoreForceAddsFullBag();
	testVaultBelongings();

	resetWorld();
	spdn::Badges::unload();

	if (g_failures == 0) {
		std::printf("test_wave54_collect: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave54_collect: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
