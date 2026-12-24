// Unit tests for com.shatteredpixel.shatteredpixeldungeon.items.bags.VelvetPouch.
//
// WHAT THIS PINS
//  1. The Java values: capacity 19, value 30, Bag's defaults (OPEN action,
//     unique, not upgradable, always identified) and the unported image.
//  2. canHold(): Plant.Seed (base and a concrete Sungrass.Seed) fits; a plain
//     Item and a Bag are refused; null is refused like Java's `instanceof`
//     (no NPE); the 19-item capacity and the identity exception for an item
//     already inside.
//  3. The Messages surface: name "velvet pouch", the baked desc, and the
//     VelvetPouch -> Bag -> Item -> Object class chain.
//  4. The -fno-rtti identity chain, and the class registry (findClass,
//     newInstance, duplicate).
//  5. The inherited save format: a full JSON round-trip through the registry
//     rebuilds a VelvetPouch whose contents survive.
//
// NOT EXERCISED: Runestone, GooBlob and MetalShard, which Java's canHold also
// accepts but which are not ported yet (see VelvetPouch.h).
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/VelvetPouch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Sungrass.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace bags = items::bags;
namespace plants = spdn::plants;

const char* const kPouch =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.VelvetPouch";
const char* const kBag =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kDagger =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";

const char* const kDesc =
	"This small velvet pouch can store many small items in it, such as seeds, "
	"runestones, and some alchemy ingredients.";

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

spd::Ref<plants::Plant::Seed> makeSeed() {
	return spd::makeRef<plants::Plant::Seed>();
}

void testDefaultsAndIdentity() {
	bags::VelvetPouch pouch;
	checkEq(pouch.capacity(), 19, "capacity is 19");
	checkEq(pouch.value(), 30, "value is 30");
	checkEq(pouch.items.size(), 0, "items start empty");
	check(pouch.owner == nullptr, "owner starts null");
	checkEq(pouch.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::POUCH,
	        "image is POUCH");
	checkStr(pouch.defaultAction(), bags::Bag::AC_OPEN,
	         "default action is OPEN");
	check(pouch.unique, "pouches are unique");
	check(!pouch.stackable, "pouches do not stack");
	check(!pouch.isUpgradable(), "pouches are not upgradable");
	check(pouch.isIdentified(), "pouches are always identified");

	checkStr(spd::String(pouch.javaClassName()), kPouch, "save name");
	check(pouch.isInstanceOf(kPouch), "isInstanceOf VelvetPouch");
	check(pouch.isInstanceOf(kBag), "isInstanceOf Bag");
	check(pouch.isInstanceOf(kItem), "isInstanceOf Item");
	check(!pouch.isInstanceOf(kDagger), "is not a Dagger");

	// The overrides answer through the base classes too.
	bags::Bag& asBag = pouch;
	checkEq(asBag.capacity(), 19, "capacity is virtual");
	items::Item& asItem = pouch;
	checkEq(asItem.value(), 30, "value is virtual");
}

void testCanHold() {
	bags::VelvetPouch pouch;

	const spd::Ref<plants::Plant::Seed> seed = makeSeed();
	check(pouch.canHold(seed.get()), "holds a Plant.Seed");
	const spd::Ref<plants::Sungrass::Seed> sungrassSeed =
		spd::makeRef<plants::Sungrass::Seed>();
	check(pouch.canHold(sungrassSeed.get()), "holds a concrete plant seed");

	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	check(!pouch.canHold(plain.get()), "refuses a plain Item (ref)");
	const spd::Ref<bags::Bag> nested = spd::makeRef<bags::Bag>();
	check(!pouch.canHold(nested.get()),
	      "refuses a Bag even though Bag::canHold would accept it");
	check(!pouch.canHold(nullptr), "refuses null like Java's instanceof");

	// Capacity: 19 non-stackable seeds fill the pouch, the 20th is refused.
	for (int i = 0; i < 19; ++i) {
		const spd::Ref<plants::Plant::Seed> s = makeSeed();
		s->stackable = false;
		check(pouch.canHold(s.get()), "seed fits below capacity");
		pouch.items.add(s);
	}
	checkEq(pouch.items.size(), 19, "pouch filled to capacity");
	const spd::Ref<plants::Plant::Seed> overflow = makeSeed();
	overflow->stackable = false;
	check(!pouch.canHold(overflow.get()), "full pouch refuses a new seed");
	check(pouch.canHold(pouch.items.get(0).get()),
	      "full pouch still holds a seed already inside");

	// Stackable similar seeds still fit when full, via Bag's rule.
	const spd::Ref<plants::Plant::Seed> similar = makeSeed();
	check(pouch.canHold(similar.get()),
	      "stackable similar seed fits when full");
}

