// Unit tests for
// com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster.
//
// WHAT THIS PINS
//  1. The Java values: capacity 19, value 60, Bag's defaults (OPEN action,
//     unique, not upgradable, always identified) and the unported image.
//  2. canHold(): a concrete Wand and a concrete MissileWeapon fit; a plain
//     Item and a Bag are refused; null is refused like Java's `instanceof`
//     (no NPE); the 19-item capacity and the identity exception for an item
//     already inside.
//  3. The Messages surface: name "magical holster", the baked desc, and the
//     MagicalHolster -> Bag -> Item -> Object class chain.
//  4. The -fno-rtti identity chain, and the class registry (findClass,
//     newInstance, duplicate).
//  5. onDetach(): the owner is cleared and a contained missile loses its
//     holster flag.
//  6. The inherited save format: a full JSON round-trip through the registry
//     rebuilds a MagicalHolster whose contents survive.
//
// NOT EXERCISED: Bomb, which Java's canHold also accepts but which is not
// ported yet (see MagicalHolster.h).
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/MagicalHolster.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/ThrowingKnife.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace bags = items::bags;
namespace wands = items::wands;
namespace missiles = items::weapon::missiles;

const char* const kHolster =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster";
const char* const kBag =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kDagger =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";
const char* const kWandOfMagicMissile =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfMagicMissile";
const char* const kThrowingKnife =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.missiles."
	"ThrowingKnife";

const char* const kDesc =
	"This slim holster is made from some exotic animal hide, and possesses "
	"powerful magic which lets it store a massive amount of ranged "
	"weapons.\n\nYou can simply reach into the bag and will always grab the "
	"item you were looking for.\n\nDue to the holster's magic, wands will "
	"charge slightly faster and thrown weapons will last slightly longer "
	"inside of it.";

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

spd::Ref<wands::WandOfMagicMissile> makeWand() {
	return spd::makeRef<wands::WandOfMagicMissile>();
}

spd::Ref<missiles::ThrowingKnife> makeKnife() {
	return spd::makeRef<missiles::ThrowingKnife>();
}

void testDefaultsAndIdentity() {
	bags::MagicalHolster holster;
	checkEq(holster.capacity(), 19, "capacity is 19");
	checkEq(holster.value(), 60, "value is 60");
	checkEq(holster.items.size(), 0, "items start empty");
	check(holster.owner == nullptr, "owner starts null");
	checkEq(holster.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::HOLSTER,
	        "image is HOLSTER");
	checkStr(holster.defaultAction(), bags::Bag::AC_OPEN,
	         "default action is OPEN");
	check(holster.unique, "holsters are unique");
	check(!holster.stackable, "holsters do not stack");
	check(!holster.isUpgradable(), "holsters are not upgradable");
	check(holster.isIdentified(), "holsters are always identified");

	checkStr(spd::String(holster.javaClassName()), kHolster, "save name");
	check(holster.isInstanceOf(kHolster), "isInstanceOf MagicalHolster");
	check(holster.isInstanceOf(kBag), "isInstanceOf Bag");
	check(holster.isInstanceOf(kItem), "isInstanceOf Item");
	check(!holster.isInstanceOf(kWand), "is not a Wand");
	check(!holster.isInstanceOf(kDagger), "is not a Dagger");

	// The overrides answer through the base classes too.
	bags::Bag& asBag = holster;
	checkEq(asBag.capacity(), 19, "capacity is virtual");
	items::Item& asItem = holster;
	checkEq(asItem.value(), 60, "value is virtual");
}

void testCanHold() {
	bags::MagicalHolster holster;

	const spd::Ref<wands::WandOfMagicMissile> wand = makeWand();
	check(holster.canHold(wand.get()), "holds a concrete Wand");
	const spd::Ref<missiles::ThrowingKnife> knife = makeKnife();
	check(holster.canHold(knife.get()), "holds a concrete MissileWeapon");

	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	check(!holster.canHold(plain.get()), "refuses a plain Item (ref)");
	const spd::Ref<bags::Bag> nested = spd::makeRef<bags::Bag>();
	check(!holster.canHold(nested.get()),
	      "refuses a Bag even though Bag::canHold would accept it");
	check(!holster.canHold(nullptr), "refuses null like Java's instanceof");

	// Capacity: 19 non-stackable wands fill the holster, the 20th is refused.
	for (int i = 0; i < 19; ++i) {
		const spd::Ref<wands::WandOfMagicMissile> w = makeWand();
		w->stackable = false;
		check(holster.canHold(w.get()), "wand fits below capacity");
		holster.items.add(w);
	}
	checkEq(holster.items.size(), 19, "holster filled to capacity");
	const spd::Ref<wands::WandOfMagicMissile> overflow = makeWand();
	overflow->stackable = false;
	check(!holster.canHold(overflow.get()), "full holster refuses a new wand");
	check(holster.canHold(holster.items.get(0).get()),
	      "full holster still holds a wand already inside");
}

