// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.SupporterScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   SupporterScene.java
//
// WHAT THIS IS: the supporter page. A title, an introductory message box
// signed by Evan, and a link button to the Patreon page, over the animated
// title backdrop.
//
// PORT NOTES / SEAMS
//   * PixelScene::getCommonInsets() is not declared in the ported PixelScene;
//     commonInsets() in the .cpp returns an empty rect (the HAL has no system
//     bars, cutouts or safe insets).
//   * windows.IconTitle is the real port now and is used directly. ui.ExitButton
//     is not swapped in: its port decides "quit vs return to title" from
//     !PixelScene::inGameScene, which is false in every menu scene, so it would
//     quit instead of returning to the title. The exit control stays a
//     StyledButton (ChangesScene convention) until ExitButton carries a
//     scene-kind check.
//   * ShatteredPixelDungeon.platform.openURI() is not ported; openURI() in the
//     .cpp logs the exact Patreon URL (with its tracking query) as a
//     documented TODO.
//   * messages.Languages is not ported: the English check is the language
//     code ("en") from the Messages seam.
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

class SupporterScene : public PixelScene {
public:
	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create()
	void create() override;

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
