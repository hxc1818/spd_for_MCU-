// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfTerror (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfTerror.java (81 lines):
//
//   * doRead() (:43-75): every non-ally mob in the hero's field of view is
//     affected with a Terror buff of Terror.DURATION pointing at the reader;
//     the count of actually-terrorised mobs drives GLog's three messages;
//     then the scroll identifies itself;
//   * value() (:78-80): 40 * quantity once known, Scroll's price otherwise.
//
// NOT PORTED (no headless state):
//   * detach(curUser.belongings.backpack) -- Item::detach ends in the loud
//     detachAll() stub (the sibling scrolls document the same limitation), so
//     the scroll is not consumed.
//   * the Flare VFX, Sample audio and readAnimation() -- rendering and audio
//     (readAnimation is Scroll's loud stub, called only when a real sprite
//     exists).
//   * GLog.i(Messages.get(this, "none"/"one"/"many")) -- the message log; the
//     count and the affected mob are still computed in Java's order.
//
// BUNDLE: ScrollOfTerror adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfTerror : public Scroll {
public:
	const char* javaClassName() const override;

	// Java (:43-75).
	void doRead() override;

	// Java (:78-80).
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