void testMessages() {
	bags::VelvetPouch pouch;
	checkStr(pouch.name(), "velvet pouch", "name");
	checkStr(pouch.desc(), kDesc, "desc");
	checkStr(pouch.title(), "velvet pouch", "title without level/quantity");

	const spdn::messages::MessageClass* c = pouch.messageClass();
	check(c != nullptr, "messageClass non-null");
	check(c != nullptr && c->name != nullptr &&
	          std::string(c->name) == kPouch,
	      "messageClass name is VelvetPouch");
	const spdn::messages::MessageClass* const bagClass =
		c != nullptr ? c->superclass : nullptr;
	check(bagClass != nullptr && std::string(bagClass->name) == kBag,
	      "message superclass is Bag");
	const spdn::messages::MessageClass* const itemClass =
		bagClass != nullptr ? bagClass->superclass : nullptr;
	check(itemClass != nullptr && std::string(itemClass->name) == kItem,
	      "Bag message superclass is Item");
}

void testRegistryIdentity() {
	check(spd::findClass(kPouch) != nullptr, "registry resolves VelvetPouch");

	spd::Bundlable* const raw = spd::newInstance(kPouch);
	check(raw != nullptr, "newInstance(VelvetPouch)");
	if (raw == nullptr) {
		return;
	}
	const spd::Ref<bags::VelvetPouch> pouch(static_cast<bags::VelvetPouch*>(raw));
	checkEq(pouch->capacity(), 19, "registry instance has capacity 19");
	checkEq(pouch->value(), 30, "registry instance has value 30");

	// duplicate() goes through the registry with the same class name.
	const spd::Ref<items::Item> dupe = pouch->duplicate();
	check(dupe != nullptr, "duplicate through the registry");
	if (dupe != nullptr) {
		checkStr(spd::String(dupe->javaClassName()), kPouch,
		         "duplicate is a VelvetPouch");
		checkEq(static_cast<bags::VelvetPouch*>(dupe.get())->capacity(), 19,
		        "duplicate keeps capacity");
	}
}

void testBundle() {
	const spd::Ref<plants::Sungrass::Seed> seed =
		spd::makeRef<plants::Sungrass::Seed>();
	seed->quantity(3);
	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	plain->level(2);
	plain->levelKnown = true;

	bags::VelvetPouch pouch;
	pouch.items.add(seed);
	pouch.items.add(plain);

	spd::Bundle bundle;
	pouch.storeInBundle(bundle);
	check(bundle.contains("inventory"), "save has Bag's inventory key");

	std::string bytes;
	check(bundle.write(bytes), "bundle writes");
	spd::Bundle readBack;
	check(spd::Bundle::read(bytes, readBack), "bundle reads back");

	bags::VelvetPouch restored;
	restored.restoreFromBundle(readBack);
	checkEq(restored.items.size(), 2, "restored both entries");
	check(restored.items.get(0)->isInstanceOf(
	          "com.shatteredpixel.shatteredpixeldungeon.plants.Sungrass$Seed"),
	      "restored the seed through the registry");
	checkEq(restored.items.get(0)->quantity(), 3, "restored seed quantity");
	checkEq(restored.items.get(1)->level(), 2, "restored plain item level");
}

}  // namespace

int main() {
	testDefaultsAndIdentity();
	testCanHold();
	testMessages();
	testRegistryIdentity();
	testBundle();

	if (g_failures == 0) {
		std::printf("test_velvet_pouch: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_velvet_pouch: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
