// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag
// (SPN v4.0.3), implementation. Bag.h owns the port's scope, the stub policy
// and the representation decisions; the bodies cite the Java lines that could
// drift.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"

#include <cstring>
#include <memory>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndQuickBag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bags {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";
const char* const kLostInventory =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";

// Java (:155): private static final String ITEMS = "inventory";
const char* const ITEMS = "inventory";

}  // namespace

// Java's instance initializer (:42-48). `image = 11` is an ItemSpriteSheet
// asset id and keeps the base default (see Bag.h).
Bag::Bag() {
	defaultAction_ = AC_OPEN;
	unique = true;
}

// Java (:54-56): 20 is the default container size.
int32_t Bag::capacity() {
	return 20;
}

// Java (:61-68): while an item is quick-used the bag takes on its targeting
// properties.
int32_t Bag::targetingPos(actors::hero::Hero* user, int32_t dst) {
	if (quickUseItem != nullptr) {
		return quickUseItem->targetingPos(user, dst);
	}
	return Item::targetingPos(user, dst);
}

// Java (:70-81). quickUseItem is dropped on every action, exactly like Java.
void Bag::execute(actors::hero::Hero* hero, const spd::String& action) {
	quickUseItem = nullptr;

	Item::execute(hero, action);

	if (action.equals(AC_OPEN) && !items.isEmpty()) {
		if (scenes::GameScene::scene != nullptr) {
			scenes::GameScene::show(spd::makeRef<windows::WndQuickBag>(this));
		}
	}
}

// Java (:83-103). grabItems() and the quickslot pass are real; the
// achievement hook in the Java tail needs Badges, which is unported.
bool Bag::collect(Bag* container) {

	grabItems(container);

	// If there are any quickslot placeholders that match items in this bag,
	// assign them.
	for (const spd::Ref<Item>& item : items) {
		Dungeon::quickslot.replacePlaceholder(item);
	}

	if (Item::collect(container)) {
		owner = container->owner;
		Badges::validateAllBagsBought(*this);
		return true;
	}
	return false;
}

// Java (:105-112). Fully ported.
void Bag::onDetach() {
	owner = nullptr;
	for (const spd::Ref<Item>& item : items) {
		Dungeon::quickslot.clearItem(item);
	}
	updateQuickslot();
}

// Java (:114-118). The Hero owner moves the bag's contents to the backpack.
void Bag::grabItems() {
	if (owner == nullptr) {
		return;
	}
	actors::hero::Hero* const hero = owner->asHero();
	if (hero == nullptr) {
		return;  // Java's `owner instanceof Hero` is false
	}
	if (this == &hero->belongings.backpack) {
		return;
	}
	grabItems(&hero->belongings.backpack);
}

// Java (:120-133). The Java body verbatim over Item's ported
// detachAll()/collect().
void Bag::grabItems(Bag* container) {
	if (container == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Bag::grabItems(null): Java NPE'd at container.items");
	}
	// Java: container.items.toArray(new Item[0]) -- a snapshot, so items may
	// move out of the container while it is being walked.
	for (const spd::Ref<Item>& item : container->items.toArray()) {
		if (canHold(item.get())) {
			const int32_t slot = Dungeon::quickslot.getSlot(item);
			item->detachAll(container);
			if (!item->collect(this)) {
				item->collect(container);
			}
			if (slot != -1) {
				Dungeon::quickslot.setSlot(slot, item);
			}
		}
	}
}

// Java (:135-143).
bool Bag::isUpgradable() {
	return false;
}

bool Bag::isIdentified() {
	return true;
}

// Java (:145-147).
void Bag::clear() {
	items.clear();
}

// Java (:149-153). The toArray snapshot is Java's (removing while iterating
// the live list would be a concurrent-modification error there too).
void Bag::resurrect() {
	for (const spd::Ref<Item>& item : items.toArray()) {
		if (!item->unique) {
			items.remove(item);
		}
	}
}

