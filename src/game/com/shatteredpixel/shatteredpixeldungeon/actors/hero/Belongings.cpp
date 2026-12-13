// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// Belongings (SPN v4.0.3), HEADLESS CORE. See Belongings.h.

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {

namespace items_ns = spd::game::com::shatteredpixel::shatteredpixeldungeon::items;

namespace {
// Java's bundle keys, verbatim (:168-174).
constexpr const char* WEAPON = "weapon";
constexpr const char* ARMOR = "armor";
constexpr const char* ARTIFACT = "artifact";
constexpr const char* MISC = "misc";
constexpr const char* RING = "ring";
constexpr const char* SECOND_WEP = "second_wep";
// Item.java's backpack list key (Bag.java:160 `bundle.put(ITEMS, items)`).
constexpr const char* ITEMS = "items";
}  // namespace

Belongings::Belongings(Hero* owner) : owner_(owner) {}

// ---------------------------------------------------------------------------
// Slot accessors (:102-164).
// ---------------------------------------------------------------------------

spd::Ref<items_ns::KindOfWeapon> Belongings::attackingWeapon() const {
	if (thrownWeapon != nullptr) return thrownWeapon;
	if (abilityWeapon != nullptr) return abilityWeapon;
	return weapon();
}

void Belongings::lostInventory(bool val) {
	lostInvent = val;
}

bool Belongings::lostInventory() const {
	return lostInvent;
}

spd::Ref<items_ns::KindOfWeapon> Belongings::weapon() const {
	if (!lostInventory() ||
	    (weapon_ != nullptr && weapon_->keptThroughLostInventory())) {
		return weapon_;
	}
	return nullptr;
}

spd::Ref<items_ns::armor::Armor> Belongings::armor() const {
	if (!lostInventory() ||
	    (armor_ != nullptr && armor_->keptThroughLostInventory())) {
		return armor_;
	}
	return nullptr;
}

// Artifact/KindofMisc/Ring are unported: with no lost inventory the raw slot
// is Java's answer; with lost inventory the keptThroughLostInventory() filter
// cannot be evaluated on an incomplete type, so a non-null slot refuses.
spd::Ref<items_ns::Artifact> Belongings::artifact() const {
	if (!lostInventory()) return artifact_;
	if (artifact_ != nullptr) {
		items_ns::unportedMethod("Belongings::artifact()",
		                         "Artifact::keptThroughLostInventory()");
	}
	return nullptr;
}

spd::Ref<items_ns::KindofMisc> Belongings::misc() const {
	if (!lostInventory()) return misc_;
	if (misc_ != nullptr) {
		items_ns::unportedMethod("Belongings::misc()",
		                         "KindofMisc::keptThroughLostInventory()");
	}
	return nullptr;
}

spd::Ref<items_ns::Ring> Belongings::ring() const {
	if (!lostInventory()) return ring_;
	if (ring_ != nullptr) {
		items_ns::unportedMethod("Belongings::ring()",
		                         "Ring::keptThroughLostInventory()");
	}
	return nullptr;
}

spd::Ref<items_ns::KindOfWeapon> Belongings::secondWep() const {
	if (!lostInventory() ||
	    (secondWep_ != nullptr && secondWep_->keptThroughLostInventory())) {
		return secondWep_;
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// Iteration helpers (:254-313, :417-481).
// ---------------------------------------------------------------------------

// Java's `equipped[index]` array order: weapon, armor, artifact, misc, ring,
// secondWep (:428). Indices 2..4 are the unported slot types; a non-null one
// cannot be handed out as an Item (incomplete type), so it refuses.
spd::Ref<items_ns::Item> Belongings::equippedAt(int32_t index) const {
	switch (index) {
	case 0:
		return weapon_;
	case 1:
		return armor_;
	case 2:
		if (artifact_ != nullptr) {
			items_ns::unportedMethod("Belongings::equipped[artifact]",
			                         "Artifact");
		}
		return nullptr;
	case 3:
		if (misc_ != nullptr) {
			items_ns::unportedMethod("Belongings::equipped[misc]",
			                         "KindofMisc");
		}
		return nullptr;
	case 4:
		if (ring_ != nullptr) {
			items_ns::unportedMethod("Belongings::equipped[ring]", "Ring");
		}
		return nullptr;
	case 5:
		return secondWep_;
	default:
		spd::throwJavaException("IndexOutOfBoundsException",
		                        "Belongings::equippedAt(%d)", index);
	}
}

spd::Ref<items_ns::Item> Belongings::getItem(const char* javaClassName) {
	const bool lost = lostInventory();

	for (int32_t i = 0; i < 6; ++i) {
		const spd::Ref<items_ns::Item> item = equippedAt(i);
		if (item == nullptr) continue;
		if (item->isInstanceOf(javaClassName)) {
			if (!lost || item->keptThroughLostInventory()) return item;
		}
	}
	for (const spd::Ref<items_ns::Item>& item : backpackItems) {
		if (item->isInstanceOf(javaClassName)) {
			if (!lost || item->keptThroughLostInventory()) return item;
		}
	}
	return nullptr;
}

bool Belongings::contains(const items_ns::Item* contains) {
	const bool lost = lostInventory();

	for (int32_t i = 0; i < 6; ++i) {
		const spd::Ref<items_ns::Item> item = equippedAt(i);
		if (item.get() == contains) {
			if (!lost || item->keptThroughLostInventory()) return true;
		}
	}
	for (const spd::Ref<items_ns::Item>& item : backpackItems) {
		if (item.get() == contains) {
			if (!lost || item->keptThroughLostInventory()) return true;
		}
	}
	return false;
}

spd::Ref<items_ns::Item> Belongings::getSimilar(
	const items_ns::Item* similar) {
	const bool lost = lostInventory();

	// Java's condition order is `similar != item && similar.isSimilar(item)`:
	// a null `similar` is only dereferenced when an item exists (an empty
	// belongings returns null without an NPE). The helper preserves that.
	auto matches = [similar](const items_ns::Item& item) {
		if (similar == nullptr) {
			spd::throwJavaException("NullPointerException",
			                        "Belongings::getSimilar(null)");
		}
		return similar->isSimilar(item);
	};

	for (int32_t i = 0; i < 6; ++i) {
		const spd::Ref<items_ns::Item> item = equippedAt(i);
		if (item == nullptr) continue;
		if (similar != item.get() && matches(*item)) {
			if (!lost || item->keptThroughLostInventory()) return item;
		}
	}
	for (const spd::Ref<items_ns::Item>& item : backpackItems) {
		if (similar != item.get() && matches(*item)) {
			if (!lost || item->keptThroughLostInventory()) return item;
		}
	}
	return nullptr;
}

void Belongings::clear() {
	backpackItems.clear();
	weapon_ = secondWep_ = nullptr;
	armor_ = nullptr;
	artifact_ = nullptr;
	misc_ = nullptr;
	ring_ = nullptr;
}

// ---------------------------------------------------------------------------
// Iterator (:417-481).
// ---------------------------------------------------------------------------

Belongings::ItemIterator::ItemIterator(Belongings& owner) : owner_(owner) {
	for (int32_t i = 0; i < 6; ++i) {
		equipped_[i] = owner_.equippedAt(i);
	}
}

bool Belongings::ItemIterator::hasNext() {
	for (int32_t i = index; i < backpackIndex; ++i) {
		if (equipped_[i] != nullptr) return true;
	}
	return backpackCursor <
	       static_cast<size_t>(owner_.backpackItems.size());
}

spd::Ref<items_ns::Item> Belongings::ItemIterator::next() {
	while (index < backpackIndex) {
		const spd::Ref<items_ns::Item> item =
			equipped_[static_cast<size_t>(index++)];
		if (item != nullptr) return item;
	}
	if (backpackCursor >=
	    static_cast<size_t>(owner_.backpackItems.size())) {
		// java.util.Iterator.next on exhaustion.
		spd::throwJavaException("NoSuchElementException",
		                        "Belongings::ItemIterator::next()");
	}
	lastBackpack = backpackCursor;
	hasLastBackpack = true;
	return owner_.backpackItems.get(static_cast<int>(backpackCursor++));
}

void Belongings::ItemIterator::remove() {
	// Java's switch is on `index`, which next() has already advanced past the
	// element it returned -- so after next() handed out equipped[0] this
	// clears equipped[1] (armor). That is a Java quirk of this iterator, kept
	// verbatim on purpose.
	switch (index) {
	case 0:
		equipped_[0] = nullptr;
		owner_.weapon_ = nullptr;
		break;
	case 1:
		equipped_[1] = nullptr;
		owner_.armor_ = nullptr;
		break;
	case 2:
		equipped_[2] = nullptr;
		owner_.artifact_ = nullptr;
		break;
	case 3:
		equipped_[3] = nullptr;
		owner_.misc_ = nullptr;
		break;
	case 4:
		equipped_[4] = nullptr;
		owner_.ring_ = nullptr;
		break;
	case 5:
		equipped_[5] = nullptr;
		owner_.secondWep_ = nullptr;
		break;
	default:
		if (!hasLastBackpack) {
			spd::throwJavaException("IllegalStateException",
			                        "Belongings::ItemIterator::remove()");
		}
		owner_.backpackItems.remove(static_cast<int32_t>(lastBackpack));
		backpackCursor = lastBackpack;
		hasLastBackpack = false;
		break;
	}
}

Belongings::ItemIterator Belongings::iterator() {
	return ItemIterator(*this);
}

// ---------------------------------------------------------------------------
// Save (:176-214).
// ---------------------------------------------------------------------------

// Java writes the Backpack bundle first (Bag/Item superclass fields plus the
// item list), then the six slots. The Backpack's Bag superclass is unported,
// so this port writes none of it: an empty backpack is the only representable
// state and a non-empty one refuses loudly. The six slot keys are Java's
// verbatim; a null slot writes nothing, exactly like Java's put(key, null).
void Belongings::storeInBundle(spd::Bundle& bundle) const {
	if (!backpackItems.isEmpty()) {
		items_ns::unportedMethod("Belongings::storeInBundle(backpack)",
		                         "Bag");
	}

	bundle.putBundlable(WEAPON, weapon_.get());
	bundle.putBundlable(ARMOR, armor_.get());
	if (artifact_ != nullptr) {
		items_ns::unportedMethod("Belongings::storeInBundle(artifact)",
		                         "Artifact");
	}
	if (misc_ != nullptr) {
		items_ns::unportedMethod("Belongings::storeInBundle(misc)",
		                         "KindofMisc");
	}
	if (ring_ != nullptr) {
		items_ns::unportedMethod("Belongings::storeInBundle(ring)", "Ring");
	}
	bundle.putBundlable(SECOND_WEP, secondWep_.get());
}

void Belongings::restoreFromBundle(spd::Bundle& bundle) {
	// Java: Belongings.bundleRestoring = true; backpack.clear();
	// backpack.restoreFromBundle(bundle); -- the quickslot hint read by
	// Item::restoreFromBundle is documented in Item.cpp. The Bag superclass
	// block is unported; backpack contents are refused.
	if (bundle.contains(ITEMS)) {
		const std::vector<spd::Bundlable*> contents =
			bundle.getCollection(ITEMS);
		if (!contents.empty()) {
			items_ns::unportedMethod("Belongings::restoreFromBundle(backpack)",
			                         "Bag::collect");
		}
	}

	// Java blindly casts the bundle result like this; a save naming the wrong
	// class was a ClassCastException there and is a corrupt save here.
	auto adoptWeapon = [](spd::Bundlable* raw) -> spd::Ref<items_ns::KindOfWeapon> {
		if (raw == nullptr) return nullptr;
		return spd::Ref<items_ns::KindOfWeapon>(
			static_cast<items_ns::KindOfWeapon*>(raw));
	};

	weapon_ = adoptWeapon(bundle.get(WEAPON));
	if (weapon() != nullptr) weapon()->activate(owner_);

	armor_ = spd::Ref<items_ns::armor::Armor>(
		static_cast<items_ns::armor::Armor*>(bundle.get(ARMOR)));
	if (armor() != nullptr) armor()->activate(owner_);

	if (bundle.contains(ARTIFACT)) {
		items_ns::unportedMethod("Belongings::restoreFromBundle(artifact)",
		                         "Artifact");
	}
	if (bundle.contains(MISC)) {
		items_ns::unportedMethod("Belongings::restoreFromBundle(misc)",
		                         "KindofMisc");
	}
	if (bundle.contains(RING)) {
		items_ns::unportedMethod("Belongings::restoreFromBundle(ring)", "Ring");
	}

	secondWep_ = adoptWeapon(bundle.get(SECOND_WEP));
	if (secondWep() != nullptr) secondWep()->activate(owner_);

	// Java: bundleRestoring = false;
}

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
