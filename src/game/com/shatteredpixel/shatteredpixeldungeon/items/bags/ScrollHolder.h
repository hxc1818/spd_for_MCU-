// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/bags/
//   ScrollHolder.java (69 lines)
//
// PORTED: the Bag subclass identity, canHold() for Scroll, capacity() = 19 and
// value() = 40. The save format and the AC_OPEN behaviour are Bag's.
//
// NOT PORTED:
//  * canHold() also accepts Spell, ArcaneResin and Stylus in Java (:41-42).
//    None of those families is ported in this tree (items/spells,
//    items/ArcaneResin and items/Stylus do not exist), so only the Scroll
//    branch exists. When they land, add their isInstanceOf checks to
//    ScrollHolder::canHold (the Java expression is an OR over all four).
//  * onDetach() (:53-62) walks the bag, and for every BeaconOfReturning with
//    returnDepth != -1 removes the Notes.Landmark.BEACON_LOCATION landmark and
//    resets returnDepth. Neither BeaconOfReturning (items.spells) nor Notes
//    (journal) is ported in this tree, so there is no override: Bag::onDetach
//    already runs (owner = null, quickslot cleanup). Port the loop when both
//    classes land; do not invent their symbols.
//
// ASSETS: `image = ItemSpriteSheet.HOLDER` is an unported asset id; image_
// keeps its base default (the Dagger policy).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace bags {

class ScrollHolder : public Bag {
public:
	ScrollHolder();
	~ScrollHolder() override = default;

	// Java (:49-51).
	int32_t capacity() override;

	// Java (:39-47).
	bool canHold(Item* item) override;

	// Java (:64-67).
	int value() override;

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace bags
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
