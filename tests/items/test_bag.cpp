// Unit tests for com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag.
//
// WHAT THIS PINS
//  1. Java's field defaults and the instance initializer: capacity 20, OPEN as
//     the default action, unique = true, isUpgradable false, isIdentified true,
//     and the (empty) message chain Bag -> Item -> java.lang.Object.
//  2. canHold: free space, the full-bag refusals, identity for an item already
//     inside, the always-true Bag branch, stackable-similar, and a subclass's
//     capacity() override. The LostInventory gate is checked with a real Char.
//  3. contains() is identity and recurses through nested bags.
//  4. The flattening iterator's Java order: an item, a nested bag, that bag's
//     contents, then the next outer item.
//  5. clear() and resurrect() (unique items survive, the rest are dropped).
//  6. onDetach(): owner = null and every contained item leaves the quickslot.
//  7. grabItems()'s representable paths (null owner, non-Hero owner, empty
//     source bag). The non-empty path reaches Item::detachAll, a loud stub.
//  8. execute(): quickUseItem is cleared, and AC_OPEN with items is the
//     documented headless no-op (WndQuickBag is UI-only).
//  9. targetingPos() delegates to quickUseItem when one is set.
// 10. The save format: Java's "inventory" key after Item's keys, a full JSON
//     round-trip with a nested bag, and an empty bag.
// 11. The class registry: Bag resolves to a Bag instance and isInstanceOf
//     answers for Bag and Item but not Dagger.
//
// NOT EXERCISED HERE: collect() and grabItems() on a non-empty bag abort at
// Item::collect/detachAll by design (see Bag.h); a fatal-path harness would be
// needed to observe them.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LostInventory.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace {

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace bags = items::bags;
namespace actors = spdn::actors;
namespace buffs = actors::buffs;

const char* const kBag = "com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";
const char* const kItem = "com.shatteredpixel.shatteredpixeldungeon.items.Item";
const char* const kDagger =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Dagger";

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

spd::Ref<items::Item> makeItem() {
	return spd::makeRef<items::Item>();
}

spd::Ref<bags::Bag> makeBag() {
	return spd::makeRef<bags::Bag>();
}

// Char is abstract (javaClassName() stays pure, like Actor's), so the owner
// tests use this minimal concrete stand-in.
class TestChar : public actors::Char {
public:
	const char* javaClassName() const override { return "com.test.TestChar"; }
};

// A concrete bag with a one-item capacity, exercising the virtual hook the
// real bags override.
class TinyBag : public bags::Bag {
public:
	int32_t capacity() override { return 1; }
};

// A quick-use item with a recognisable targeting answer.
class TargetingItem : public items::Item {
public:
	int32_t targetingPos(actors::hero::Hero*, int32_t) override { return 7; }
};

void testDefaultsAndIdentity() {
	bags::Bag bag;
	checkEq(bag.capacity(), 20, "default capacity is 20");
	checkEq(bag.items.size(), 0, "items start empty");
	check(bag.owner == nullptr, "owner starts null");
	check(bag.quickUseItem == nullptr, "quickUseItem starts null");
	checkEq(bag.image_, 0, "image keeps the base default (asset id not ported)");
	checkStr(bag.defaultAction(), bags::Bag::AC_OPEN, "default action is OPEN");
	checkStr(spd::String(bags::Bag::AC_OPEN), "OPEN", "AC_OPEN constant");
	check(bag.unique, "bags are unique");
	check(!bag.stackable, "bags do not stack");
	checkEq(bag.quantity(), 1, "bag quantity is 1");
	check(!bag.isUpgradable(), "bags are not upgradable");
	check(bag.isIdentified(), "bags are always identified");

	checkStr(spd::String(bag.javaClassName()), kBag, "Bag save name");
	check(bag.isInstanceOf(kBag), "Bag isInstanceOf Bag");
	check(bag.isInstanceOf(kItem), "Bag isInstanceOf Item");
	check(!bag.isInstanceOf(kDagger), "Bag is not a Dagger");
}

