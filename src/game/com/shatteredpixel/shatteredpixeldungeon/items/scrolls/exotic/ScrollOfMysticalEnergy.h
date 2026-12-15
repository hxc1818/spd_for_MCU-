// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.scrolls.
// exotic.ScrollOfMysticalEnergy (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/
//   exotic/ScrollOfMysticalEnergy.java (50 lines):
//
//   * doRead() (:39-53): the reader gets an ArtifactRecharge buff set to 30
//     turns (ignoreHornOfPlenty = false), the scroll identifies itself, and
//     ScrollOfRecharging.charge(curUser) runs the recharge particle hook.
//   * the instance initializer (:34-36) only sets the icon, an unported
//     asset id.
//
// NOT PORTED (no headless state): detach(curUser.belongings.backpack) (no
// Backpack Bag), Sample (audio), SpellSprite.show() (VFX), readAnimation()
// (Scroll's loud stub, only with a real sprite).
//
// ArtifactRecharge::act() itself refuses when an ArtifactBuff is attached
// (Artifact.h documents that); with none attached the countdown is complete.
//
// BUNDLE: ScrollOfMysticalEnergy adds no save keys.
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

class ScrollOfMysticalEnergy : public ExoticScroll {
public:
	const char* javaClassName() const override;

	ScrollOfMysticalEnergy();
	~ScrollOfMysticalEnergy() override = default;

	// Java (:39-53).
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
