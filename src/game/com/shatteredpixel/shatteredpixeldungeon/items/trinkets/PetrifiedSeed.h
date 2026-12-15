// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// PetrifiedSeed (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/PetrifiedSeed.java (85 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:33-37) = 6 + 2*level;
//   * statsDesc() (:39-50);
//   * grassLootMultiplier(int) (:56-62, including the `level <= 0` guard that
//     also covers Java's no-trinket -1) and stoneInsteadOfSeedChance(int)
//     (:71-84, Java's switch with default for levels outside 0..3), plus the
//     no-arg trinketLevel() forms (:52-54, :64-66).
//
// -fno-rtti: the Messages chain is PetrifiedSeed -> Trinket -> Item ->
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

class PetrifiedSeed : public Trinket {
public:
	PetrifiedSeed();
	~PetrifiedSeed() override = default;

	// Java (:39-50).
	spd::String statsDesc() override;

	// Java (:52-54).
	static float grassLootMultiplier();
	// Java (:56-62).
	static float grassLootMultiplier(int32_t level);

	// Java (:64-66).
	static float stoneInsteadOfSeedChance();
	// Java (:71-84).
	static float stoneInsteadOfSeedChance(int32_t level);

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