void testMessages() {
	bags::Bag bag;
	// The Java data has a name for Bag but no desc/ac_open.
	checkStr(bag.name(), "backpack", "Bag.name comes from the message data");
	checkStr(bag.desc(), spdn::messages::Messages::NO_TEXT_FOUND,
	         "Bag.desc has no message key");
	checkStr(bag.title(), "backpack", "title without level/quantity");
	checkStr(bag.actionName(bags::Bag::AC_OPEN, nullptr),
	         spdn::messages::Messages::NO_TEXT_FOUND,
	         "Bag has no ac_open message");

	const spdn::messages::MessageClass* c = bag.messageClass();
	check(c != nullptr, "messageClass non-null");
	check(c != nullptr && c->name != nullptr &&
	          std::string(c->name) == kBag,
	      "messageClass name is Bag");
	const spdn::messages::MessageClass* const itemClass =
		c != nullptr ? c->superclass : nullptr;
	check(itemClass != nullptr && std::string(itemClass->name) == kItem,
	      "Bag message superclass is Item");
	const spdn::messages::MessageClass* const objectClass =
		itemClass != nullptr ? itemClass->superclass : nullptr;
	check(objectClass != nullptr &&
	          std::string(objectClass->name) == "java.lang.Object",
	      "Item message superclass is Object");
}

void testCanHold() {
	bags::Bag bag;
	const spd::Ref<items::Item> existing = makeItem();
	check(bag.canHold(existing.get()), "empty bag holds an item");

	bag.items.add(existing);
	for (int i = 1; i < 20; ++i) {
		bag.items.add(makeItem());
	}
	checkEq(bag.items.size(), 20, "bag filled to capacity");
	check(!bag.canHold(makeItem().get()), "full bag refuses a new item");
	check(bag.canHold(existing.get()), "full bag still holds an item inside");

	// Stackable and similar to something inside -> still fits.
	const spd::Ref<items::Item> stack = makeItem();
	stack->stackable = true;
	check(bag.canHold(stack.get()), "stackable similar fits when full");

	// Stackable but a different class -> refused.
	const spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>();
	check(!bag.canHold(gold.get()), "stackable dissimilar is refused when full");

	// A Bag always fits (Java's `item instanceof Bag`).
	const spd::Ref<bags::Bag> nested = makeBag();
	check(bag.canHold(nested.get()), "a Bag fits even when full");

	TinyBag tiny;
	checkEq(tiny.capacity(), 1, "capacity override is virtual");
	const spd::Ref<items::Item> a = makeItem();
	const spd::Ref<items::Item> b = makeItem();
	check(tiny.canHold(a.get()), "tiny bag holds one item");
	tiny.items.add(a);
	check(!tiny.canHold(b.get()), "tiny bag refuses a second item");
	check(tiny.canHold(a.get()), "tiny bag still holds the first item");

	// LostInventory: with the debuff on the owner, only kept items fit.
	{
		const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
		const spd::Ref<buffs::LostInventory> lost =
			spd::makeRef<buffs::LostInventory>();
		check(lost->attachTo(*ch), "LostInventory attaches");
		bags::Bag owned;
		owned.owner = ch.get();
		const spd::Ref<items::Item> hidden = makeItem();
		check(!owned.canHold(hidden.get()),
		      "lost inventory hides ordinary items");
		hidden->keptThoughLostInvent = true;
		check(owned.canHold(hidden.get()),
		      "keptThroughLostInventory survives the debuff");
		owned.owner = nullptr;
		lost->detach();
	}
}

void testContains() {
	bags::Bag outer;
	const spd::Ref<items::Item> direct = makeItem();
	const spd::Ref<bags::Bag> inner = makeBag();
	const spd::Ref<items::Item> nested = makeItem();
	inner->items.add(nested);
	outer.items.add(direct);
	outer.items.add(inner);

	check(outer.contains(direct.get()), "contains a direct item");
	check(outer.contains(nested.get()), "contains recurses into a nested bag");
	check(inner->contains(nested.get()), "nested bag contains its item");
	check(!outer.contains(makeItem().get()), "does not contain an unrelated item");

	// Identity, not similarity: same class, different object.
	const spd::Ref<items::Item> sameClass = makeItem();
	check(!outer.contains(sameClass.get()), "contains is reference identity");
}

