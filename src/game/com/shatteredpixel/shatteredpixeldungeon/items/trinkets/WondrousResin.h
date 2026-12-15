// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// WondrousResin (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/WondrousResin.java (82 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:33-37) = 10 + 5*level (the larger-cost trinket);
//   * statsDesc() (:39-50);
//   * positiveCurseEffectChance() (:55-60, honouring the public
//     forcePositive flag), positiveCurseEffectChance(int) (:62-68),
//     extraCurseEffectChance() (:70-72) and extraCurseEffectChance(int)
//     (:74-80).
//
// -fno-rtti: the Messages chain is WondrousResin -> Trinket -> Item ->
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

class WondrousResin : public Trinket {
public:
	WondrousResin();
	~WondrousResin() override = default;

	// Java (:52-53): public static boolean forcePositive = false; -- used
	// when bonus curse effects are being created.
	static bool forcePositive;

	// Java (:39-50).
	spd::String statsDesc() override;

	// Java (:55-60).
	static float positiveCurseEffectChance();
	// Java (:62-68).
	static float positiveCurseEffectChance(int32_t level);

	// Java (:70-72).
	static float extraCurseEffectChance();
	// Java (:74-80).
	static float extraCurseEffectChance(int32_t level);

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
