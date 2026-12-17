// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndGameInProgress
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndGameInProgress.java
//
// WHAT THIS IS: the "continue saved game" window for one slot -- a hero avatar
// title, an optional challenges button, two columns of stat rows (STR, HP,
// EXP, gold, depth, seed) rendered at shrinking font sizes until they fit, and
// Continue / Erase buttons.
//
// PORT NOTES / SEAMS
//   * GamesInProgress::Info is a struct of optionals in the port; a missing
//     hero class is Java's null dereference (loud NPE here).
//   * Continue switches to InterlevelScene in CONTINUE mode (which restores
//     the saved run), and Erase confirms through WndOptions then deletes the
//     slot and returns to StartScene -- both exactly as Java.
//   * Java's `Game.scene().add(...)` is the ported Game::scene()->add(...).
//   * The text-shrink loops get a `size >= 1` guard: RenderedTextBlock clamps
//     at tiny sizes, so a pathological width would otherwise spin.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndGameInProgress : public ui::Window {
public:
	// Java: private static final int WIDTH = 120;
	static constexpr int WIDTH = 120;

	// Java: public WndGameInProgress(final int slot)
	explicit WndGameInProgress(int slot);

private:
	void statSlot(const std::string& label, const std::string& value);
	void statSlot(const std::string& label, int value);

	// Java: private int GAP = 6; private float pos;
	int GAP = 6;
	float pos = 0.0f;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
