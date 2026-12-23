// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.scenes.TitleScene
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   TitleScene.java
//
// WHAT THIS IS: the start screen of the playable shell. It paints the
// animated title backdrop (TitleBackground over the four splashes/title
// atlases), the title banner and its pulsing glow, the torch fireballs, the
// game title and subtitle, a PLAY button and an ABOUT button that opens a
// modal Window.
//
// PORT NOTES
//   * Java switches to concrete scenes (HeroSelectScene, StartScene,
//     AboutScene, ...). The shell must not depend on GameScene.h, so PLAY
//     consults the static playSceneFactory_ seam; when the host has not
//     installed a factory it opens a modal Window instead of doing nothing.
//   * The title art is the Java layout: TitleBackground fills the screen,
//     BannerSprites TITLE_LAND/TITLE_PORT is centred in the top region and
//     the matching TITLE_GLOW is drawn over it with the light blend mode and
//     Java's sin() pulse. The two Fireball torches flank it; they are created
//     only when their effects/fireball-tall.png / -short.png textures resolve
//     (Fireball takes them through setTextures()).
//   * The settings entry opens the ported WndSettings on top of the scene, and
//     the desktop exit button is Java's ExitButton; its TitleScene branch is
//     resolved through Game::currentSceneFactory() (the -fno-rtti kind tag).
//   * Badges, music and news/update services: Badges and music are ported and
//     initialised here; the news/update services stay unported. The BitmapText
//     title/subtitle below the banner and the lower navigation row (StartScene,
//     HeroSelectScene, ChangesScene, JournalScene, RankingsScene, NewsScene,
//     SupporterScene via switchNoFade) keep the shell navigable. PLAY keeps its
//     pinned playSceneFactory seam and ABOUT keeps its modal window.
//   * Widgets are laid out in PixelScene::uiCamera coordinates and carry that
//     camera explicitly, so Button's PointerArea hit-testing resolves to the
//     same camera the widgets are drawn with (Scene::camera() returns
//     Camera::main, which would otherwise be inherited). Java instead hides
//     uiCamera on this screen; both cameras are fullscreen at the same zoom,
//     so the result is identical.
//   * The version label is Java's BitmapText("v" + Game.version) (:245-250).
//     Game.version is a platform-set string in Java (the desktop launcher reads
//     the jar manifest); the port's Game has no version member yet and Game.h
//     is outside this lane, so GAME_VERSION below carries the release string.
//     Keep it in step with ShatteredPixelDungeon's version-code constants.
//     TODO(Wave 60 lane B): move GAME_VERSION to com.watabou.noosa.Game
//     (src/game/com/watabou/noosa/Game.h) once that file is in scope.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/watabou/noosa/BitmapText.h"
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

namespace ui {
class ExitButton;
class TitleBackground;
}  // namespace ui

namespace scenes {

class TitleScene : public PixelScene {
public:
	// Java: Game.version (com.watabou.noosa.Game.java:56), the release string
	// the version label shows. Port-only location; see the header note.
	static constexpr const char* GAME_VERSION = "4.0.3";

	// Java: public void create() / public void destroy().
	void create() override;
	void destroy() override;

	// Port seam: the scene the PLAY button switches to. GameScene.h stays out
	// of this header; the host installs the real factory with
	// setPlaySceneFactory(). createScene() is the Game::SceneFactory entry.
	static spd::Ref<watabou::noosa::Scene> createScene();
	static void setPlaySceneFactory(watabou::noosa::Game::SceneFactory factory);
	static watabou::noosa::Game::SceneFactory playSceneFactory();

	// Headless verification / UI-test accessors.
	spd::Ref<ui::RedButton> playButton() const;
	spd::Ref<ui::StyledButton> aboutButton() const;
	spd::Ref<watabou::noosa::BitmapText> titleText() const;
	// Java: private BitmapText version (:80).
	spd::Ref<watabou::noosa::BitmapText> versionText() const;
	spd::Ref<ui::TitleBackground> titleBackground() const;
	spd::Ref<watabou::noosa::Image> titleBanner() const;
	spd::Ref<watabou::noosa::Image> titleGlow() const;
	spd::Ref<effects::Fireball> leftTorch() const;
	spd::Ref<effects::Fireball> rightTorch() const;
	// Java: private ExitButton btnExit (:82), added on desktop (:292-296).
	spd::Ref<ui::ExitButton> exitButton() const;

private:
	void onPlay();
	void onAbout();
	void showMessage(const std::string& heading, const std::string& body,
	                 int headingColor, int bodyColor);

	// Places one Fireball torch at Java's (x, y) hot-spot; returns null when
	// the fireball sheets are unavailable.
	spd::Ref<effects::Fireball> placeTorch(float x, float y);

	spd::Ref<watabou::noosa::ColorBlock> background_;
	spd::Ref<ui::TitleBackground> titleBackground_;
	spd::Ref<watabou::noosa::Image> titleBanner_;
	spd::Ref<watabou::noosa::Image> titleGlow_;
	spd::Ref<effects::Fireball> leftTorch_;
	spd::Ref<effects::Fireball> rightTorch_;
	spd::Ref<watabou::noosa::BitmapText> titleText_;
	spd::Ref<watabou::noosa::BitmapText> subtitleText_;
	// Java: private BitmapText version (:80).
	spd::Ref<watabou::noosa::BitmapText> versionText_;
	spd::Ref<ui::RedButton> playButton_;
	spd::Ref<ui::StyledButton> aboutButton_;
	spd::Ref<ui::ExitButton> exitButton_;

	inline static watabou::noosa::Game::SceneFactory playSceneFactory_ =
	    nullptr;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
