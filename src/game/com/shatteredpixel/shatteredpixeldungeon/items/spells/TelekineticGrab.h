// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// TelekineticGrab (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/spells/
//   TelekineticGrab.java (133 lines):
//
//   * the instance initializer (:35-41): talentChance;
//   * fx() (:44-51): the BEACON missile colour is VFX only -- the port keeps
//     the override and does nothing, exactly like the base fx;
//   * timeToCast() (:54-57): 0, the time is processed by the spell's logic;
//   * affectTarget() (:60-117): the DwarfKing-on-his-throne special case, the
//     PinCushion grab loop and the heap pickup loop are Java's. Every item
//     pickup goes through Item::doPickUp, which is a loud stub in this build
//     (Belongings/GameScene unported), so the first item refuses.
//   * value()/energyVal() (:119-127).
//
// NOT PORTED (no headless state): GLog, the ItemSprite refreshes, and the
// nested Recipe (Recipe is unported).
//
// BUNDLE: TelekineticGrab adds no save keys (Item's format is the whole item).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/TargetedSpell.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

class TelekineticGrab : public TargetedSpell {
public:
	// Java's instance initializer (:35-41).
	TelekineticGrab();
	~TelekineticGrab() override = default;

	// Java (:44-51). VFX only (the missile colour).
	void fx(mechanics::Ballistica& bolt) override;

	// Java (:60-117).
	void affectTarget(mechanics::Ballistica& bolt,
	                  actors::hero::Hero& hero) override;

	// Java (:119-123) / (:125-127).
	int value() override;
	int energyVal() override;

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:54-57).
	float timeToCast() override;
};

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
