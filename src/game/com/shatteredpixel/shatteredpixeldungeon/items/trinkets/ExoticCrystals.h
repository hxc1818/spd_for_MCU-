// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// ExoticCrystals (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/ExoticCrystals.java (76 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:33-37) = 6 + 2*level;
//   * statsDesc() (:39-50);
//   * consumableExoticChance(int) (:56-62) and extraConsumableChance(int)
//     (:68-74), each with its no-arg trinketLevel() form (:52-54, :64-66).
//
// Note: Generator.cpp reads a class name for this trinket's chance; the
// spawn-pool wiring is an external caller and is not touched here.
//
// -fno-rtti: the Messages chain is ExoticCrystals -> Trinket -> Item ->
// java.lang.Object.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/Trinket.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace trinkets {

class ExoticCrystals : public Trinket {
public:
	ExoticCrystals();
	~ExoticCrystals() override = default;

	// Java (:39-50).
	spd::String statsDesc() override;

	// Java (:52-54).
	static float consumableExoticChance();
	// Java (:56-62).
	static float consumableExoticChance(int32_t level);

	// Java (:64-66).
	static float extraConsumableChance();
	// Java (:68-74).
	static float extraConsumableChance(int32_t level);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:33-37).
	int32_t upgradeEnergyCost() override;
};

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
