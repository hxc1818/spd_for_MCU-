// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// VialOfBlood (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/VialOfBlood.java (97 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:34-38) = 6 + 2*level;
//   * statsDesc() (:40-53), including Integer.toString as std::to_string (the
//     FlavourBuff precedent: Integer::toString is declared but not defined);
//   * delayBurstHealing() (:55-57), bloodVialLevel() (:59-61),
//     totalHealMultiplier(int) (:67-73) and maxHealPerTurn(int) (:79-95).
//     maxHealPerTurn reads Dungeon.hero.HT and keeps Java's `hero == null`
//     fallback of 20, plus Java's switch where `case 0: default` share a body.
//
// The ported WaterOfHealth consults delayBurstHealing(); that external caller
// is not touched here.
//
// -fno-rtti: the Messages chain is VialOfBlood -> Trinket -> Item ->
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

class VialOfBlood : public Trinket {
public:
	VialOfBlood();
	~VialOfBlood() override = default;

	// Java (:40-53).
	spd::String statsDesc() override;

	// Java (:55-57).
	static bool delayBurstHealing();

	// Java (:59-61).
	static int32_t bloodVialLevel();

	// Java (:63-65).
	static float totalHealMultiplier();
	// Java (:67-73).
	static float totalHealMultiplier(int32_t level);

	// Java (:75-77).
	static int32_t maxHealPerTurn();
	// Java (:79-95).
	static int32_t maxHealPerTurn(int32_t level);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:34-38).
	int32_t upgradeEnergyCost() override;
};

}  // namespace trinkets
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
