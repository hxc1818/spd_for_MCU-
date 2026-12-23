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
//   * FileUtils is ported; cleanTempFiles() forwards to
//     FileUtils::cleanTempFiles(), which reports false when no writable root is
//     configured, keeping the save-warning flow dormant like a clean temp dir.
//   * ControllerHandler is ported; controllerConnected() forwards
//     isControllerConnected() (false on PC until a backend marks it active).
//   * The glow-sign blend stays a seam (the software renderer has no light
//     blend mode). Music (THEME_1/THEME_2) is real through
//     Music::playTracks, and the two Fireball torches are real (placeTorch
//     constructs a Fireball, whose constructor resolves the tall/short sheets
//     through Texture::get). The banner and glow images are real Images over
//     the banners atlas (Texture::get; a same-size neutral stand-in only while
//     no asset loader is installed).
//   * The ENTER path asks heroSelectSceneFactory() (the host can install
//     HeroSelectScene::createScene) and falls back to TitleScene.
//   * WndSettings.WndArabicWarn is ported (nested body in WndSettings.cpp,
//     exposed through WndSettings::arabicWarn()); the Arabic language check
//     shows it.
//   * updateVersion() keeps Java's structure, but the file-backed migration
//     (Badges/Journal/Rankings load+save) stays dormant: Rankings::
//     loadGameData() still misses its Belongings.identify() tail (Belongings
//     has no identify() in the port), so a partial run could rewrite real
//     profiles. Dungeon's daily flags are reset and the version is recorded.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace effects {
class Fireball;
}  // namespace effects

namespace scenes {

class WelcomeScene : public PixelScene {
public:
	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create()
	void create() override;

	// Port seam: the ENTER path uses this factory; nullptr means
	// TitleScene::createScene.
	static void setHeroSelectSceneFactory(
	    watabou::noosa::Game::SceneFactory factory);
	static watabou::noosa::Game::SceneFactory heroSelectSceneFactory();

	// Headless verification / UI-test accessors (Java keeps these local).
	spd::Ref<watabou::noosa::Image> titleBanner() const;
	spd::Ref<effects::Fireball> leftTorch() const;
	spd::Ref<effects::Fireball> rightTorch() const;

private:
	// Java: private void placeTorch( float x, float y ) (:244-251)
	// Port deviation: returns the fireball so create() can keep both torches
	// for the accessors above. Java discards the result.
	spd::Ref<effects::Fireball> placeTorch(float x, float y);

	// Java: private void updateVersion( int previousVersion ) (:253-298)
	void updateVersion(int previousVersion);

	spd::Ref<watabou::noosa::Image> title_;
	spd::Ref<effects::Fireball> leftTorch_;
	spd::Ref<effects::Fireball> rightTorch_;

	inline static watabou::noosa::Game::SceneFactory heroSelectSceneFactory_ =
	    nullptr;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
