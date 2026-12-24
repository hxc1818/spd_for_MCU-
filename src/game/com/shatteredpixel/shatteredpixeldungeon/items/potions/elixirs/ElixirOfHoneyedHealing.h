// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfHoneyedHealing (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   elixirs/ElixirOfHoneyedHealing.java (94 lines)
//
// PORTED:
//   * apply() (:44-50): PotionOfHealing.cure + heal, half a HUNGRY of Hunger
//     satisfaction and Talent.onFoodEaten with the same food value;
//   * shatter() (:52-68): the FOV guard, curing/healing the char on the cell,
//     and pacifying an enemy Bee -- alignment ALLY plus setPotInfo(-1, null);
//   * value() (:70-74) -- 40 per quantity -- and energyVal() (:76-79) -- 8 per
//     quantity -- lower than Elixir's because it is cheaper to craft.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the image initializer (:41) -- an unported asset id;
//   * the leading splash(cell) (:54) -- Potion::splash is itself a loud stub
//     (ItemSprite colour picking, Fire, Char, Buff and Splash are unported),
//     so calling it would abort before the real healing below;
//   * the Sample shatter sound (:56) -- audio only;
//   * the nested Recipe (:81-93) -- items.Recipe is unported (alchemy UI).
//
// BUNDLE: adds no save keys (Item's format is the whole item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/Elixir.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace elixirs {

class ElixirOfHoneyedHealing : public Elixir {
public:
	ElixirOfHoneyedHealing();
	~ElixirOfHoneyedHealing() override = default;

	// Java (:44-50).
	void apply(actors::hero::Hero* hero) override;

	// Java (:52-68). PARTIAL: splash and the sound are guarded (see the
	// header note); the healing and the Bee pacification are real.
	void shatter(int32_t cell) override;

	// Java (:70-74).
	int value() override;

	// Java (:76-79).
	int energyVal() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace elixirs
}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
