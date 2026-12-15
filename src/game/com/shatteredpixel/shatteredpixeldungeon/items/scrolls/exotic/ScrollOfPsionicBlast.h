// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfPsionicBlast (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfPsionicBlast.java (80 lines):
//
//   * doRead() (:47-88): collect every mob in the hero's field of view first
//     (Java's comment: damaging/blinding can change vision), damage each by
//     round(HT/2 + HP/2), blind the survivors; then damage the reader by
//     max(0, round(HT * 0.5 * 0.9^targets)), and if the reader survives,
//     blind + weaken them, observe the level and animate; if not, Java
//     validates a badge, fails the run and logs. The scroll identifies itself
//     at the end of both branches.
//   * the instance initializer (:42-44) only sets the icon.
//
// THE DEATH BRANCH IS A LOUD REFUSAL: Badges.validateDeathFromFriendlyMagic,
// Dungeon.fail and GLog are unported. It is reached only when the reader dies.
//
// NOT PORTED (no headless state): detach(curUser.belongings.backpack) (no
// Backpack Bag), GameScene.flash (rendering), Sample (audio), GLog (message
// log), readAnimation() (Scroll's loud stub, only with a real sprite).
//
// BUNDLE: ScrollOfPsionicBlast adds no save keys.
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

class ScrollOfPsionicBlast : public ExoticScroll {
public:
	const char* javaClassName() const override;

	ScrollOfPsionicBlast();
	~ScrollOfPsionicBlast() override = default;

	// Java (:47-88).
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
