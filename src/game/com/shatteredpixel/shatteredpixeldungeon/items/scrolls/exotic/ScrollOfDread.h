// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfDread (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfDread.java (56 lines):
//
//   * doRead() (:42-61): every non-allied mob in the hero's field of view is
//     afflicted with Dread (object = the reader's id), or with Terror for
//     Terror.DURATION when the mob is immune to Dread. Then the scroll
//     identifies itself.
//   * the instance initializer (:37-39) only sets the icon, an unported
//     asset id.
//
// -fno-rtti SEAM: `mob.isImmune(Dread.class)` is the port's class token,
// Char::isImmune(Char::DamageSource(kDreadName)) (the same form the gas traps
// use), because Java's isImmune(Class) is an exact class-membership test.
//
// NOT PORTED (no headless state): detach(curUser.belongings.backpack) (no
// Backpack Bag), Flare (VFX), Sample (audio), readAnimation() (Scroll's loud
// stub, only with a real sprite).
//
// BUNDLE: ScrollOfDread adds no save keys.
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

class ScrollOfDread : public ExoticScroll {
public:
	const char* javaClassName() const override;

	ScrollOfDread();
	~ScrollOfDread() override = default;

	// Java (:42-61).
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
