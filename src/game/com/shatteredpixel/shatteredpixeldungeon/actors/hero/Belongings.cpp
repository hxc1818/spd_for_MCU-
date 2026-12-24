// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// Belongings (SPN v4.0.3), HEADLESS CORE. See Belongings.h.

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/Random.h"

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
// Java's `item instanceof Bag`.
constexpr const char* BAG_NAME =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.Bag";
// Java: Wand.Charger.class (the buff charge() iterates).
constexpr const char* WAND_CHARGER_NAME =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand$Charger";
// Java: LostInventory.class (randomUnequipped() consults it).
constexpr const char* LOST_INVENTORY_NAME =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LostInventory";

// Applies the quickslotpos hint Item::restoreFromBundle stashed while this
// belongings was restoring: now that the bag graph owns a spd::Ref, Java's
// inline Dungeon.quickslot.setSlot(slot, item) (Item.java:621) can run. See
// Belongings.h for the mechanism.
void restoreQuickslotHint(const spd::Ref<items_ns::Item>& item) {
	if (item == nullptr) return;
	const int32_t slot = item->takeQuickslotHint();
	if (slot != -1) {
		Dungeon::quickslot.setSlot(slot, item);
	}
}
}  // namespace

Belongings::Belongings(Hero* owner) : owner_(owner) {
	// Java (:78-79): backpack = new Backpack(); backpack.owner = owner;
	backpack.owner = owner;
}

Belongings::Backpack::Backpack() {
	image_ = spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::BACKPACK;
}

// Java (:58-70): the base capacity, one extra slot per contained bag, one
// less while the hero's second weapon occupies a slot.
int32_t Belongings::Backpack::capacity() {
	int32_t cap = Bag::capacity();
	for (const spd::Ref<items_ns::Item>& item : items) {
		if (item->isInstanceOf(BAG_NAME)) {
			cap++;
		}
	}
	if (Dungeon::hero != nullptr &&
	    Dungeon::hero->belongings.secondWep_ != nullptr) {
		cap--;
	}
	return cap;
}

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

// Java: public int charge( float charge ) (:405-415)
int Belongings::charge(float charge) {
	int count = 0;
	for (const spd::Ref<buffs::Buff>& b : owner_->buffs(WAND_CHARGER_NAME)) {
		static_cast<items_ns::wands::Wand::Charger*>(b.get())
			->gainCharge(charge);
		count++;
	}
	return count;
}

