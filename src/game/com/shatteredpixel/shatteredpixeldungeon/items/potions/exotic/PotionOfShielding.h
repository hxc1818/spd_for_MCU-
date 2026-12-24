// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfShielding (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfShielding.java (48 lines)
//
// PORTED:
//   * apply(Hero) (:41-51): identify(), then either
//     PotionOfHealing.pharmacophobiaProc(hero) under the NO_HEALING challenge,
//     or Buff.affect(hero, Barrier.class).setShield((int)(0.6f*hero.HT + 10)).
//
// NOT PORTED -- skipped with a comment, never faked (see the .cpp):
//   * the icon (:38) -- an unported asset id;
//   * hero.sprite.showStatusWithIcon(...) (:49) -- VFX only.
//
// The class stays default-constructible and registered under its exact Java
// binary name, so the ScrollOfTransmutation PotionOfHealing <-> PotionOfShielding
// round trip keeps working (test_wave29_scrolls.cpp pins it).
//
// BUNDLE: PotionOfShielding adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

class PotionOfShielding : public ExoticPotion {
public:
	PotionOfShielding();
	const char* javaClassName() const override;

	// Java (:41-51).
	void apply(actors::hero::Hero* hero) override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
