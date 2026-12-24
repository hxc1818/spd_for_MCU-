// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// elixirs.ElixirOfToxicEssence (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   elixirs/ElixirOfToxicEssence.java (57 lines)
//
// PORTED:
//   * apply() (:37-41): the ToxicImbue buff with Java's set(ToxicImbue.DURATION).
//
// REFUSALS AND REPRESENTABLE REDUCTIONS:
//   * the image initializer (:34) -- an unported asset id;
//   * the PoisonParticle burst (:40) -- particles;
//   * the nested Recipe (:43-55) -- items.Recipe is unported (alchemy UI).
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

class ElixirOfToxicEssence : public Elixir {
public:
	ElixirOfToxicEssence();
	~ElixirOfToxicEssence() override = default;

	// Java (:37-41).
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
