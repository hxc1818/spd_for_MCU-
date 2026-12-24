// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfEarthenArmor (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfEarthenArmor.java (38 lines)
//
// PORTED:
//   * apply(Hero) (:35-39): identify(), then
//     Barkskin.conditionallyAppend(hero, 2 + hero.lvl/3, 50).
//
// NOT PORTED -- skipped with a comment, never faked (see the .cpp):
//   * the icon (:31) -- an unported asset id.
//
// BUNDLE: PotionOfEarthenArmor adds no save keys (Item's format is the whole
// item).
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

class PotionOfEarthenArmor : public ExoticPotion {
public:
	PotionOfEarthenArmor();
	const char* javaClassName() const override;

	// Java (:35-39).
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
