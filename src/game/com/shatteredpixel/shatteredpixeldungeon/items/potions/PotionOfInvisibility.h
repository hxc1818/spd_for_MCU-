// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfInvisibility (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   PotionOfInvisibility.java (52 lines)
//
// PORTED:
//   * apply() (:40-45): identify() and Buff.prolong(hero, Invisibility.class,
//     Invisibility.DURATION);
//   * value() (:48-50) including the isKnown() branch;
//   * the identity seams and the SPD_REGISTER_CLASS registration.
//
// NOT PORTED -- guarded, never faked (see the .cpp for every site):
//   * the icon (:36) -- an unported asset id;
//   * GLog.i(...) (:43) -- GLog is unported (message only);
//   * Sample.INSTANCE.play( Assets.Sounds.MELD ) (:44) -- audio only.
//
// BUNDLE: PotionOfInvisibility adds no save keys (Item's format is the whole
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

class PotionOfInvisibility : public Potion {
public:
	const char* javaClassName() const override;

	// Java (:33): no initializer beyond the unported icon.
	PotionOfInvisibility();
	~PotionOfInvisibility() override = default;

	// Java (:40-45).
	void apply(actors::hero::Hero* hero) override;

	// Java (:48-50).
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
