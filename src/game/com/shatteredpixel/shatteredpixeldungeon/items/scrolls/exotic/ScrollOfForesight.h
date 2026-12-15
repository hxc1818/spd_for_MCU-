// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfForesight (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfForesight.java (44 lines):
//
//   * doRead() (:37-47): the reader is affected with Foresight for
//     Foresight.DURATION, then the scroll identifies itself.
//   * the instance initializer (:32-34) only sets the icon, an unported
//     asset id.
//
// NOT PORTED (no headless state): detach(curUser.belongings.backpack) (no
// Backpack Bag), Sample (audio), readAnimation() (Scroll's loud stub, only
// with a real sprite).
//
// Foresight::attachTo() clears the hero's mapped flag and re-runs
// Hero::search(), which is itself a loud stub in this build; attaching to a
// real Dungeon.hero therefore refuses there. Attaching to a hero that is not
// Dungeon.hero is fully representable (the Java branch compares against
// Dungeon.hero).
//
// BUNDLE: ScrollOfForesight adds no save keys.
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

class ScrollOfForesight : public ExoticScroll {
public:
	const char* javaClassName() const override;

	ScrollOfForesight();
	~ScrollOfForesight() override = default;

	// Java (:37-47).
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
