// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndScoreBreakdown
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndScoreBreakdown.java
//
// WHAT THIS IS: the end-of-run score breakdown -- one label/value row per score
// component (progress, treasure, exploration, bosses, quests), the optional win
// and challenge multipliers, the total, and small explanatory notes under each
// row. Rows at or above Java's per-component thresholds are highlighted.
//
// PORT NOTES / SEAMS
//   * IconTitle is not ported: WndTitledMessage's TextTitleBar renders the
//     title text without the INFO icon.
//   * RenderedTextBlock is replaced by BitmapText.
//   * java.text.NumberFormat is not ported; integral values are grouped with
//     the English ',' separator (a documented deviation -- other locales use
//     their own separators in Java).
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/watabou/noosa/Group.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndScoreBreakdown : public ui::Window {
public:
	// Java binary name (SPD_REGISTER_WINDOW / makeRestorableWindow key).
	static constexpr const char* JAVA_NAME =
	    "com.shatteredpixel.shatteredpixeldungeon.windows.WndScoreBreakdown";

	WndScoreBreakdown();

private:
	// Java: private static final int WIDTH = 115;
	static constexpr int WIDTH = 115;

	// Java: private int GAP = 4;
	int GAP = 4;

	float statSlot(watabou::noosa::Group& parent, const std::string& label,
	               const std::string& value, float pos, bool highlight);
	float addInfo(watabou::noosa::Group& parent, const std::string& info,
	              float pos);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
