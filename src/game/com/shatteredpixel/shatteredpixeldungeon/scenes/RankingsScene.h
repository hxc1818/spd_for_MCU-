// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.RankingsScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   RankingsScene.java
//
// WHAT THIS IS: the high-score screen. The title backdrop, a title header and
// one Record row per saved ranking (or a "no games" line); each row shows the
// position, a tombstone/amulet shield, the run description, depth and hero
// level, and clicking it opens the details.
//
// PORT NOTES / SEAMS
//   * Rankings.INSTANCE.load() reaches the unported file layer (a loud stub),
//     so it is not called; the host restores records first. The scene renders
//     whatever records are already loaded.
//   * windows.IconTitle is the real port now (used directly). ui.ExitButton is
//     not swapped in: its port would quit from a menu scene (see
//     JournalScene.h). The local EXIT IconButton keeps Java's geometry (20x20
//     desktop) and returns to the title.
//   * PixelScene.getCommonInsets() is not declared in the ported PixelScene;
//     commonInsets() is an empty rect (the HAL has no system bars/cutouts).
//   * WndDailies, WndRanking and WndVictoryCongrats are not ported. The daily
//     button and record rows keep their Java positions and open documented
//     substitutes (the record row opens a WndTitledMessage with the record
//     description); the victory congrats is a TODO so its nag flag is not
//     consumed.
//   * BitmapText(PixelScene.pixelFont) becomes the port's built-in BitmapText
//     with a 7 px pixel size; PixelScene.pixelFont is not part of the port.
//   * Assets.Sounds.CLICK is not wired; the port plays placeholder sample 0.
//   * Flare and ItemSprite exist; the Flare's ray drawing is deferred by its own
//     port (geometry and lifetime are real).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class RankingsScene : public PixelScene {
public:
	// Java: public static class Record extends Button -- the ranking row.
	class Record;

	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create() / public void destroy()
	void create() override;
	void destroy() override;

protected:
	// Java: protected void onBackPressed()
	void onBackPressed() override;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
