// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.CharHealthIndicator
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   CharHealthIndicator.java
//
// WHAT THIS IS: the slim HP bar drawn above a char's sprite. It is a
// HealthBar one pixel tall that follows its target's sprite and is only
// visible while the char is hurt, shielded or taking damage over time.
//
// PORT NOTES
//   * Java's constructor adds itself to the GameScene (GameScene.add(this)).
//     A C++ constructor has no Ref to itself yet, so the constructor only
//     stores the target and the creator adds it: CharSprite::link() calls
//     GameScene::add(health) right after constructing the indicator.
//   * HealthBar's constructor already calls init(), so createChildren() runs
//     once from the base and once from this class's constructor body; the base
//     guard makes the second call cheap and height is then lowered to 1.
//   * update() reads target.sprite (the back-reference), so it only draws once
//     the char is linked to a live sprite.
//
// NAME NOTE: Java has the field `target` AND the method `target(Char)`, so the
// field is `target_` here and the method keeps Java's name.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HealthBar.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Char;
}

namespace ui {

class CharHealthIndicator : public HealthBar {
public:
	// Java: private static final int HEIGHT = 1; (:30)
	static constexpr int HEIGHT = 1;

	// Java: public CharHealthIndicator( Char c ) (:34-37)
	explicit CharHealthIndicator(actors::Char* c);

	// Java: @Override public void update() (:46-59)
	void update() override;

	// Java: public void target( Char ch ) (:61-67)
	void target(actors::Char* ch);
	// Java: public Char target() (:69-71)
	actors::Char* target() const;

protected:
	// Java: @Override protected void createChildren() (:40-44)
	void createChildren() override;

private:
	// Java: private Char target; (:32) -- renamed, see NAME NOTE.
	actors::Char* target_ = nullptr;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
