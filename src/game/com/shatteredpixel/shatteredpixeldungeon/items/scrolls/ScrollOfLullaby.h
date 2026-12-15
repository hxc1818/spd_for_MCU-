// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfLullaby (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfLullaby.java (67 lines):
//
//   * doRead() (:42-61): every mob in the hero's field of view (and the reader)
//     is affected with a Drowsy buff of Drowsy.DURATION, then the scroll
//     identifies itself;
//   * value() (:64-66): 40 * quantity once known, Scroll's price otherwise.
//
// NOT PORTED (no headless state):
//   * detach(curUser.belongings.backpack) -- Item::detach ends in the loud
//     detachAll() stub (the sibling scrolls document the same limitation), so
//     the scroll is not consumed.
//   * the Speck NOTE particles, Sample audio and readAnimation() -- rendering,
//     audio and the sprite layer (readAnimation is Scroll's loud stub, called
//     only when a real sprite exists).
//   * GLog.i(Messages.get(this, "sooth")) -- the message log.
//
// BUNDLE: ScrollOfLullaby adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfLullaby : public Scroll {
public:
	const char* javaClassName() const override;

	// Java (:42-61).
	void doRead() override;

	// Java (:64-66).
	int value() override;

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
