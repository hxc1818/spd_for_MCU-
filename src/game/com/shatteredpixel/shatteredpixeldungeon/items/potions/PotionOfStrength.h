// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfStrength (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   PotionOfStrength.java (64 lines)
//
// PORTED:
//   * the instance initializer's data (:34-40): unique = true and
//     talentFactor = 2f;
//   * apply()'s headless effects (:43-53): identify() and hero.STR++;
//   * value() (:56-58) and energyVal() (:61-63), including the isKnown()
//     branch;
//   * the identity seams and the SPD_REGISTER_CLASS registration.
//
// NOT PORTED -- guarded, never faked (see the .cpp for every site):
//   * the icon (:35) -- an unported asset id;
//   * hero.sprite.showStatusWithIcon() (:47) -- CharSprite is unported;
//   * GLog.p(...) (:49) -- GLog is unported (message only);
//   * Badges.validateStrengthAttained()/validateDuelistUnlock() (:51-52) --
//     Badges is unported.
//
// BUNDLE: PotionOfStrength adds no save keys (Item's format is the whole
// item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

class PotionOfStrength : public Potion {
public:
	const char* javaClassName() const override;

	// Java (:34-40): the instance initializer.
	PotionOfStrength();
	~PotionOfStrength() override = default;

	// Java (:43-53). PARTIAL: identify() and the STR increase are real, the
	// VFX/message/badge hooks are guarded (see the .cpp).
	void apply(actors::hero::Hero* hero) override;

	// Java (:56-58).
	int value() override;

	// Java (:61-63).
	int energyVal() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
