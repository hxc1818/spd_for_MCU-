// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfShroudingFog (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfShroudingFog.java (55 lines)
//
// PORTED:
//   * shatter(int cell) (:40-60): identify() when the cell is in the hero's
//     FOV, then seed SmokeScreen of 180 volume into every non-solid neighbour
//     and the accumulated centre volume into the cell itself.
//
// NOT PORTED -- skipped with a comment, never faked (see the .cpp):
//   * the icon (:36) -- an unported asset id;
//   * splash(cell) (:42) -- Potion::splash is itself a loud stub, skipped so
//     the real smoke seeding below can run, exactly like the regular potion
//     wave;
//   * the Sample sound calls (:48-49) -- audio only.
//
// BUNDLE: PotionOfShroudingFog adds no save keys (Item's format is the whole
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

class PotionOfShroudingFog : public ExoticPotion {
public:
	PotionOfShroudingFog();
	const char* javaClassName() const override;

	// Java (:40-60).
	void shatter(int32_t cell) override;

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
