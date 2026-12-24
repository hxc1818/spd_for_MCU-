// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfMagicalSight (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfMagicalSight.java (43 lines)
//
// PORTED:
//   * apply(Hero) (:38-44): identify(), then Buff.prolong(hero,
//     MagicalSight.class, MagicalSight.DURATION) and Dungeon.observe().
//
// NOT PORTED -- skipped with a comment, never faked (see the .cpp):
//   * the icon (:33) -- an unported asset id;
//   * SpellSprite.show(hero, SpellSprite.VISION) (:41) -- VFX only.
//
// Dungeon.observe() is a loud stub in this build; a caller that must run it
// installs Dungeon::setObserveHookForTest (Dungeon.h), exactly like the
// regular potion wave.
//
// BUNDLE: PotionOfMagicalSight adds no save keys (Item's format is the whole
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

class PotionOfMagicalSight : public ExoticPotion {
public:
	PotionOfMagicalSight();
	const char* javaClassName() const override;

	// Java (:38-44).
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
