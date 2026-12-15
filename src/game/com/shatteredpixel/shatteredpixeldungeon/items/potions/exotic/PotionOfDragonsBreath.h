// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfDragonsBreath (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfDragonsBreath.java (200 lines)
//
// PORTED:
//   * drink(Hero) (:63-73) up to the cell selector: identify() when unknown,
//     detach(backpack), identifiedByUse;
//   * breathe(Hero, int cell) (:110-190), the selector callback's cone effect:
//     the Ballistica/ConeAOE scan, door opening, Fire seeding (5 per cell,
//     plus flammable side-neighbours of short-range cells), Burning reignite
//     and Cripple prolong(5f) on every char in the cone, then spendAndNext and
//     Talent.onPotionUsed (Catalog is unported and skipped).
//
// NOT PORTED -- refused or skipped, never faked (see the .cpp):
//   * the icon (:57) -- an unported asset id;
//   * GameScene.selectCell(targeter) (:72) -- CellSelector and GameScene's
//     selector are unported, so drink() refuses there. breathe() is the
//     callback body, exposed so the ported behaviour stays reachable;
//   * the null-cell confirmation window (:80-115) -- WndOptions is unported;
//   * MagicMissile VFX, Sample, sprite.operate/zap, Catalog (:99-110, :126-131,
//     :184-189) -- audio/VFX/UI/statistics only.
//
// BUNDLE: PotionOfDragonsBreath adds no save keys (Item's format is the whole
// item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace exotic {

class PotionOfDragonsBreath : public ExoticPotion {
public:
	const char* javaClassName() const override;

	// Java (:110-190): the cell selector's onSelect body, minus the VFX/UI
	// tails. Exposed because GameScene.selectCell() cannot run headless.
	void breathe(actors::hero::Hero& hero, int32_t cell);

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:63-73). Refuses at the unported selector.
	//
	// SHADOW, not override: Potion::drink is non-virtual in the frozen base
	// (the same C++/Java difference ExoticPotion documents for isKnown()).
	// Calls written on PotionOfDragonsBreath dispatch here; a call through
	// Potion* binds Potion::drink.
	void drink(actors::hero::Hero* hero);

	// Java: protected static boolean identifiedByUse = false; (:60).
	static bool identifiedByUse;
};

}  // namespace exotic
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