void testIterator() {
	const spd::Ref<items::Item> a = makeItem();
	const spd::Ref<bags::Bag> inner = makeBag();
	const spd::Ref<items::Item> b = makeItem();
	const spd::Ref<items::Item> c = makeItem();
	inner->items.add(b);

	bags::Bag outer;
	outer.items.add(a);
	outer.items.add(inner);
	outer.items.add(c);

	std::vector<spd::Ref<items::Item>> seen;
	for (bags::Bag::ItemIterator it = outer.iterator(); it.hasNext();) {
		seen.push_back(it.next());
	}

	// Java order: a, the nested bag itself, its content b, then c.
	checkEq(static_cast<long long>(seen.size()), 4, "iterator yields four items");
	check(seen[0] == a, "iterator item 0 is a");
	check(seen[1].get() == inner.get(), "iterator item 1 is the nested bag");
	check(seen[2] == b, "iterator item 2 is the nested bag's item");
	check(seen[3] == c, "iterator item 3 is c");

	bags::Bag empty;
	bags::Bag::ItemIterator emptyIt = empty.iterator();
	check(!emptyIt.hasNext(), "empty bag iterator has no next");
}

void testClearAndResurrect() {
	bags::Bag bag;
	const spd::Ref<items::Item> plain = makeItem();
	const spd::Ref<items::Item> uniqueItem = makeItem();
	uniqueItem->unique = true;
	const spd::Ref<bags::Bag> nested = makeBag();  // bags are unique
	bag.items.add(plain);
	bag.items.add(uniqueItem);
	bag.items.add(nested);

	bag.resurrect();
	checkEq(bag.items.size(), 2, "resurrect keeps unique items");
	check(bag.items.get(0) == uniqueItem, "unique item order preserved");
	check(bag.items.get(1).get() == nested.get(), "nested bag survives");

	bag.clear();
	check(bag.items.isEmpty(), "clear empties the bag");
}

void testOnDetach() {
	spdn::Dungeon::quickslot.reset();
	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	bags::Bag bag;
	const spd::Ref<items::Item> item = makeItem();
	bag.items.add(item);
	bag.owner = ch.get();
	spdn::Dungeon::quickslot.setSlot(2, item);
	check(spdn::Dungeon::quickslot.getItem(2) == item, "quickslot holds item");

	bag.onDetach();
	check(bag.owner == nullptr, "onDetach clears owner");
	check(spdn::Dungeon::quickslot.getItem(2) == nullptr,
	      "onDetach clears contained items from the quickslot");
	spdn::Dungeon::quickslot.reset();
}

void testGrabItemsRepresentable() {
	bags::Bag bag;
	bags::Bag emptySource;
	bag.grabItems(&emptySource);
	checkEq(bag.items.size(), 0, "grabItems on an empty bag is a no-op");

	const spd::Ref<TestChar> ch = spd::makeRef<TestChar>();
	bag.owner = ch.get();
	bag.grabItems();  // non-Hero owner: Java's condition is false
	checkEq(bag.items.size(), 0, "grabItems with a non-Hero owner is a no-op");
	bag.owner = nullptr;
	bag.grabItems();  // null owner
	checkEq(bag.items.size(), 0, "grabItems with no owner is a no-op");
}

void testExecuteAndTargeting() {
	const spd::Ref<bags::Bag> bag = makeBag();
	const spd::ArrayList<spd::String> actions = bag->actions(nullptr);
	checkEq(actions.size(), 2, "Bag inherits Item's two actions");
	checkStr(actions.get(0), items::Item::AC_DROP, "action 0 is DROP");
	checkStr(actions.get(1), items::Item::AC_THROW, "action 1 is THROW");

	bag->quickUseItem = makeItem();
	bag->execute(nullptr, bags::Bag::AC_OPEN);
	check(bag->quickUseItem == nullptr, "execute clears quickUseItem");

	// Non-empty bag + OPEN: the WndQuickBag branch is UI-only and a no-op.
	bag->items.add(makeItem());
	bag->execute(nullptr, bags::Bag::AC_OPEN);
	checkEq(bag->items.size(), 1, "open leaves the contents alone");

	const spd::Ref<TargetingItem> target = spd::makeRef<TargetingItem>();
	bag->quickUseItem = target;
	checkEq(bag->targetingPos(nullptr, 0), 7,
	        "targetingPos delegates to quickUseItem");
}

