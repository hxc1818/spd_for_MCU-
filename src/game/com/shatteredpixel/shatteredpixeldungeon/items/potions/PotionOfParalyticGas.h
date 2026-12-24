// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfParalyticGas (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   PotionOfParalyticGas.java (56 lines)
//
// PORTED:
//   * shatter()'s headless effect (:49): a 1000-volume ParalyticGas blob
//     seeded at the cell (and scheduled, Java's GameScene.add);
//   * value() (:53-55) including the isKnown() branch;
//   * the identity seams and the SPD_REGISTER_CLASS registration.
//
// NOT PORTED -- guarded, never faked (see the .cpp for every site):
//   * the icon (:35) -- an unported asset id -- and the heroFOV branch
//     (:42-47): Sample is unported; identify() inside it IS ported;
//   * the leading splash( cell ) (:41): Potion::splash is itself a loud stub,
//     so calling it would abort before the blob seeding.
//
// BUNDLE: PotionOfParalyticGas adds no save keys (Item's format is the whole
// item).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace potions {

class PotionOfParalyticGas : public Potion {
public:
	const char* javaClassName() const override;

	// Java (:32): no initializer beyond the unported icon.
	PotionOfParalyticGas();
	~PotionOfParalyticGas() override = default;

	// Java (:39-50). PARTIAL: the blob seeding is real, splash/sound are
	// guarded (see the .cpp).
	void shatter(int32_t cell) override;

	// Java (:53-55).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace potions
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
