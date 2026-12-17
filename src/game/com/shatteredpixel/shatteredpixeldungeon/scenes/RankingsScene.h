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
//   * Rankings.INSTANCE.load() reads the real rankings.dat through the ported
//     FileUtils layer (a missing file is an empty table), so the scene shows
//     whatever is on disk, exactly like Java.
//   * ui.ExitButton is the real port now (a menu scene returns to the title);
//     windows.IconTitle is used directly as well.
//   * PixelScene.getCommonInsets() is not declared in the ported PixelScene;
//     commonInsets() is an empty rect (the HAL has no system bars/cutouts).
//   * WndDailies, WndRanking and WndVictoryCongrats are ported and wired: the
//     daily button opens WndDailies, a record row opens WndRanking and the
//     victory congrats consumes its nag flag like Java.
//   * BitmapText(PixelScene.pixelFont) becomes the port's built-in BitmapText
//     with a 7 px pixel size; PixelScene.pixelFont is not part of the port.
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