void testBundle() {
	const spd::Ref<items::Item> a = makeItem();
	a->quantity(3);
	a->level(2);
	a->levelKnown = true;

	const spd::Ref<bags::Bag> inner = makeBag();
	const spd::Ref<items::Item> b = makeItem();
	b->quantity(5);
	inner->items.add(b);

	bags::Bag bag;
	bag.items.add(a);
	bag.items.add(inner);

	spd::Bundle bundle;
	bag.storeInBundle(bundle);

	const std::vector<std::string> keys = bundle.getKeys();
	checkEq(static_cast<long long>(keys.size()), 7,
	        "Item's six keys plus inventory");
	check(keys.back() == "inventory", "inventory is written last");
	check(bundle.contains("inventory"), "save has the inventory key");

	// Full JSON round-trip, so the collection entries are rebuilt through the
	// class registry instead of aliasing the old objects.
	std::string bytes;
	check(bundle.write(bytes), "bundle writes");
	spd::Bundle readBack;
	check(spd::Bundle::read(bytes, readBack), "bundle reads back");

	bags::Bag restored;
	restored.restoreFromBundle(readBack);

	// Java's restore asks each saved entry to collect into the bag graph, and
	// Bag.collect() runs grabItems() on the destination first: the nested bag
	// (restored second) absorbs the plain item restored first, so the outer
	// bag ends up holding only the nested bag.
	checkEq(restored.items.size(), 1,
	        "the outer bag holds only the nested bag");
	check(restored.items.get(0)->isInstanceOf(kBag),
	      "the restored entry is the nested bag");
	bags::Bag* const restoredInner =
		static_cast<bags::Bag*>(restored.items.get(0).get());
	checkEq(restoredInner->items.size(), 2,
	        "the nested bag absorbed the earlier item");

	// Item::collect sorts with a stable sort, and the two plain Items compare
	// equal, so insertion order is kept: the nested bag's own saved item
	// first, the absorbed one second.
	check(restoredInner->items.get(0) != b,
	      "restore rebuilds the nested item object");
	checkEq(restoredInner->items.get(0)->quantity(), 5,
	        "nested item quantity restored");
	check(restoredInner->items.get(1) != a,
	      "restore rebuilds the absorbed item object");
	checkEq(restoredInner->items.get(1)->quantity(), 3,
	        "absorbed item quantity restored");
	checkEq(restoredInner->items.get(1)->level(), 2,
	        "absorbed item level restored");
	check(restoredInner->items.get(1)->levelKnown,
	      "absorbed item levelKnown restored");

	// An empty bag still writes the (empty) collection and restores empty.
	bags::Bag empty;
	spd::Bundle emptyBundle;
	empty.storeInBundle(emptyBundle);
	check(emptyBundle.contains("inventory"),
	      "empty bag still writes the inventory key");
	bags::Bag emptyRestored;
	emptyRestored.restoreFromBundle(emptyBundle);
	checkEq(emptyRestored.items.size(), 0, "empty bag restores empty");
}

void testRegistry() {
	check(spd::findClass(kBag) != nullptr, "Bag is registered");
	spd::Bundlable* const raw = spd::newInstance(kBag);
	check(raw != nullptr, "registry constructs Bag");
	check(raw != nullptr && std::string(raw->javaClassName()) == kBag,
	      "registry instance is a Bag");
	delete raw;
}

}  // namespace

int main() {
	testDefaultsAndIdentity();
	testMessages();
	testCanHold();
	testContains();
	testIterator();
	testClearAndResurrect();
	testOnDetach();
	testGrabItemsRepresentable();
	testExecuteAndTargeting();
	testBundle();
	testRegistry();

	if (g_failures == 0) {
		std::printf("test_bag: all %d checks passed\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_bag: %d of %d checks FAILED\n", g_failures,
	             g_checks);
	return 1;
}
