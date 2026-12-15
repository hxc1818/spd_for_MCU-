// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// PinCushion (SPN v4.0.3), implementation. PinCushion.h owns the scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PinCushion.h"

#include <cstring>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/MissileWeapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";

// Java: private static final String ITEMS = "items"; (:76).
const char* const ITEMS = "items";

}  // namespace

// Java (:40-55). A similar missile merges into the existing entry and replaces
// it; otherwise the projectile is appended.
void PinCushion::stick(
	const spd::Ref<items::weapon::missiles::MissileWeapon>& projectile) {
	for (int i = 0; i < items.size(); ++i) {
		if (projectile->isSimilar(*items.get(i))) {
			projectile->merge(*items.get(i));
			items.set(i, projectile);
			// NOT PORTED: the TippedDart.lostDarts tail (:45-50) -- Dart and
			// TippedDart have no C++ class in this tree.
			return;
		}
	}
	items.add(projectile);
}

// Java (:57-63).
spd::Ref<items::Item> PinCushion::grabOne() {
	const spd::Ref<items::weapon::missiles::MissileWeapon> item =
		items.remove(0);
	if (items.isEmpty()) {
		detach();
	}
	return item;
}

// Java (:65-67): `new ArrayList<>(items)` -- a copy, so callers cannot mutate
// the buff's list.
spd::ArrayList<spd::Ref<items::weapon::missiles::MissileWeapon>>
PinCushion::getStuckItems() const {
	return items;
}

// Java (:69-74). Level::drop is a loud stub until Heap is ported; the sprite
// drop is rendering only and is skipped (WarpingTrap's updateFog precedent).
void PinCushion::detach() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"PinCushion::detach: target is null (Java NPE'd at target.pos, "
			"PinCushion.java:72)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"PinCushion::detach: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.drop, PinCushion.java:72)");
	}
	for (const spd::Ref<items::weapon::missiles::MissileWeapon>& item : items) {
		Dungeon::level->drop(item, target->pos);
	}
	Buff::detach();
}

// Java (:78-82): the collection first, then the base fields (Java's order).
void PinCushion::storeInBundle(spd::Bundle& bundle) const {
	std::vector<spd::Bundlable*> itemsOut;
	itemsOut.reserve(static_cast<size_t>(items.size()));
	for (const spd::Ref<items::weapon::missiles::MissileWeapon>& item : items) {
		itemsOut.push_back(item.get());
	}
	bundle.putCollection(ITEMS, itemsOut);
	Buff::storeInBundle(bundle);
}

// Java (:84-88). getCollection() hands over OWNED raw pointers; each is
// adopted into a Ref immediately (Bag::restoreFromBundle's pattern).
void PinCushion::restoreFromBundle(spd::Bundle& bundle) {
	items = spd::ArrayList<spd::Ref<items::weapon::missiles::MissileWeapon>>();
	for (spd::Bundlable* b : bundle.getCollection(ITEMS)) {
		if (b == nullptr) {
			continue;
		}
		items.add(spd::Ref<items::weapon::missiles::MissileWeapon>(
			static_cast<items::weapon::missiles::MissileWeapon*>(b)));
	}
	Buff::restoreFromBundle(bundle);
}

// Java (:90-93).
int32_t PinCushion::icon() {
	return ui::BuffIndicator::PINCUSHION;
}

// Java (:95-102).
spd::String PinCushion::desc() {
	spd::String desc = messages::Messages::get(messageClass(), "desc");
	for (const spd::Ref<items::weapon::missiles::MissileWeapon>& i : items) {
		desc = desc + "\n" + i->title();
	}
	return desc;
}

const char* PinCushion::javaClassName() const {
	return kName;
}

bool PinCushion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* PinCushion::messageClass() const {
	static const messages::MessageClass kChain{kName, Buff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion",
	PinCushion);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
