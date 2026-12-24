// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.potions.
// PotionOfMindVision (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/potions/
//   PotionOfMindVision.java (57 lines)
//
// PORTED:
//   * apply() (:40-51): identify(), Buff.prolong(hero, MindVision.class,
//     MindVision.DURATION) and Dungeon.observe() (the TEST SEAM in Dungeon.h
//     covers the unported sight update -- see the .cpp);
//   * value() (:54-56) including the isKnown() branch;
//   * the identity seams and the SPD_REGISTER_CLASS registration.
//
// NOT PORTED -- guarded, never faked (see the .cpp for every site):
//   * the icon (:36) -- an unported asset id;
//   * SpellSprite.show(...) (:43) -- the effects package is unported;
//   * both GLog.i(...) lines (:46-50) -- GLog is unported (message only).
//
// BUNDLE: PotionOfMindVision adds no save keys (Item's format is the whole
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

class PotionOfMindVision : public Potion {
public:
	const char* javaClassName() const override;

	// Java (:33): no initializer beyond the unported icon.
	PotionOfMindVision();
	~PotionOfMindVision() override = default;

	// Java (:40-51).
	void apply(actors::hero::Hero* hero) override;

	// Java (:54-56).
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
