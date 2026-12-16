// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndCombo (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndCombo.java
//
// WHAT THIS IS: the Duelist combo move picker -- a title, then one left-
// justified multiline RedButton per Combo.ComboMove showing its requirement
// and description; a move is only enabled while the combo has enough hits.
//
// PORT NOTES / SEAMS
//   * SEAM: Combo::ComboMove's Java title()/desc(count) helpers are not
//     ported (Combo.h documents the omission). The button keeps the move's
//     enum name and the "combo_req" line that Combo does expose; the
//     description tail is a TODO.
//   * Java builds an ItemSprite for the hero's weapon but never adds it; the
//     port keeps the same read and discards the sprite (documented).
//   * Java hides the window before combo.useMove(move); the port calls
//     useMove first and hides last (the WndOptions.cpp rule).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Combo.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndCombo : public ui::Window {
public:
	// Java: private static final int WIDTH_P = 120; WIDTH_L = 180;
	//         MARGIN = 2;
	static constexpr int WIDTH_P = 120;
	static constexpr int WIDTH_L = 180;
	static constexpr int MARGIN = 2;

	// Java: public WndCombo( Combo combo )
	explicit WndCombo(actors::buffs::Combo& combo);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
