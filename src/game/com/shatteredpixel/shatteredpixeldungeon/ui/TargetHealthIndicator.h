// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.TargetHealthIndicator
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   TargetHealthIndicator.java
//
// WHAT THIS IS: the wide HP bar drawn over the currently targeted char. It
// tracks one Char, follows its sprite every frame and hides itself when the
// target is gone or its sprite is not visible.
//
// PORT NOTES
//   * Char.isAlive()/isActive()/sprite are ported (sprite as a nullable
//     CharSprite*), so the visibility test is Java's.
//   * Java's Component constructor runs createChildren(); HealthBar's C++
//     constructor calls init() itself (see HealthBar.h), so this subclass only
//     needs to register the singleton.
//   * HUD wiring: QuickSlotButton targets `instance`, and GameScene constructs
//     the indicator and adds it after the health-indicator group (:374-376);
//     on scene exit GameScene unregisters only the instance it installed.
//
// NAME NOTE: Java has the field `target` AND the method `target(Char)`, so the
// field is `target_` here and the method keeps Java's name.
#pragma once

#include <memory>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HealthBar.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Actor;
class Char;
}

namespace ui {

class TargetHealthIndicator : public HealthBar {
public:
	// Java: public static TargetHealthIndicator instance; (:29)
	inline static TargetHealthIndicator* instance = nullptr;

	TargetHealthIndicator();

	// Java: @Override public void update() (:40-54)
	void update() override;

	// Java: public void target( Char ch ) (:56-62)
	void target(actors::Char* ch);
	// Java: public Char target() (:64-66)
	actors::Char* target() const;

private:
	// Java: private Char target; (:31) -- renamed, see NAME NOTE.
	// Hold a weak_ptr to Actor (for Ref-owned chars) so a killed mob erased
	// from level/mobSprites can never leave a dangling raw pointer; targetRaw_
	// covers stack-allocated test Chars with no shared owner.
	std::weak_ptr<actors::Actor> targetWeak_;
	actors::Char* targetRaw_ = nullptr;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
