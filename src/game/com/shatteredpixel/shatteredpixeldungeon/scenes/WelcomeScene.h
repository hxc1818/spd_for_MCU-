// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.WelcomeScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   WelcomeScene.java
//
// WHAT THIS IS: the first screen after a launch or an update. It shows the
// title banner, a message describing the update (or the intro for a first
// run), and CONTINUE / CHANGES buttons. It records the version so the screen
// does not repeat, and owns the version-migration hook.
//
// PORT NOTES / SEAMS
//   * PixelScene::getCommonInsets() is not declared in the ported PixelScene;
//     commonInsets() in the .cpp returns an empty rect (the HAL has no system
//     bars, cutouts or safe insets).
//   * ShatteredPixelDungeon.versionCode is a runtime platform value in Java.
//     The port only carries the release constants, so currentVersionCode()
//     returns v4_0_0 (the LATEST_UPDATE).
//   * FileUtils.cleanTempFiles() is not ported: cleanTempFiles() returns false,
//     keeping the save-warning flow dormant exactly like a clean temp dir.
//   * Game.platform's controller query is not ported: controllerConnected()
//     returns false.
//   * Music (THEME_1/THEME_2), Fireball torches and the glow-sign blend are
//     asset/blend seams; the banner and glow images are real Images over a
//     placeholder banners texture with the Java frame extents.
//   * HeroSelectScene is not ported: the ENTER path asks
//     heroSelectSceneFactory() and falls back to TitleScene.
//   * WndSettings.WndArabicWarn is not ported; the Arabic check is kept with a
//     TODO.
//   * updateVersion() keeps Java's structure, but the file-backed migration
//     (Badges/Journal/Rankings load+save) is not invoked because those calls
//     abort at the unported FileUtils layer. Dungeon's daily flags are reset
//     and the version is recorded.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class WelcomeScene : public PixelScene {
public:
	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create()
	void create() override;

	// Port seam: HeroSelectScene is not ported. The ENTER path uses this
	// factory; nullptr means TitleScene::createScene.
	static void setHeroSelectSceneFactory(
	    watabou::noosa::Game::SceneFactory factory);
	static watabou::noosa::Game::SceneFactory heroSelectSceneFactory();

private:
	// Java: private void placeTorch( float x, float y ) (:244-251)
	void placeTorch(float x, float y);

	// Java: private void updateVersion( int previousVersion ) (:253-298)
	void updateVersion(int previousVersion);

	inline static watabou::noosa::Game::SceneFactory heroSelectSceneFactory_ =
	    nullptr;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
