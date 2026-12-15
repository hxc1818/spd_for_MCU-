// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.HealthBar
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   HealthBar.java
//
// WHAT THIS IS: a two-pixel-tall bar showing a Char's HP. Four ColorBlocks are
// stacked in this order: dark-red background, white shield, green HP, and a
// translucent-black incoming-DOT overlay pinned to the end of the shield.
// Everything is expressed as a 0..1 fraction of the bar width and rounded UP
// to the nearest device pixel, exactly like the Java layout.
//
// M1 deviation from Java:
//   * Java's Component constructor calls the virtual createChildren(). C++
//     cannot dispatch to a virtual from a base constructor, so the default
//     constructor calls init() once the object is fully constructed (guarded,
//     so a later explicit init() is harmless). See Component.h.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/ColorBlock.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {
class Char;
}

namespace ui {

class HealthBar : public watabou::noosa::ui::Component {
public:
	HealthBar();

	// Java: public void level( float value )
	void level(float value);

	// Java: public void level( float health, float shield, float DOT )
	// Renamed parameters: they would shadow the members of the same name.
	void level(float healthValue, float shieldValue, float dotValue);

	// Java: public void level( Char c )
	void level(actors::Char* c);

protected:
	spd::Ref<watabou::noosa::ColorBlock> bg;
	spd::Ref<watabou::noosa::ColorBlock> shld;
	spd::Ref<watabou::noosa::ColorBlock> hp;
	spd::Ref<watabou::noosa::ColorBlock> dot;

	void createChildren() override;
	void layout() override;

private:
	float health = 0.0f;
	float shield = 0.0f;
	float incomingDOT = 0.0f;

	bool initialized_ = false;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
