// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfArcaneArmor (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   elixirs/ElixirOfArcaneArmor.java (64 lines)
//
// PORTED:
//   * apply() (:41-44): the ArcaneArmor buff with Java's
//     set(5 + hero.lvl/2, 80) -- the integer division is Java's.
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the image initializer (:38) -- an unported asset id;
//   * the nested Recipe (:46-63) -- items.Recipe is unported (alchemy UI).
//
// BUNDLE: adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/elixirs/Elixir.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {
namespace elixirs {

class ElixirOfArcaneArmor : public Elixir {
public:
	ElixirOfArcaneArmor();
	~ElixirOfArcaneArmor() override = default;

	// Java (:41-44).
	void apply(actors::hero::Hero* hero) override;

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
