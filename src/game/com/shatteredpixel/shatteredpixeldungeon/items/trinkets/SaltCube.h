// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// SaltCube (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/SaltCube.java (85 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:33-37) = 6 + 2*level;
//   * statsDesc() (:39-52);
//   * hungerGainMultiplier(int) (:58-64) and healthRegenMultiplier(int)
//     (:70-83, Java's switch with `case -1: default`), each with its no-arg
//     trinketLevel() form (:54-56, :66-68).
//
// -fno-rtti: the Messages chain is SaltCube -> Trinket -> Item ->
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

class SaltCube : public Trinket {
public:
	SaltCube();
	~SaltCube() override = default;

	// Java (:39-52).
	spd::String statsDesc() override;

	// Java (:54-56).
	static float hungerGainMultiplier();
	// Java (:58-64).
	static float hungerGainMultiplier(int32_t level);

	// Java (:66-68).
	static float healthRegenMultiplier();
	// Java (:70-83).
	static float healthRegenMultiplier(int32_t level);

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
