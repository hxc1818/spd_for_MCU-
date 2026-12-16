// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndGame (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndGame.java
//
// WHAT THIS IS: the in-game pause menu -- a vertical stack of 20 px RedButtons:
// settings, challenges (only when challenges are active), start/rankings (only
// when there is no living hero), and main menu. addButton()/addButtons() keep
// Java's exact stacking arithmetic.
//
// PORT NOTES
//   * The settings, start (HeroSelectScene), rankings (InterlevelScene mode +
//     RankingsScene) and main-menu (TitleScene) buttons all perform their
//     scene switch through the ported scene factories.
//   * The start/rankings buttons use watabou::noosa::Game::switchScene (Java's
//     fading switch); the menu button uses switchNoFade.
//   * Dungeon::saveAll() is a loud stub in this build, exactly like the other
//     unported file I/O; it is called from the menu button like Java.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndGame : public ui::Window {
public:
	WndGame();

private:
	// Java: private static final int WIDTH = 120; BTN_HEIGHT = 20; GAP = 2;
	static constexpr int WIDTH = 120;
	static constexpr int BTN_HEIGHT = 20;
	static constexpr int GAP = 2;

	void addButton(spd::Ref<ui::RedButton> btn);
	void addButtons(spd::Ref<ui::RedButton> btn1,
	                spd::Ref<ui::RedButton> btn2);

	// Java: private int pos;
	int pos = 0;
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