// Java: public Item randomUnequipped() (:399-403)
spd::Ref<items_ns::Item> Belongings::randomUnequipped() {
	if (owner_->buff(LOST_INVENTORY_NAME) != nullptr) return nullptr;

	// Random::element(vector) returns a pointer (nullptr on an empty vector),
	// Java's null-for-empty element.
	const spd::Ref<items_ns::Item>* const picked =
		spd::game::com::watabou::utils::Random::element(backpack.items.vec());
	return (picked != nullptr) ? *picked : nullptr;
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

spd::Ref<items_ns::artifacts::Artifact> Belongings::artifact() const {
	if (!lostInventory() ||
	    (artifact_ != nullptr && artifact_->keptThroughLostInventory())) {
		return artifact_;
	}
	return nullptr;
}

spd::Ref<items_ns::KindofMisc> Belongings::misc() const {
	if (!lostInventory() ||
	    (misc_ != nullptr && misc_->keptThroughLostInventory())) {
		return misc_;
	}
	return nullptr;
}

spd::Ref<items_ns::rings::Ring> Belongings::ring() const {
	if (!lostInventory() ||
	    (ring_ != nullptr && ring_->keptThroughLostInventory())) {
		return ring_;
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
// secondWep (:428).
spd::Ref<items_ns::Item> Belongings::equippedAt(int32_t index) const {
	switch (index) {
	case 0:
		return weapon_;
	case 1:
		return armor_;
	case 2:
		return artifact_;
	case 3:
		return misc_;
	case 4:
		return ring_;
	case 5:
		return secondWep_;
	default:
		spd::throwJavaException("IndexOutOfBoundsException",
		                        "Belongings::equippedAt(%d)", index);
	}
}

// Java (:238-251): the backpack, then every Bag the iterator reaches. The
// iterator walks the raw equipped slots and the backpack (no lost-inventory
// filter), exactly like Java's for-each.
std::vector<items_ns::bags::Bag*> Belongings::getBags() {
	std::vector<items_ns::bags::Bag*> result;
	result.push_back(&backpack);

	for (ItemIterator it = iterator(); it.hasNext();) {
		const spd::Ref<items_ns::Item> item = it.next();
		if (item != nullptr && item->isInstanceOf(BAG_NAME)) {
			result.push_back(static_cast<items_ns::bags::Bag*>(item.get()));
		}
	}

	return result;
}

// Java (:254-267): the first item in `this` that is an instance of the class.
spd::Ref<items_ns::Item> Belongings::getItem(const char* javaClassName) {
	const bool lost = lostInventory();

	for (ItemIterator it = iterator(); it.hasNext();) {
		const spd::Ref<items_ns::Item> item = it.next();
		if (item->isInstanceOf(javaClassName)) {
			if (!lost || item->keptThroughLostInventory()) return item;
		}
	}
	return nullptr;
}

// Java (:285-298): identity, over `this`.
bool Belongings::contains(const items_ns::Item* contains) {
	const bool lost = lostInventory();

	for (ItemIterator it = iterator(); it.hasNext();) {
		const spd::Ref<items_ns::Item> item = it.next();
		if (item.get() == contains) {
			if (!lost || item->keptThroughLostInventory()) return true;
		}
	}
	return false;
}

// Java (:300-313): the first *other* item that similar.isSimilar().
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

	for (ItemIterator it = iterator(); it.hasNext();) {
		const spd::Ref<items_ns::Item> item = it.next();
		if (similar != item.get() && matches(*item)) {
			if (!lost || item->keptThroughLostInventory()) return item;
		}
	}
	return nullptr;
}

void Belongings::clear() {
	backpack.clear();
	weapon_ = secondWep_ = nullptr;
	armor_ = nullptr;
	artifact_ = nullptr;
	misc_ = nullptr;
	ring_ = nullptr;
}

// Java (:225-236). The bundle read constructs the saved armor through the
// registry, exactly like Java's deserialization; a wrong saved class was a
// ClassCastException there and is the static_cast's precondition here.
void Belongings::preview(GamesInProgress::Info& info, spd::Bundle& bundle) {
	if (bundle.contains(ARMOR)) {
		const spd::Ref<items_ns::armor::Armor> armor(
			static_cast<items_ns::armor::Armor*>(bundle.get(ARMOR)));
		if (armor->isInstanceOf(
				"com.shatteredpixel.shatteredpixeldungeon.items.armor."
				"ClassArmor")) {
			info.armorTier = 6;
		} else {
			info.armorTier = armor->tier;
		}
	} else {
		info.armorTier = 0;
	}
}

// ---------------------------------------------------------------------------
// Iterator (:417-481).
// ---------------------------------------------------------------------------

Belongings::ItemIterator::ItemIterator(Belongings& owner)
	: owner_(owner), backpackIterator(owner.backpack.iterator()) {
	for (int32_t i = 0; i < 6; ++i) {
		equipped_[i] = owner_.equippedAt(i);
	}
}

bool Belongings::ItemIterator::hasNext() {
	for (int32_t i = index; i < backpackIndex; ++i) {
		if (equipped_[i] != nullptr) return true;
	}
	return backpackIterator.hasNext();
}

spd::Ref<items_ns::Item> Belongings::ItemIterator::next() {
	while (index < backpackIndex) {
		const spd::Ref<items_ns::Item> item =
			equipped_[static_cast<size_t>(index++)];
		if (item != nullptr) return item;
	}
	return backpackIterator.next();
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
		backpackIterator.remove();
		break;
	}
}

Belongings::ItemIterator Belongings::iterator() {
	return ItemIterator(*this);
}

// ---------------------------------------------------------------------------
// Save (:176-214).
// ---------------------------------------------------------------------------

// Java (:176-186): the Backpack bundle first (Bag/Item superclass fields plus
// the item list), then the six slots. Bag's save block is ported, so the
// backpack round-trips. A null slot writes nothing, exactly like Java's
// put(key, null).
void Belongings::storeInBundle(spd::Bundle& bundle) const {
	backpack.storeInBundle(bundle);

	bundle.putBundlable(WEAPON, weapon_.get());
	bundle.putBundlable(ARMOR, armor_.get());
	bundle.putBundlable(ARTIFACT, artifact_.get());
	bundle.putBundlable(MISC, misc_.get());
	bundle.putBundlable(RING, ring_.get());
	bundle.putBundlable(SECOND_WEP, secondWep_.get());
}

void Belongings::restoreFromBundle(spd::Bundle& bundle) {
	// Java (:190-193): bundleRestoring is set for the whole restore and
	// cleared on the last line, so Item.restoreFromBundle can repopulate
	// Dungeon.quickslot from each item's saved quickslotpos.
	bundleRestoring = true;
	backpack.clear();
	backpack.restoreFromBundle(bundle);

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

	artifact_ = spd::Ref<items_ns::artifacts::Artifact>(
		static_cast<items_ns::artifacts::Artifact*>(bundle.get(ARTIFACT)));
	if (artifact() != nullptr) artifact()->activate(owner_);

	misc_ = spd::Ref<items_ns::KindofMisc>(
		static_cast<items_ns::KindofMisc*>(bundle.get(MISC)));
	if (misc() != nullptr) misc()->activate(owner_);

	ring_ = spd::Ref<items_ns::rings::Ring>(
		static_cast<items_ns::rings::Ring*>(bundle.get(RING)));
	if (ring() != nullptr) ring()->activate(owner_);

	secondWep_ = adoptWeapon(bundle.get(SECOND_WEP));
	if (secondWep() != nullptr) secondWep()->activate(owner_);

	// Java (:618-623) applies each saved quickslotpos inline, while
	// bundleRestoring. The port stashed the hint on the item instead (the
	// registry restores an item before any Ref owns it) and applies it here,
	// after adoption. The order follows Java's restore order: the backpack's
	// bag graph first, then the six equipped slots (weapon, armor, artifact,
	// misc, ring, second weapon). A well-formed save has at most one item per
	// slot, so only a corrupt save can observe the order.
	for (items_ns::bags::Bag::ItemIterator it = backpack.iterator();
	     it.hasNext();) {
		restoreQuickslotHint(it.next());
	}
	restoreQuickslotHint(weapon_);
	restoreQuickslotHint(armor_);
	restoreQuickslotHint(artifact_);
	restoreQuickslotHint(misc_);
	restoreQuickslotHint(ring_);
	restoreQuickslotHint(secondWep_);

	bundleRestoring = false;
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kBackpackRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Belongings$"
	"Backpack",
	Belongings::Backpack);

}  // namespace

}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
