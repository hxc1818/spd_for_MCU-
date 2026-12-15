// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfAntiMagic (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfAntiMagic.java (41 lines):
//
//   * doRead() (:36-45): the reader is affected with MagicImmune for
//     MagicImmune.DURATION, then the scroll identifies itself.
//   * the instance initializer (:31-33) only sets the icon, an unported
//     asset id, so nothing survives headless.
//
// NOT PORTED (each has no headless state):
//   * detach(curUser.belongings.backpack) -- Belongings has no Backpack Bag
//     in the port (the sibling scrolls document the same limitation), so the
//     scroll is not consumed.
//   * Flare -- VFX; Sample -- audio; readAnimation() -- Scroll's loud stub,
//     called only when a real sprite exists (the sibling convention).
//
// BUNDLE: ScrollOfAntiMagic adds no save keys (Item's format is the whole
// item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace scrolls {
namespace exotic {

class ScrollOfAntiMagic : public ExoticScroll {
public:
	const char* javaClassName() const override;

	// Java's implicit constructor; the icon initializer has no headless part.
	ScrollOfAntiMagic();
	~ScrollOfAntiMagic() override = default;

	// Java (:36-45).
	void doRead() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace exotic
}  // namespace scrolls
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
