// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// ThirteenLeafClover (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/ThirteenLeafClover.java (71 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:34-38) = 6 + 2*level;
//   * statsDesc() (:40-47), with Java's Math.round(float) -> int;
//   * alterHeroDamageChance(int) (:53-59) and its no-arg form (:49-51);
//   * alterDamageRoll(int, int) (:63-69): MAX_CHANCE to take the maximum,
//     otherwise the minimum, consuming one Random.Float().
//
// -fno-rtti: the Messages chain is ThirteenLeafClover -> Trinket -> Item ->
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

class ThirteenLeafClover : public Trinket {
public:
	ThirteenLeafClover();
	~ThirteenLeafClover() override = default;

	// Java (:40-47).
	spd::String statsDesc() override;

	// Java (:49-51).
	static float alterHeroDamageChance();
	// Java (:53-59).
	static float alterHeroDamageChance(int32_t level);

	// Java (:63-69).
	static int32_t alterDamageRoll(int32_t min, int32_t max);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:34-38).
	int32_t upgradeEnergyCost() override;

private:
	// Java (:61): private static float MAX_CHANCE = 0.6f;
	static float MAX_CHANCE;
};

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
