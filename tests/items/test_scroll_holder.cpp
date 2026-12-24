// Unit tests for com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder.
//
// WHAT THIS PINS
//  1. The Java values: capacity 19, value 40, Bag's defaults (OPEN action,
//     unique, not upgradable, always identified) and the unported image.
//  2. canHold(): a concrete Scroll fits; a plain Item and a Bag are refused;
//     null is refused like Java's `instanceof` (no NPE); the 19-item capacity
//     and the identity exception for an item already inside.
//  3. The Messages surface: name "scroll holder", the baked desc, and the
//     ScrollHolder -> Bag -> Item -> Object class chain.
//  4. The -fno-rtti identity chain, and the class registry (findClass,
//     newInstance, duplicate).
//  5. The inherited save format: a full JSON round-trip through the registry
//     rebuilds a ScrollHolder whose contents survive.
//
// NOT EXERCISED: Spell, ArcaneResin and Stylus, which Java's canHold also
// accepts but which are not ported yet, and onDetach()'s
// BeaconOfReturning/Notes loop, for the same reason (see ScrollHolder.h).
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
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/ScrollHolder.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace bags = items::bags;
namespace scrolls = items::scrolls;

const char* const kHolder =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder";
const char* const kBag =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";
const char* const kItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kScrollOfIdentify =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify";
const char* const kDagger =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";

// ScrollHolder.java has no desc() override; Item.desc() is
// Messages.get(this, "desc"), and items.properties has both paragraphs.
const char* const kDesc =
	"This tubular container looks like it would hold an astronomer's tools "
	"and charts, but your scrolls will fit just as well. There's even a few "
	"side compartments which would nicely fit spell crystals, arcane styli, "
	"and arcane resin.\n\nThe holder doesn't look very flammable, so your "
	"scrolls should be safe from fire inside it.";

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

spd::Ref<scrolls::ScrollOfIdentify> makeScroll() {
	return spd::makeRef<scrolls::ScrollOfIdentify>();
}

void testDefaultsAndIdentity() {
	bags::ScrollHolder holder;
	checkEq(holder.capacity(), 19, "capacity is 19");
	checkEq(holder.value(), 40, "value is 40");
	checkEq(holder.items.size(), 0, "items start empty");
	check(holder.owner == nullptr, "owner starts null");
	checkEq(holder.image_, spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::HOLDER,
	        "image is HOLDER");
	checkStr(holder.defaultAction(), bags::Bag::AC_OPEN,
	         "default action is OPEN");
	check(holder.unique, "scroll holders are unique");
	check(!holder.stackable, "scroll holders do not stack");
	check(!holder.isUpgradable(), "scroll holders are not upgradable");
	check(holder.isIdentified(), "scroll holders are always identified");

	checkStr(spd::String(holder.javaClassName()), kHolder, "save name");
	check(holder.isInstanceOf(kHolder), "isInstanceOf ScrollHolder");
	check(holder.isInstanceOf(kBag), "isInstanceOf Bag");
	check(holder.isInstanceOf(kItem), "isInstanceOf Item");
	check(!holder.isInstanceOf(kDagger), "is not a Dagger");

	// The overrides answer through the base classes too.
	bags::Bag& asBag = holder;
	checkEq(asBag.capacity(), 19, "capacity is virtual");
	items::Item& asItem = holder;
	checkEq(asItem.value(), 40, "value is virtual");
}

void testCanHold() {
	bags::ScrollHolder holder;

	const spd::Ref<scrolls::ScrollOfIdentify> scroll = makeScroll();
	check(holder.canHold(scroll.get()), "holds a concrete Scroll");

	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	check(!holder.canHold(plain.get()), "refuses a plain Item (ref)");
	const spd::Ref<bags::Bag> nested = spd::makeRef<bags::Bag>();
	check(!holder.canHold(nested.get()),
	      "refuses a Bag even though Bag::canHold would accept it");
	check(!holder.canHold(nullptr), "refuses null like Java's instanceof");

	// Capacity: 19 non-stackable scrolls fill the holder, the 20th is refused.
	for (int i = 0; i < 19; ++i) {
		const spd::Ref<scrolls::ScrollOfIdentify> s = makeScroll();
		s->stackable = false;
		check(holder.canHold(s.get()), "scroll fits below capacity");
		holder.items.add(s);
	}
	checkEq(holder.items.size(), 19, "holder filled to capacity");
	const spd::Ref<scrolls::ScrollOfIdentify> overflow = makeScroll();
	overflow->stackable = false;
	check(!holder.canHold(overflow.get()), "full holder refuses a new scroll");
	check(holder.canHold(holder.items.get(0).get()),
	      "full holder still holds a scroll already inside");

	// Stackable similar scrolls still fit when full, via Bag's rule.
	const spd::Ref<scrolls::ScrollOfIdentify> similar = makeScroll();
	check(holder.canHold(similar.get()),
	      "stackable similar scroll fits when full");
}

void testMessages() {
	bags::ScrollHolder holder;
	checkStr(holder.name(), "scroll holder", "name");
	checkStr(holder.desc(), kDesc, "desc");
	checkStr(holder.title(), "scroll holder", "title without level/quantity");

	const spdn::messages::MessageClass* c = holder.messageClass();
	check(c != nullptr, "messageClass non-null");
	check(c != nullptr && c->name != nullptr &&
	          std::string(c->name) == kHolder,
	      "messageClass name is ScrollHolder");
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
	check(spd::findClass(kHolder) != nullptr, "registry resolves ScrollHolder");

	spd::Bundlable* const raw = spd::newInstance(kHolder);
	check(raw != nullptr, "newInstance(ScrollHolder)");
	if (raw == nullptr) {
		return;
	}
	const spd::Ref<bags::ScrollHolder> holder(
		static_cast<bags::ScrollHolder*>(raw));
	checkEq(holder->capacity(), 19, "registry instance has capacity 19");
	checkEq(holder->value(), 40, "registry instance has value 40");

	// duplicate() goes through the registry with the same class name.
	const spd::Ref<items::Item> dupe = holder->duplicate();
	check(dupe != nullptr, "duplicate through the registry");
	if (dupe != nullptr) {
		checkStr(spd::String(dupe->javaClassName()), kHolder,
		         "duplicate is a ScrollHolder");
		checkEq(static_cast<bags::ScrollHolder*>(dupe.get())->capacity(), 19,
		        "duplicate keeps capacity");
	}
}

void testBundle() {
	const spd::Ref<scrolls::ScrollOfIdentify> scroll = makeScroll();
	scroll->quantity(2);
	const spd::Ref<items::Item> plain = spd::makeRef<items::Item>();
	plain->level(2);
	plain->levelKnown = true;

	bags::ScrollHolder holder;
	holder.items.add(scroll);
	holder.items.add(plain);

	spd::Bundle bundle;
	holder.storeInBundle(bundle);
	check(bundle.contains("inventory"), "save has Bag's inventory key");

	std::string bytes;
	check(bundle.write(bytes), "bundle writes");
	spd::Bundle readBack;
	check(spd::Bundle::read(bytes, readBack), "bundle reads back");

	bags::ScrollHolder restored;
	restored.restoreFromBundle(readBack);
	checkEq(restored.items.size(), 2, "restored both entries");
	check(restored.items.get(0).get() != scroll.get(),
	      "restore rebuilds the scroll");
	check(restored.items.get(0)->isInstanceOf(kScrollOfIdentify),
	      "restored the scroll through the registry");
	checkEq(restored.items.get(0)->quantity(), 2, "restored scroll quantity");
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
		std::printf("test_scroll_holder: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_scroll_holder: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
