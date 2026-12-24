// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.items.potions.exotic.
// PotionOfSnapFreeze (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   exotic/PotionOfSnapFreeze.java (59 lines)
//
// PORTED:
//   * shatter(int cell) (:42-63): identify() when the cell is in the hero's
//     FOV, then for every non-solid cell of the 3x3 square
//     Freezing.affect(cell) and, if a char stands there,
//     Buff.prolong(ch, Roots.class, Roots.DURATION*2f).
//
// NOT PORTED -- skipped with a comment, never faked (see the .cpp):
//   * the icon (:39) -- an unported asset id;
//   * splash(cell) (:44) -- Potion::splash is itself a loud stub, skipped so
//     the real freezing below can run, exactly like the regular potion wave;
//   * the Sample sound call (:48) -- audio only.
//
// BUNDLE: PotionOfSnapFreeze adds no save keys (Item's format is the whole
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

class PotionOfSnapFreeze : public ExoticPotion {
public:
	PotionOfSnapFreeze();
	const char* javaClassName() const override;

	// Java (:42-63).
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