// Java (:155-161).
void Bag::storeInBundle(spd::Bundle& bundle) const {
	Item::storeInBundle(bundle);

	std::vector<spd::Bundlable*> itemsOut;
	itemsOut.reserve(static_cast<size_t>(items.size()));
	for (const spd::Ref<Item>& item : items) {
		itemsOut.push_back(item.get());
	}
	bundle.putCollection(ITEMS, itemsOut);
}

// Java (:163-180): every saved item is collected into this bag graph
// (nested bags included) and only force-added when collect() refuses -- e.g.
// when an item's category changed after an update and no bag takes it.
// Restoring a nested bag also lets it absorb earlier entries through
// Bag::grabItems, exactly like Java.
void Bag::restoreFromBundle(spd::Bundle& bundle) {
	Item::restoreFromBundle(bundle);

	loading = true;
	for (spd::Bundlable* b : bundle.getCollection(ITEMS)) {
		if (b == nullptr) {
			continue;
		}
		// getCollection() hands over owned raw pointers; adopt each one
		// immediately (the Heap::restoreFromBundle pattern).
		const spd::Ref<Item> item(static_cast<Item*>(b));
		if (!item->collect(this)) {
			// force-add the item if necessary, such as if its item category
			// changed after an update
			items.add(item);
		}
	}
	loading = false;
}

// Java (:182-191): identity, and bags are searched recursively.
bool Bag::contains(const Item* item) const {
	for (const spd::Ref<Item>& i : items) {
		if (i.get() == item) {
			return true;
		}
		if (i->isInstanceOf(kName) &&
		    static_cast<const Bag*>(i.get())->contains(item)) {
			return true;
		}
	}
	return false;
}

// Java (:193-209).
bool Bag::canHold(Item* item) {
	if (item == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "Bag::canHold(null): Java NPE'd at item");
	}

	if (!loading && owner != nullptr &&
	    owner->buff(kLostInventory) != nullptr &&
	    !item->keptThroughLostInventory()) {
		return false;
	}

	// Java: items.contains(item) -- ArrayList.contains uses equals(), and
	// Item does not override equals, so this is reference identity.
	for (const spd::Ref<Item>& i : items) {
		if (i.get() == item) {
			return true;
		}
	}

	if (item->isInstanceOf(kName) || items.size() < capacity()) {
		return true;
	}

	if (item->stackable) {
		for (const spd::Ref<Item>& i : items) {
			if (item->isSimilar(*i)) {
				return true;
			}
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// ItemIterator (:211-257).
// ---------------------------------------------------------------------------

Bag::ItemIterator::ItemIterator(Bag& bag) : bag_(&bag) {}

bool Bag::ItemIterator::hasNext() {
	if (nested_ != nullptr) {
		return nested_->hasNext() || index_ < bag_->items.size();
	}
	return index_ < bag_->items.size();
}

spd::Ref<Item> Bag::ItemIterator::next() {
	if (nested_ != nullptr && nested_->hasNext()) {
		return nested_->next();
	}

	nested_ = nullptr;

	// Java: items.get(index++) -- the compat list throws IndexOutOfBounds for
	// a next() past the end, exactly like java.util.ArrayList.
	const spd::Ref<Item> item = bag_->items.get(index_++);
	if (item->isInstanceOf(kName)) {
		nested_ = std::make_unique<ItemIterator>(static_cast<Bag&>(*item));
	}
	return item;
}

// Java's exact body. next() already incremented index_, so remove() deletes
// the element AFTER the last one returned (or runs off the end) -- a Java bug
// this port preserves instead of silently fixing.
void Bag::ItemIterator::remove() {
	if (nested_ != nullptr) {
		nested_->remove();
	} else {
		bag_->items.remove(index_);
	}
}

Bag::ItemIterator Bag::iterator() {
	return ItemIterator(*this);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* Bag::javaClassName() const {
	return kName;
}

const messages::MessageClass* Bag::staticMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kItemClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Item", &kObjectClass};
	static const messages::MessageClass kBagClass{kName, &kItemClass};
	return &kBagClass;
}

const messages::MessageClass* Bag::messageClass() const {
	return staticMessageClass();
}

bool Bag::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Item::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag", Bag);

}  // namespace

}  // namespace bags
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
