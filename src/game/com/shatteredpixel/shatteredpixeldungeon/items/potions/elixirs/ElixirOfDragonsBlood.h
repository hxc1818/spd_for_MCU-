// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfDragonsBlood (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   elixirs/ElixirOfDragonsBlood.java (59 lines)
//
// PORTED:
//   * apply() (:39-44): the FireImbue buff with Java's set(FireImbue.DURATION).
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the image initializer (:36) -- an unported asset id;
//   * the Sample sound and the FlameParticle burst (:42-43) -- audio/particles;
//   * the nested Recipe (:46-58) -- items.Recipe is unported (alchemy UI).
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

class ElixirOfDragonsBlood : public Elixir {
public:
	ElixirOfDragonsBlood();
	~ElixirOfDragonsBlood() override = default;

	// Java (:39-44).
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
