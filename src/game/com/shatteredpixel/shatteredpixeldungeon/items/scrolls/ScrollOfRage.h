// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfRage (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfRage.java (66 lines):
//
//   * doRead() (:43-60): every mob on the level is beckoned to the reader, and
//     every non-ally in the hero's field of view is prolonged with an Amok
//     buff for 5 turns; then the scroll identifies itself;
//   * value() (:63-65): 40 * quantity once known, Scroll's price otherwise.
//
// NOT PORTED (no headless state):
//   * detach(curUser.belongings.backpack) -- Item::detach ends in the loud
//     detachAll() stub (the sibling scrolls document the same limitation), so
//     the scroll is not consumed.
//   * the Speck SCREAM particles, Sample audio and readAnimation() -- the
//     sprite/audio layer (readAnimation is Scroll's loud stub, called only
//     when a real sprite exists).
//   * GLog.w(Messages.get(this, "roar")) -- the message log.
//
// BUNDLE: ScrollOfRage adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfRage : public Scroll {
public:
	const char* javaClassName() const override;

	// Java (:43-60).
	void doRead() override;

	// Java (:63-65).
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
