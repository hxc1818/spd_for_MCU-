// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoTalent
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndInfoTalent.java
//
// WHAT THIS IS: the talent description window -- a title bar with the talent
// name (and "+points"), the wrapped description (metamorph variant when the
// talent is metamorphosed), and an optional prompt button that runs a
// callback.
//
// PORT NOTES / SEAMS
//   * IconTitle and TalentIcon are not ported: WndTitledMessage's TextTitleBar
//     renders the title text without the talent icon.
//   * RenderedTextBlock is replaced by BitmapText; wrap widths are converted
//     from screen pixels to unscaled font pixels.
//   * The prompt button's Java icon (Icons.TALENT) is kept; RedButton accepts
//     an Image.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndInfoTalent : public ui::Window {
public:
	// Java: public static abstract class TalentButtonCallback
	//         implements Callback.
	class TalentButtonCallback {
	public:
		virtual ~TalentButtonCallback() = default;

		virtual std::string prompt() = 0;
		virtual bool metamorphDesc() { return false; }
		virtual void call() = 0;
	};

	WndInfoTalent(actors::hero::Talent talent, int points,
	              spd::Ref<TalentButtonCallback> buttonCallback);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
