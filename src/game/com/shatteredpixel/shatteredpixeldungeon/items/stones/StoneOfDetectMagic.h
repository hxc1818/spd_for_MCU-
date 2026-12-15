// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.stones.
// StoneOfDetectMagic (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/stones/
//   StoneOfDetectMagic.java (95 lines)
//
// WHAT THIS IS: the InventoryStone that reveals an item's curse/enchantment
// state.
//
// PORTED:
//   * the instance initializer (:39-42): preferredBag = Belongings.Backpack;
//   * usableOnItem() (:44-48): (EquipableItem or Wand) and (unidentified or
//     unknown curse) -- every class it asks about is ported, so the predicate
//     is real;
//   * onItemSelected's head (:51-53): item.cursedKnown = true, then
//     useAnimation(). useAnimation() is InventoryStone's loud stub (HeroSprite
//     and Sample), so it aborts there; the magic-detection tail after it
//     (:56-91) is ported verbatim but unreachable in this build.
//
// NOT PORTED: the instance initializer's image (:41), GLog's four message
// lines (:78-85) -- the message log -- the backpack detach (Bag limitation),
// Catalog (:89), and the sprite/particle tail.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/stones/InventoryStone.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace stones {

class StoneOfDetectMagic : public InventoryStone {
public:
	// Java (:39-42): the instance initializer.
	StoneOfDetectMagic();
	~StoneOfDetectMagic() override = default;

	// Java (:44-48). Real: the predicate only asks ported classes.
	bool usableOnItem(Item& item) const override;

	// Java (:51-93). Aborts in useAnimation() (see the header note).
	void onItemSelected(Item& item) override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace stones
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
