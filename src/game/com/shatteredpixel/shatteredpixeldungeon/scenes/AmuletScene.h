// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.AmuletScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   AmuletScene.java (181 lines)
//
// WHAT THIS IS: the amulet dialog after Yog-Dzewa. It shows the amulet, the
// closing text (unless noText) and two buttons: EXIT finishes the game and
// STAY returns to the dungeon. Little speck particles twinkle around the
// amulet.
//
// PORT NOTES / SEAMS
//   * ASSET SEAM: Assets.Sprites.AMULET and Assets.Effects.SPECKS are path
//     constants; the PNG decoder is not ported, so both are placeholder
//     textures with the geometry the layout needs.
//   * onExitClick() runs Java's Dungeon.win( Amulet.class ) through the ported
//     Dungeon::win()/Rankings::submit() and then Java's deleteGame +
//     Badges::saveGlobal. Both Delayers switch to the ported RankingsScene.
//   * Music.INSTANCE.playTracks( [THEME_2, THEME_1], ... ) starts one track in
//     the HAL-backed Music: THEME_2 only.
//   * PixelScene.renderTextBlock() returns BitmapText here, but the layout
//     needs RenderedTextBlock's maxWidth(): a local renderText() builds the
//     widget, like ChangesScene.
//   * Group.recycle( Speck.class ) becomes recycle() + a documented blind cast:
//     the only recycled members in this scene are Specks.
//   * getCommonInsets() is not declared in the ported PixelScene: commonInsets()
//     returns an empty RectF (the ChangesScene stand-in).
//   * ENTRY SEAM: items/Amulet.cpp's showAmuletScene() (which sets noText,
//     switches here and runs the afterCreate callback -- Badges::validateVictory/
//     validateChampion, Dungeon::saveAll, Badges::saveGlobal) is still a loud
//     stub; the scene is entered directly until that lands.
#pragma once

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace ui {
class RenderedTextBlock;
class StyledButton;
}  // namespace ui

namespace scenes {

class AmuletScene : public PixelScene {
public:
	// Java's private constants (:49-52).
	static constexpr int WIDTH = 120;
	static constexpr int BTN_HEIGHT = 20;
	static constexpr float SMALL_GAP = 2;
	static constexpr float LARGE_GAP = 8;

	// Java: public static boolean noText = false; (:54)
	inline static bool noText = false;

	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Port-only test accessors (headless scene tests): the two buttons.
	spd::Ref<ui::StyledButton> exitButton() const;
	spd::Ref<ui::StyledButton> stayButton() const;

	// Java: public void create() (:66-157) / public void update() (:170-180).
	void create() override;
	void update() override;

protected:
	// Java: protected void onBackPressed() (:160-165).
	void onBackPressed() override;

private:
	// Java's anonymous Delayer subclasses (:87-101 and :91-96).
	class ExitDelayer;
	class RankingsDelayer;

	// Java's button callbacks, kept as members so the lambdas stay one line.
	void onExitClick();
	void onStayClick();

	// Java: private Image amulet; (:56)
	spd::Ref<watabou::noosa::Image> amulet;
	// Java: StyledButton btnExit = null; StyledButton btnStay = null; (:62-63)
	spd::Ref<ui::StyledButton> btnExit;
	spd::Ref<ui::StyledButton> btnStay;
	// Java: private float timer = 0; (:167)
	float timer = 0;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
