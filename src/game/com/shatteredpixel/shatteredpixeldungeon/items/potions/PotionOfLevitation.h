// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfLevitation (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   PotionOfLevitation.java (68 lines)
//
// PORTED:
//   * shatter()'s headless effect (:54): a 1000-volume ConfusionGas blob
//     seeded at the cell (and scheduled, Java's GameScene.add);
//   * apply() (:58-62): identify() and Buff.prolong(hero, Levitation.class,
//     Levitation.DURATION);
//   * value() (:65-67) including the isKnown() branch;
//   * the identity seams and the SPD_REGISTER_CLASS registration.
//
// NOT PORTED -- guarded, never faked (see the .cpp for every site):
//   * the icon (:40) -- an unported asset id;
//   * shatter()'s splash(cell) and the heroFOV sounds (:46-52):
//     Potion::splash is a loud stub, and Sample is unported;
//   * GLog.i(...) in apply() (:61) -- GLog is unported (message only).
//
// BUNDLE: PotionOfLevitation adds no save keys (Item's format is the whole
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

class PotionOfLevitation : public Potion {
public:
	const char* javaClassName() const override;

	// Java (:37): no initializer beyond the unported icon.
	PotionOfLevitation();
	~PotionOfLevitation() override = default;

	// Java (:44-55). PARTIAL: the gas is real, splash/sound are guarded.
	void shatter(int32_t cell) override;

	// Java (:58-62).
	void apply(actors::hero::Hero* hero) override;

	// Java (:65-67).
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
