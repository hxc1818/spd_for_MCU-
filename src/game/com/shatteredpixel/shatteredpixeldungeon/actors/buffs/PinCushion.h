// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// PinCushion (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/
//   buffs/PinCushion.java (104 lines): a plain Buff that stores the missile
//   weapons stuck in its target. stick() merges a similar missile into the
//   matching list entry, grabOne() removes one and detaches when the list
//   empties, detach() drops the rest on the level, and the save round-trip
//   writes the list as a collection under "items".
//
// REPRESENTATION
//   * Java ArrayList<MissileWeapon> -> spd::ArrayList<Ref<MissileWeapon>>:
//     Items are Ref-owned (Item.h), so the list owns the same references Java's
//     GC kept alive.
//   * The TippedDart.lostDarts tail of stick() is NOT PORTED (Dart and
//     TippedDart have no C++ class here); no ported code can set lostDarts, so
//     the branch has no state to trigger it. The rest of the merge is Java's.
//   * detach()'s `Dungeon.level.drop(item, target.pos).sprite.drop()` keeps the
//     Level::drop call (a loud stub until Heap is ported) and skips the sprite
//     drop (rendering only, the WarpingTrap precedent).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
class Item;
namespace weapon {
namespace missiles {
class MissileWeapon;
}  // namespace missiles
}  // namespace weapon
}  // namespace items

namespace actors {
namespace buffs {

class PinCushion : public Buff {
public:
	// Java: public void stick(MissileWeapon projectile) (:40-55).
	void stick(
		const spd::Ref<items::weapon::missiles::MissileWeapon>& projectile);

	// Java: public Item grabOne() (:57-63).
	spd::Ref<items::Item> grabOne();

	// Java: public ArrayList<MissileWeapon> getStuckItems() (:65-67) -- a copy.
	spd::ArrayList<spd::Ref<items::weapon::missiles::MissileWeapon>>
	getStuckItems() const;

	// Java (:69-74): drop every stuck item, then detach.
	void detach() override;

	// Java (:78-88): "items" is a collection of MissileWeapons.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	int32_t icon() override;

	// Java (:95-102): the base description plus one title per stuck item.
	spd::String desc() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java: private ArrayList<MissileWeapon> items = new ArrayList<>(); (:38).
	spd::ArrayList<spd::Ref<items::weapon::missiles::MissileWeapon>> items;
};

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
