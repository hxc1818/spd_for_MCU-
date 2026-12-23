// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.HeroSelectScene
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   HeroSelectScene.java
//
// WHAT THIS IS: the hero-selection screen between the saved-games list and a
// new run. It paints a colour backdrop with edge fades, one button per hero
// class, a start button, an info button, an exit button and a collapsible
// options pane (custom seed, daily, challenges, randomised run).
//
// PORT NOTES / SEAMS
//   * HeroClass.spritesheet()/splashArt() are not declared (HeroClass lives
//     outside this lane). The class button slices the real hero sheet through
//     HeroSprite::sheetFor() and the background loads the splash through the
//     local heroSplashArt() mapping; both are the exact Java class -> asset
//     tables. The staged splash files are PNG bytes under the .jpg names, so
//     Texture::get decodes them; a missing asset keeps the solid fallback.
//   * HeroClass.isUnlocked() is not ported; heroClassUnlocked() in the .cpp
//     reproduces the Java body from Badges::isUnlocked and
//     DeviceCompat::isDebug (WARRIOR always unlocked).
//   * WndHeroInfo, WndTextInput, WndChallenges, WndOptions, WndMessage and
//     WndVictoryCongrats are ported and wired: the info button opens the class
//     info tabs, the custom-seed button validates through DungeonSeed, the
//     challenge button opens WndChallenges, the daily dialog uses WndOptions
//     and the victory nag opens WndVictoryCongrats.
//   * Dungeon.initSeed() runs on the real InterlevelScene path (a host
//     installs startSceneFactory()), exactly like Java; the headless
//     Dungeon::newGame() composition keeps the caller's deterministic seed
//     that the scene tests pin. ActionIndicator.clearAction() and
//     InterlevelScene.mode = DESCEND run on both paths. The start/daily
//     buttons switch scenes through the startSceneFactory() seam when a host
//     installs one (Java goes to InterlevelScene); otherwise they continue
//     through Dungeon::newGame() + GameScene.
//   * GamesInProgress.checkAll() is real now: the daily duplicate check is
//     ported.
//   * TextureCache is not a class in the port: gradientTexture() builds the
//     same 1 x N ARGB stops directly and Texture::solid()/Texture::get() back
//     the solid colours and asset textures (the software renderer's cache).
//   * The portrait inset bar is a real SkinnedBlock over Texture::solid, like
//     Java.
//   * PixelScene.getCommonInsets() is not declared in the ported PixelScene;
//     commonInsets() is an empty rect (the HAL has no system bars/cutouts).
//   - Window.offset(Point) exists; the info windows are offset by a sixth of
//     the screen width in landscape exactly like Java.
//   * PointerArea's onSignal() is not virtual in the port, so the full-screen
//     fade resetter overrides the virtual onPointerUp() hook instead and sets
//     NEVER_BLOCK to keep Java's "never consume the event" behaviour.
//   * BitmapText(PixelScene.pixelFont) and hoverText() have no counterparts;
//     the port's BitmapText/font seam and the tooltip layer are documented in
//     the .cpp.
#pragma once

#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RenderedTextBlock.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/StyledButton.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/RectF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace scenes {

class HeroSelectScene : public PixelScene {
public:
	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Port seam: what the start button switches to once the run is set up.
	// Java goes to InterlevelScene; this factory is the host override (nullptr
	// means the scene continues through Dungeon::newGame() + GameScene).
	static void setStartSceneFactory(watabou::noosa::Game::SceneFactory factory);
	static watabou::noosa::Game::SceneFactory startSceneFactory();

	// Java: public void create() / public void update()
	void create() override;
	void update() override;

	// Headless test accessors: the start button is only visible/active once a
	// hero class is selected (Java's startBtn field), and the hero buttons in
	// heroClassValues() order (WARRIOR first).
	spd::Ref<ui::StyledButton> startButton() const;
	int heroButtonCount() const;
	spd::Ref<ui::StyledButton> heroButton(int index) const;

protected:
	// Java: protected void onBackPressed()
	void onBackPressed() override;

private:
	// Java: private class HeroBtn extends StyledButton
	class HeroBtn;
	// Java: private class GameOptions extends Component
	class GameOptions;

	void updateOptionsColor();
	void setSelectedHero(actors::hero::HeroClass cl);
	void showHeroInfo(actors::hero::HeroClass cl);
	void updateFade();
	void resetFade();

	// Java fields (:80-98), same names and roles.
	spd::Ref<watabou::noosa::Image> background;
	spd::Ref<watabou::noosa::Image> fadeLeft;
	spd::Ref<watabou::noosa::Image> fadeRight;
	spd::Ref<ui::IconButton> btnFade;  // only on landscape

	// fading UI elements
	spd::Ref<ui::RenderedTextBlock> title;
	std::vector<spd::Ref<ui::StyledButton>> heroBtns;
	spd::Ref<ui::RenderedTextBlock> heroName;  // only on landscape
	spd::Ref<ui::RenderedTextBlock> heroDesc;  // only on landscape
	spd::Ref<ui::StyledButton> startBtn;
	spd::Ref<ui::IconButton> infoButton;
	spd::Ref<ui::IconButton> btnOptions;
	spd::Ref<GameOptions> optionsPane;
	spd::Ref<ui::IconButton> btnExit;

	watabou::utils::RectF insets;

	// Java: private float uiAlpha;
	float uiAlpha = 0.0f;

	inline static watabou::noosa::Game::SceneFactory startSceneFactory_ =
	    nullptr;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