void testMessages() {
	bags::MagicalHolster holster;
	checkStr(holster.name(), "magical holster", "name");
	checkStr(holster.desc(), kDesc, "desc");
	checkStr(holster.title(), "magical holster",
	         "title without level/quantity");

	const spdn::messages::MessageClass* c = holster.messageClass();
	check(c != nullptr, "messageClass non-null");
	check(c != nullptr && c->name != nullptr &&
	          std::string(c->name) == kHolster,
	      "messageClass name is MagicalHolster");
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
	check(spd::findClass(kHolster) != nullptr,
	      "registry resolves MagicalHolster");

	spd::Bundlable* const raw = spd::newInstance(kHolster);
	check(raw != nullptr, "newInstance(MagicalHolster)");
	if (raw == nullptr) {
		return;
	}
	const spd::Ref<bags::MagicalHolster> holster(
		static_cast<bags::MagicalHolster*>(raw));
	checkEq(holster->capacity(), 19, "registry instance has capacity 19");
	checkEq(holster->value(), 60, "registry instance has value 60");

	// duplicate() goes through the registry with the same class name.
	const spd::Ref<items::Item> dupe = holster->duplicate();
	check(dupe != nullptr, "duplicate through the registry");
	if (dupe != nullptr) {
		checkStr(spd::String(dupe->javaClassName()), kHolster,
		         "duplicate is a MagicalHolster");
		checkEq(static_cast<bags::MagicalHolster*>(dupe.get())->capacity(),
		        19, "duplicate keeps capacity");
	}
}

void testOnDetach() {
	bags::MagicalHolster holster;
	const spd::Ref<missiles::ThrowingKnife> knife = makeKnife();
	knife->holster = true;
	holster.items.add(knife);

	holster.onDetach();
	check(holster.owner == nullptr, "onDetach clears owner");
	check(!knife->holster, "onDetach clears the missile's holster flag");
}

void testBundle() {
	const spd::Ref<wands::WandOfMagicMissile> wand = makeWand();
	wand->level(2);
	wand->levelKnown = true;
	const spd::Ref<missiles::ThrowingKnife> knife = makeKnife();
	knife->quantity(3);

	bags::MagicalHolster holster;
	holster.items.add(wand);
	holster.items.add(knife);

	spd::Bundle bundle;
	holster.storeInBundle(bundle);
	check(bundle.contains("inventory"), "save has Bag's inventory key");

	std::string bytes;
	check(bundle.write(bytes), "bundle writes");
	spd::Bundle readBack;
	check(spd::Bundle::read(bytes, readBack), "bundle reads back");

	bags::MagicalHolster restored;
	restored.restoreFromBundle(readBack);
	checkEq(restored.items.size(), 2, "restored both entries");

	// The restore re-collects every entry, and Item::collect sorts on
	// insertion (Generator order), so saved positions are not restored
	// positions: look the entries up by type.
	spd::Ref<items::Item> restoredWand;
	spd::Ref<items::Item> restoredMissile;
	for (const spd::Ref<items::Item>& item : restored.items) {
		if (item->isInstanceOf(kWandOfMagicMissile)) restoredWand = item;
		if (item->isInstanceOf(kThrowingKnife)) restoredMissile = item;
	}
	check(restoredWand != nullptr && restoredWand != wand,
	      "restored the wand through the registry");
	checkEq(restoredWand != nullptr ? restoredWand->level() : -1, 2,
	        "restored wand level");
	check(restoredMissile != nullptr && restoredMissile != knife,
	      "restored the missile through the registry");
	checkEq(restoredMissile != nullptr ? restoredMissile->quantity() : -1, 3,
	        "restored missile quantity");
}

}  // namespace

int main() {
	testDefaultsAndIdentity();
	testCanHold();
	testMessages();
	testRegistryIdentity();
	testOnDetach();
	testBundle();

	if (g_failures == 0) {
		std::printf("test_magical_holster: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_magical_holster: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
