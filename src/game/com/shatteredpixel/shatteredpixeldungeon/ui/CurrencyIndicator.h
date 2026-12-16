// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ui.CurrencyIndicator (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   CurrencyIndicator.java
//
// WHAT THIS IS: the transient gold/energy counter. When Dungeon.gold or
// Dungeon.energy changes it shows the new number for TIME seconds, fading out
// over the second half; the two labels stack vertically when both are visible.
//
// PORT NOTE: Java's Component constructor runs createChildren(). C++ cannot
// dispatch to a virtual from a constructor, so construct() then call init()
// once -- or use the create() factory, which does both.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/ui/Component.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class CurrencyIndicator : public watabou::noosa::ui::Component {
public:
	// Java: private static final float TIME = 2f;
	static constexpr float TIME = 2.0f;

	// Java: public static boolean showGold = false;
	inline static bool showGold = false;

	CurrencyIndicator() = default;

	// makeRef + init().
	static spd::Ref<CurrencyIndicator> create();

	// Java: @Override public void update()
	void update() override;

protected:
	// Java: @Override protected void createChildren()
	void createChildren() override;
	// Java: @Override protected void layout()
	void layout() override;

private:
	// Java: private int lastGold = 0; private int lastEnergy = 0;
	int lastGold = 0;
	int lastEnergy = 0;

	// Java: private BitmapText gold; private BitmapText energy;
	spd::Ref<watabou::noosa::BitmapText> gold;
	spd::Ref<watabou::noosa::BitmapText> energy;

	// Java: private float goldTime; private float energyTime;
	float goldTime = 0.0f;
	float energyTime = 0.0f;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
