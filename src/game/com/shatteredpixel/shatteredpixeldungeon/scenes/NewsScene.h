// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.scenes.NewsScene
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   NewsScene.java
//
// WHAT THIS IS: the in-game news page. It lists the fetched headlines as
// article buttons (one column in portrait, two in landscape) and opens a
// titled window with the summary and a link to the full article. When no
// articles are available (or the language is not English) an info box explains
// why and offers a button to enable data/news.
//
// PORT NOTES / SEAMS
//   * PixelScene::getCommonInsets() is not declared in the ported PixelScene;
//     commonInsets() in the .cpp returns an empty rect (the HAL has no system
//     bars, cutouts or safe insets).
//   * windows.IconTitle is the real port now (used directly). ui.ExitButton is
//     not swapped in: its port decides "quit vs return to title" from
//     !PixelScene::inGameScene, which is false in every menu scene, so it would
//     quit instead of returning to the title. The exit control stays a
//     StyledButton (ChangesScene convention) until ExitButton carries a
//     scene-kind check.
//   * ShatteredPixelDungeon.platform.openURI() is not ported; openURI() in the
//     .cpp logs the URL (documented TODO).
//   * News.parseArticleIcon() is not ported (see News.h): the generic NEWS
//     icon stands in for the article icon.
//   * Game.platform.connectedToUnmeteredNetwork() is not ported:
//     connectedToUnmeteredNetwork() returns true (desktop assumption).
//   * messages.Languages is not ported: the English check is the language code
//     ("en") from the Messages seam.
//   * onBackPressed() keeps Java's switchNoFade(TitleScene).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class NewsScene : public PixelScene {
public:
	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create() / public void update()
	void create() override;
	void update() override;

protected:
	// Java: protected void onBackPressed()
	void onBackPressed() override;

private:
	// Java: boolean displayingNoArticles = false; (:52)
	bool displayingNoArticles = false;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
