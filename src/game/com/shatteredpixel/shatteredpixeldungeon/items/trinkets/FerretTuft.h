// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.trinkets.
// FerretTuft (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   trinkets/FerretTuft.java (61 lines) on Trinket.h.
//
// PORTED:
//   * the sprite-image initializer is an unported asset id (image_ stays at
//     Item's default);
//   * upgradeEnergyCost() (:34-38) = 6 + 2*level;
//   * statsDesc() (:40-47);
//   * evasionMultiplier(int) (:53-59) and the no-arg trinketLevel() form
//     (:49-51).
//
// The multiplier is already consulted by the ported Char::evade roll, which
// is an external caller and is not touched here.
//
// -fno-rtti: the Messages chain is FerretTuft -> Trinket -> Item ->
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

class FerretTuft : public Trinket {
public:
	FerretTuft();
	~FerretTuft() override = default;

	// Java (:40-47).
	spd::String statsDesc() override;

	// Java (:49-51).
	static float evasionMultiplier();
	// Java (:53-59).
	static float evasionMultiplier(int32_t level);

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
