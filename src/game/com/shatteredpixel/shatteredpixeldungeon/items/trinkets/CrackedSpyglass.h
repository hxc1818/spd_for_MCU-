// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// CrackedSpyglass (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/CrackedSpyglass.java (60 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:33-37) = 6 + 2*level;
//   * statsDesc() (:39-51), including the upgraded branch at buffedLvl() >= 2;
//   * extraLootChance() (:53-55) and extraLootChance(int) (:57-63), with the
//     no-arg form reading trinketLevel().
//
// -fno-rtti: the Messages chain is CrackedSpyglass -> Trinket -> Item ->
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

class CrackedSpyglass : public Trinket {
public:
	CrackedSpyglass();
	~CrackedSpyglass() override = default;

	// Java (:39-51).
	spd::String statsDesc() override;

	// Java (:53-55).
	static float extraLootChance();
	// Java (:57-63).
	static float extraLootChance(int32_t level);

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
