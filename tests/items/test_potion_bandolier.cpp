// Unit tests for com.shatteredpixel.shatteredpixeldungeon.items.bags.
// PotionBandolier.
//
// WHAT THIS PINS
//  1. The Java values: capacity 19, value 40, Bag's defaults (OPEN action,
//     unique, not upgradable, always identified) and the unported image.
//  2. canHold(): a concrete Potion and the Waterskin fit; a plain Item and a
//     Bag are refused; null is refused like Java's `instanceof` (no NPE); the
//     19-item capacity, the identity exception for an item already inside,
//     and Bag's stackable-similar rule for an accepted family.
//  3. The Messages surface: name "potion bandolier", the baked desc, and the
//     PotionBandolier -> Bag -> Item -> Object class chain.
//  4. The -fno-rtti identity chain, and the class registry (findClass,
//     newInstance, duplicate).
//  5. The inherited save format: a full JSON round-trip through the registry
//     rebuilds a PotionBandolier whose contents survive.
//
// NOT EXERCISED: LiquidMetal, which Java's canHold also accepts but which is
// not ported yet (see PotionBandolier.h).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Waterskin.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/PotionBandolier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/PotionOfPurity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace bags = items::bags;
namespace potions = items::potions;

const char* const kBandolier =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.PotionBandolier";
const char* const kBag =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kPotionOfPurity =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.PotionOfPurity";
const char* const kWaterskin =
	"com.shatteredpixel.shatteredpixeldungeon.items.Waterskin";
const char* const kDagger =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";

const char* const kDesc =
	"This thick bandolier fits around your chest like a sash, it has many "
	"insulated straps on it to hold potion vials, your waterskin, or liquid "
	"metal vials.\n\nWhile inside the bandolier, your potions should be "
	"protected from the cold.";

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

void checkStr(const spd::String& got, const char* want, const char* what) {
	++g_checks;
	if (!got.equals(want)) {
		std::fprintf(stderr, "FAIL: %s (got \"%s\", want \"%s\")\n", what,
		             got.c_str(), want);
		++g_failures;
	}
}

void testDefaultsAndIdentity() {
	bags::PotionBandolier bandolier;
	checkEq(bandolier.capacity(), 19, "capacity is 19");
	checkEq(bandolier.value(), 40, "value is 40");
	checkEq(bandolier.items.size(), 0, "items start empty");
	check(bandolier.owner == nullptr, "owner starts null");
	checkEq(bandolier.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::BANDOLIER,
	        "image is BANDOLIER");
	checkStr(bandolier.defaultAction(), bags::Bag::AC_OPEN,
	         "default action is OPEN");
	check(bandolier.unique, "bandoliers are unique");
	check(!bandolier.stackable, "bandoliers do not stack");
	check(!bandolier.isUpgradable(), "bandoliers are not upgradable");
	check(bandolier.isIdentified(), "bandoliers are always identified");

	checkStr(spd::String(bandolier.javaClassName()), kBandolier, "save name");
	check(bandolier.isInstanceOf(kBandolier), "isInstanceOf PotionBandolier");
	check(bandolier.isInstanceOf(kBag), "isInstanceOf Bag");
	check(bandolier.isInstanceOf(kItem), "isInstanceOf Item");
	check(!bandolier.isInstanceOf(kDagger), "is not a Dagger");
	check(!bandolier.isInstanceOf(kPotion), "is not a Potion");

	// The overrides answer through the base classes too.
	bags::Bag& asBag = bandolier;
	checkEq(asBag.capacity(), 19, "capacity is virtual");
	items::Item& asItem = bandolier;
	checkEq(asItem.value(), 40, "value is virtual");
}

void testCanHold() {
	bags::PotionBandolier bandolier;

	const spd::Ref<potions::PotionOfPurity> potion =
		spd::makeRef<potions::PotionOfPurity>();
	check(bandolier.canHold(potion.get()), "holds a concrete Potion");
	const spd::Ref<items::Waterskin> skin =
		spd::makeRef<items::Waterskin>();
	check(bandolier.canHold(skin.get()), "holds the Waterskin");

	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	check(!bandolier.canHold(plain.get()), "refuses a plain Item (ref)");
	const spd::Ref<bags::Bag> nested = spd::makeRef<bags::Bag>();
	check(!bandolier.canHold(nested.get()),
	      "refuses a Bag even though Bag::canHold would accept it");
	check(!bandolier.canHold(nullptr), "refuses null like Java's instanceof");

	// Capacity: 19 non-stackable waterskins fill the bandolier, the 20th is
	// refused.
	for (int i = 0; i < 19; ++i) {
		const spd::Ref<items::Waterskin> s = spd::makeRef<items::Waterskin>();
		check(bandolier.canHold(s.get()), "waterskin fits below capacity");
		bandolier.items.add(s);
	}
	checkEq(bandolier.items.size(), 19, "bandolier filled to capacity");
	const spd::Ref<items::Waterskin> overflow =
		spd::makeRef<items::Waterskin>();
	check(!bandolier.canHold(overflow.get()),
	      "full bandolier refuses a new waterskin");
	check(bandolier.canHold(bandolier.items.get(0).get()),
	      "full bandolier still holds an item already inside");
	check(!bandolier.canHold(nested.get()),
	      "a Bag stays refused when the bandolier is full");
	check(!bandolier.canHold(potion.get()),
	      "full bandolier refuses a dissimilar stackable potion");

	// Bag's stackable-similar rule still applies to an accepted family: a
	// potion fits when a similar potion is already inside and the bag is full.
	bags::PotionBandolier fullOfPotions;
	const spd::Ref<potions::PotionOfPurity> inside =
		spd::makeRef<potions::PotionOfPurity>();
	fullOfPotions.items.add(inside);
	for (int i = 0; i < 18; ++i) {
		fullOfPotions.items.add(spd::makeRef<items::Waterskin>());
	}
	checkEq(fullOfPotions.items.size(), 19, "second bandolier is full");
	const spd::Ref<potions::PotionOfPurity> similar =
		spd::makeRef<potions::PotionOfPurity>();
	check(fullOfPotions.canHold(similar.get()),
	      "stackable similar potion fits when full");
}

