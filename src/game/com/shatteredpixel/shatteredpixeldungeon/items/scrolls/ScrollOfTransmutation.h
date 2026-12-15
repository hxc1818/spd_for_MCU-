// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfTransmutation (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfTransmutation.java (404 lines):
//
//   * the instance initializer (:62-68): bones = true, talentFactor = 2f
//     (the icon is an unported asset id);
//   * usableOnItem() (:71-97): melee weapons (except a pickaxe in a mining
//     level), missile weapons (except untipped darts), regular/exotic potions
//     (no brews/elixirs), regular/exotic scrolls (except itself unless unided,
//     which the selector already consumed), non-unique artifacts, and rings,
//     wands, trinkets, seeds and runestones;
//   * changeItem() (:157-201) and the private change* helpers (:203-393) for
//     every family the converter can express: staff, weapons, scrolls,
//     potions, rings, artifacts, wands, seeds, stones, plus the artifact
//     fallback ring. Each helper keeps the Java state copying (level, known
//     flags, curse, enchantment, charges, ...);
//   * onItemSelected() (:100-155) -- see the guard below;
//   * value()/energyVal() (:395-403): 50/10 * quantity once known, Scroll's
//     price otherwise.
//
// THE ITEM-REFERENCE SEAM: Java's changeItem takes an Item and may return
// either a NEW item or the SAME object (changeStaff returns the staff). The
// port models Java's reference identity with spd::Ref<Item>, the item-identity
// type the whole item tree uses, so a caller always receives an owned
// reference and `result != item` is pointer identity, exactly like Java's
// `!=`.
//
// FAMILIES AND TABLES THAT ARE NOT PORTED -- guarded by name, never silently
// skipped:
//   * TippedDart (and Dart) -- no C++ port; isInstanceOf is false for them
//     today, so the branch is unreachable, but it refuses loudly if it ever
//     becomes true.
//   * Trinket -- same treatment (changeTrinket refuses).
//   * Pickaxe / MiningLevel / Brew / Elixir -- named only in usableOnItem();
//     isInstanceOf is false for them today, exactly like Java's instanceof on
//     an object that cannot exist here.
//   * MissileWeapon.UpgradedSetTracker -- changeWeapon refuses when an
//     upgradable missile weapon reaches that branch.
//   * Artifact::transferUpgrade -- not ported in Artifact.h; changeArtifact
//     refuses at that line (the identity state before it is copied).
//   * DriedRose -- no C++ port; its ghostWeapon()/ghostArmor() branch is
//     guarded by name like VaultTreasureRoom in ScrollOfTeleportation.
//
// onItemSelected() is LOUD after changeItem(): the inventory reshuffle
// (quickslot, equip/unequip, detach, Level::drop) belongs to
// EquipableItem::doUnequip/Item::detach/Level::drop, all still stubs. The tail
// that can run (Statistics::itemTypesDiscovered for an identified result) is
// ported; Catalog and the VFX/messages are not.
//
// BUNDLE: ScrollOfTransmutation adds no save keys (Item's format is the whole
// item).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/InventoryScroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfTransmutation : public InventoryScroll {
public:
	const char* javaClassName() const override;

	// Java (:62-68).
	ScrollOfTransmutation();
	~ScrollOfTransmutation() override = default;

	// Java (:71-97). Protected in Java, public here so callers and tests can
	// reach it (the same rule ScrollOfIdentify follows).
	bool usableOnItem(Item& item) override;

	// Java (:100-155).
	void onItemSelected(Item& item) override;

	// Java (:157-201). Returns null exactly when Java returns null.
	static spd::Ref<Item> changeItem(const spd::Ref<Item>& item);

	// Java (:395-398) / (:400-403).
	int value() override;
	int energyVal() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
