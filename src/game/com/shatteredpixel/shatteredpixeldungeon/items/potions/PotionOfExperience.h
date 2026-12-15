// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfExperience (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   PotionOfExperience.java (57 lines)
//
// PORTED:
//   * the instance initializer's data (:32-38): bones = true and
//     talentFactor = 2f;
//   * apply()'s identify() (:42), the headless effect. The exp grant (:44) is
//     guarded: Hero::earnExp always levels the hero up here and its level-up
//     tail is a loud stub (see the .cpp);
//   * value() (:49-51) and energyVal() (:54-56), including the isKnown()
//     branch;
//   * the identity seams and the SPD_REGISTER_CLASS registration.
//
// NOT PORTED -- guarded, never faked (see the .cpp for every site):
//   * the icon (:33) -- an unported asset id -- and
//     hero.sprite.showStatusWithIcon() (:43), which is CharSprite;
//   * new Flare(...) (:45): the effects package is unported.
//
// BUNDLE: PotionOfExperience adds no save keys (Item's format is the whole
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

class PotionOfExperience : public Potion {
public:
	const char* javaClassName() const override;

	// Java (:32-38): the instance initializer.
	PotionOfExperience();
	~PotionOfExperience() override = default;

	// Java (:41-46). PARTIAL: identify() is real; the exp grant is guarded
	// (see the .cpp).
	void apply(actors::hero::Hero* hero) override;

	// Java (:49-51).
	int value() override;

	// Java (:54-56).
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
