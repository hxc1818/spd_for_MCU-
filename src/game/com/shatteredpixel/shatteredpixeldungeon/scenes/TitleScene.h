// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.scenes.TitleScene
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   TitleScene.java
//
// WHAT THIS IS: the start screen of the playable shell. It paints a dark
// dungeon backdrop, the game title and subtitle, a PLAY button and an ABOUT
// button that opens a modal Window.
//
// PORT NOTES
//   * Java switches to concrete scenes (HeroSelectScene, StartScene,
//     AboutScene, ...). The shell must not depend on GameScene.h, so PLAY
//     consults the static playSceneFactory_ seam; when the host has not
//     installed a factory it opens a modal Window instead of doing nothing.
//   * The Java banners, torches, badges and music are asset/settings layers
//     that are not ported yet; the title uses the self-contained BitmapText.
//   * The lower navigation row switches to the now-ported menu scenes
//     (StartScene, HeroSelectScene, ChangesScene, JournalScene, RankingsScene,
//     NewsScene, SupporterScene) through PixelScene::switchNoFade. PLAY keeps
//     its pinned playSceneFactory seam and ABOUT keeps its modal window.
//   * Widgets are laid out in PixelScene::uiCamera coordinates and carry that
//     camera explicitly, so Button's PointerArea hit-testing resolves to the
//     same camera the widgets are drawn with (Scene::camera() returns
//     Camera::main, which would otherwise be inherited).
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/watabou/noosa/BitmapText.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class TitleScene : public PixelScene {
public:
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

private:
	void onPlay();
	void onAbout();
	void showMessage(const std::string& heading, const std::string& body,
	                 int headingColor, int bodyColor);

	spd::Ref<watabou::noosa::ColorBlock> background_;
	spd::Ref<watabou::noosa::BitmapText> titleText_;
	spd::Ref<watabou::noosa::BitmapText> subtitleText_;
	spd::Ref<ui::RedButton> playButton_;
	spd::Ref<ui::StyledButton> aboutButton_;

	inline static watabou::noosa::Game::SceneFactory playSceneFactory_ =
	    nullptr;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