void testMessages() {
	bags::PotionBandolier bandolier;
	checkStr(bandolier.name(), "potion bandolier", "name");
	checkStr(bandolier.desc(), kDesc, "desc");
	checkStr(bandolier.title(), "potion bandolier",
	         "title without level/quantity");

	const spdn::messages::MessageClass* c = bandolier.messageClass();
	check(c != nullptr, "messageClass non-null");
	check(c != nullptr && c->name != nullptr &&
	          std::string(c->name) == kBandolier,
	      "messageClass name is PotionBandolier");
	const spdn::messages::MessageClass* const bagClass =
		c != nullptr ? c->superclass : nullptr;
	check(bagClass != nullptr && std::string(bagClass->name) == kBag,
	      "message superclass is Bag");
	const spdn::messages::MessageClass* const itemClass =
		bagClass != nullptr ? bagClass->superclass : nullptr;
	check(itemClass != nullptr && std::string(itemClass->name) == kItem,
	      "Bag message superclass is Item");
	const spdn::messages::MessageClass* const objectClass =
		itemClass != nullptr ? itemClass->superclass : nullptr;
	check(objectClass != nullptr &&
	          std::string(objectClass->name) == "java.lang.Object",
	      "Item message superclass is Object");
}

void testRegistryIdentity() {
	check(spd::findClass(kBandolier) != nullptr,
	      "registry resolves PotionBandolier");

	spd::Bundlable* const raw = spd::newInstance(kBandolier);
	check(raw != nullptr, "newInstance(PotionBandolier)");
	if (raw == nullptr) {
		return;
	}
	const spd::Ref<bags::PotionBandolier> bandolier(
		static_cast<bags::PotionBandolier*>(raw));
	checkEq(bandolier->capacity(), 19, "registry instance has capacity 19");
	checkEq(bandolier->value(), 40, "registry instance has value 40");

	// duplicate() goes through the registry with the same class name.
	const spd::Ref<items::Item> dupe = bandolier->duplicate();
	check(dupe != nullptr, "duplicate through the registry");
	if (dupe != nullptr) {
		checkStr(spd::String(dupe->javaClassName()), kBandolier,
		         "duplicate is a PotionBandolier");
		checkEq(static_cast<bags::PotionBandolier*>(dupe.get())->capacity(),
		        19, "duplicate keeps capacity");
	}
}

void testBundle() {
	const spd::Ref<potions::PotionOfPurity> potion =
		spd::makeRef<potions::PotionOfPurity>();
	potion->quantity(3);
	const spd::Ref<items::Waterskin> skin =
		spd::makeRef<items::Waterskin>();
	skin->volume = 7;

	bags::PotionBandolier bandolier;
	bandolier.items.add(potion);
	bandolier.items.add(skin);

	spd::Bundle bundle;
	bandolier.storeInBundle(bundle);
	check(bundle.contains("inventory"), "save has Bag's inventory key");

	std::string bytes;
	check(bundle.write(bytes), "bundle writes");
	spd::Bundle readBack;
	check(spd::Bundle::read(bytes, readBack), "bundle reads back");

	bags::PotionBandolier restored;
	restored.restoreFromBundle(readBack);
	checkEq(restored.items.size(), 2, "restored both entries");

	// The restore re-collects every entry, and Item::collect sorts on
	// insertion (Generator order), so saved positions are not restored
	// positions: look the entries up by type.
	spd::Ref<items::Item> restoredPotion;
	spd::Ref<items::Item> restoredSkin;
	for (const spd::Ref<items::Item>& item : restored.items) {
		if (item->isInstanceOf(kPotionOfPurity)) restoredPotion = item;
		if (item->isInstanceOf(kWaterskin)) restoredSkin = item;
	}
	check(restoredPotion != nullptr && restoredPotion != potion,
	      "restored the potion through the registry");
	checkEq(restoredPotion != nullptr ? restoredPotion->quantity() : -1, 3,
	        "restored potion quantity");
	check(restoredSkin != nullptr && restoredSkin != skin,
	      "restored the waterskin through the registry");
	checkEq(restoredSkin != nullptr
	            ? static_cast<items::Waterskin*>(restoredSkin.get())->volume
	            : -1,
	        7, "restored waterskin volume");
}

}  // namespace

int main() {
	testDefaultsAndIdentity();
	testCanHold();
	testMessages();
	testRegistryIdentity();
	testBundle();

	if (g_failures == 0) {
		std::printf("test_potion_bandolier: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_potion_bandolier: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
