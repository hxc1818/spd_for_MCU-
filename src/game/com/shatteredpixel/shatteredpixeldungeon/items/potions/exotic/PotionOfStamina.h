// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.PotionOfStamina
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfStamina.java (41 lines)
//
// PORTED:
//   * apply(Hero) (:37-42): identify(), then Buff.prolong(hero, Stamina.class,
//     Stamina.DURATION).
//
// NOT PORTED -- skipped with a comment, never faked (see the .cpp):
//   * the icon (:32) -- an unported asset id;
//   * SpellSprite.show(hero, SpellSprite.HASTE, ...) (:40) -- VFX only.
//
// BUNDLE: PotionOfStamina adds no save keys (Item's format is the whole item).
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

class PotionOfStamina : public ExoticPotion {
public:
	PotionOfStamina();
	const char* javaClassName() const override;

	// Java (:37-42).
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
