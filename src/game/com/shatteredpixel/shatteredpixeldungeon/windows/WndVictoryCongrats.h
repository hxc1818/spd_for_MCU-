// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndVictoryCongrats
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndVictoryCongrats.java
//
// WHAT THIS IS: the post-victory message -- an amulet title, a congratulation
// text, three icon+text rows (challenges, custom seeds, dailies), a final
// thank-you, and Support/Close buttons. Back is ignored.
//
// PORT NOTES / SEAMS
//   * IconTitle is not ported: WndTitledMessage's TextTitleBar renders the
//     title text without the amulet sprite.
//   * RenderedTextBlock is replaced by BitmapText.
//   * SupporterScene is not ported: the Support button is laid out exactly as
//     in Java but its scene switch is a documented TODO (no callback).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndVictoryCongrats : public ui::Window {
public:
	WndVictoryCongrats();

	void onBackPressed() override;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
