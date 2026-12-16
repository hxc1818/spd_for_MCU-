// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.scenes.AboutScene
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   AboutScene.java
//
// WHAT THIS IS: the credits screen. A scrolling column (two columns in
// landscape) of credit blocks -- logo, author, body text and an optional
// clickable link -- over the animated title backdrop.
//
// PORT NOTES / SEAMS
//   * PixelScene::getCommonInsets() is not declared in the ported PixelScene;
//     commonInsets() in the .cpp returns an empty rect because the HAL has no
//     system bars, cutouts or safe insets.
//   * ui.ExitButton is not ported. The exit control is a StyledButton in the
//     same corner with the same role (the ChangesScene convention).
//   * ShatteredPixelDungeon.platform.openURI() is not ported; openURI() in the
//     .cpp logs the URL (documented TODO) so link clicks stay observable.
//   * The private nested CreditsBlock is a file-local Component in the .cpp:
//     it is self-contained and never named outside this scene.
//   * onBackPressed() uses Game::switchScene(TitleScene::createScene): Java
//     calls ShatteredPixelDungeon.switchScene, and the port's only fade helper
//     is the plain Game switch (switchNoFade would drop the fade).
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class AboutScene : public PixelScene {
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
