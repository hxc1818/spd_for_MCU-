// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// ScrollOfRecharging (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   ScrollOfRecharging.java (70 lines):
//
//   * doRead() (:43-57): the reader is affected with a Recharging buff of
//     Recharging.DURATION, charge() runs, then the scroll identifies itself;
//   * charge(Char) (:59-64): the energy-particle burst -- pure sprite work, so
//     the sprite check is kept and the particle statements are skipped;
//   * value() (:67-69): 30 * quantity once known, Scroll's price otherwise.
//
// NOT PORTED (no headless state):
//   * detach(curUser.belongings.backpack) -- Item::detach ends in the loud
//     detachAll() stub (the sibling scrolls document the same limitation), so
//     the scroll is not consumed.
//   * Sample audio, SpellSprite.show() and readAnimation() -- audio and the
//     sprite layer (readAnimation is Scroll's loud stub, called only when a
//     real sprite exists).
//   * GLog.i(Messages.get(this, "surge")) -- the message log.
//
// BUNDLE: ScrollOfRecharging adds no save keys (Item's format is the whole
// item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {

class ScrollOfRecharging : public Scroll {
public:
	const char* javaClassName() const override;

	// Java (:43-57).
	void doRead() override;

	// Java (:59-64). The sprite-particle burst only.
	static void charge(actors::Char& user);

	// Java (:67-69).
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
