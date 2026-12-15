// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// ParchmentScrap (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/ParchmentScrap.java (85 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:33-37) = 10 + 5*level (the larger-cost trinket);
//   * statsDesc() (:39-46);
//   * enchantChanceMultiplier(int) (:52-65) and curseChanceMultiplier(int)
//     (:71-84), Java's switch including `default` for every level outside
//     0..3, plus the no-arg trinketLevel() forms (:48-50, :67-69).
//
// -fno-rtti: the Messages chain is ParchmentScrap -> Trinket -> Item ->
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

class ParchmentScrap : public Trinket {
public:
	ParchmentScrap();
	~ParchmentScrap() override = default;

	// Java (:39-46).
	spd::String statsDesc() override;

	// Java (:48-50).
	static float enchantChanceMultiplier();
	// Java (:52-65).
	static float enchantChanceMultiplier(int32_t level);

	// Java (:67-69).
	static float curseChanceMultiplier();
	// Java (:71-84).
	static float curseChanceMultiplier(int32_t level);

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
