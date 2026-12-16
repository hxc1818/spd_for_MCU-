// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.StartScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   StartScene.java
//
// WHAT THIS IS: the saved-games screen. The title backdrop, a title header, one
// SaveSlotButton per game in progress plus one for a new game, and a sort
// button that flips the games-in-progress ordering and resets the scene.
//
// PORT NOTES / SEAMS
//   * GamesInProgress.checkAll() is a loud stub (it needs the unported
//     GamesInProgress.check() file path and the sort). The scene enumerates
//     the already-cached slotStates in slot order; the sort button still edits
//     SPDSettings.gamesInProgressSort(). firstEmpty() is likewise reduced to
//     the first slot explicitly cached as empty.
//   * Badges.loadGlobal()/Journal.loadGlobal() reach the unported file layer
//     (loud stubs), so the host restores those profiles instead.
//   * windows.IconTitle is the real port now (used directly). ui.ExitButton is
//     not swapped in: its port would quit from a menu scene (see
//     JournalScene.h). The local EXIT IconButton keeps Java's geometry (20x20
//     desktop) and returns to the title.
//   * PixelScene.getCommonInsets() is not declared in the ported PixelScene;
//     commonInsets() is an empty rect (the HAL has no system bars/cutouts).
//   * HeroClass.spritesheet() is not ported. The slot's hero portrait uses the
//     class interface icon as a placeholder; the class icon beside it is the
//     same icon, as in Java.
//   * WndGameInProgress is not ported: clicking an existing save is a
//     documented TODO. Clicking a new-game slot switches to HeroSelectScene.
//   * BitmapText(PixelScene.pixelFont) becomes the built-in BitmapText at 7 px.
//   * Assets.Sounds.CLICK is not wired; the port plays placeholder sample 0.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class StartScene : public PixelScene {
public:
	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create()
	void create() override;

protected:
	// Java: protected void onBackPressed()
	void onBackPressed() override;

private:
	// Java: private static final int SLOT_WIDTH = 120; SLOT_HEIGHT = 22;
	static constexpr int SLOT_WIDTH = 120;
	static constexpr int SLOT_HEIGHT = 22;

	// Java: private static class SaveSlotButton extends Button
	class SaveSlotButton;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
