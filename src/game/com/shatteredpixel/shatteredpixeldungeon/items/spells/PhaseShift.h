// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// PhaseShift (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   PhaseShift.java (87 lines):
//
//   * the instance initializer (:33-39): usesTargeting and talentChance
//     (image and Recipe.OUT_QUANTITY's recipe are unported);
//   * affectTarget() (:42-64): teleportChar, the mob's HUNTING -> WANDERING
//     reset and beckon, and Paralysis for non-boss/miniboss targets;
//   * value()/energyVal() (:66-74).
//
// NOT PORTED (no headless state): GLog warnings, and the nested Recipe
// (Recipe is unported).
//
// BUNDLE: PhaseShift adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/TargetedSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class PhaseShift : public TargetedSpell {
public:
	// Java's instance initializer (:33-39).
	PhaseShift();
	~PhaseShift() override = default;

	// Java (:42-64).
	void affectTarget(mechanics::Ballistica& bolt,
	                  actors::hero::Hero& hero) override;

	// Java (:66-70) / (:72-74).
	int value() override;
	int energyVal() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
