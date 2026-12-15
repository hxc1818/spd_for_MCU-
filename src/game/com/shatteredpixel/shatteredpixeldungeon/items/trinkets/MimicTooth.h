// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// MimicTooth (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/MimicTooth.java (80 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:33-37) = 6 + 2*level;
//   * statsDesc() (:39-50);
//   * mimicChanceMultiplier(int) (:56-62), stealthyMimics() (:64-66) and
//     ebonyMimicChance(int) (:72-78), plus the no-arg trinketLevel() forms
//     (:52-54, :68-70).
//
// The ported Mimic/CrystalMimic/GoldenMimic code consults stealthyMimics();
// those are external callers and are not touched here.
//
// -fno-rtti: the Messages chain is MimicTooth -> Trinket -> Item ->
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

class MimicTooth : public Trinket {
public:
	MimicTooth();
	~MimicTooth() override = default;

	// Java (:39-50).
	spd::String statsDesc() override;

	// Java (:52-54).
	static float mimicChanceMultiplier();
	// Java (:56-62).
	static float mimicChanceMultiplier(int32_t level);

	// Java (:64-66).
	static bool stealthyMimics();

	// Java (:68-70).
	static float ebonyMimicChance();
	// Java (:72-78).
	static float ebonyMimicChance(int32_t level);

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
