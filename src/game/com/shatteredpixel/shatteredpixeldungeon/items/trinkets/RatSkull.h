// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// RatSkull (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/RatSkull.java (60 lines) on the ported Trinket base (Trinket.h).
//
// PORTED:
//   * the instance initializer's only state is the sprite image
//     (`image = ItemSpriteSheet.RAT_SKULL`), an unported asset id, so image_
//     keeps Item's default;
//   * upgradeEnergyCost() (:33-37) = 6 + 2*level;
//   * statsDesc() (:39-46) through the baked Messages tables;
//   * exoticChanceMultiplier() and its level overloads (:48-58).
//
// -fno-rtti: the Messages chain is RatSkull -> Trinket -> Item ->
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

class RatSkull : public Trinket {
public:
	RatSkull();
	~RatSkull() override = default;

	// Java (:39-46).
	spd::String statsDesc() override;

	// Java (:48-50).
	static float exoticChanceMultiplier();
	// Java (:52-58).
	static float exoticChanceMultiplier(int32_t level);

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
