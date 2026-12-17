// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.scenes.StartScene (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/scenes/
//   StartScene.java
//
// WHAT THIS IS: the saved-games screen. The title backdrop, a title header, one
// SaveSlotButton per game in progress plus one for a new game, and a sort
// button that flips the games-in-progress ordering and resets the scene.
//
// PORT NOTES / SEAMS
//   * GamesInProgress.checkAll()/check()/firstEmpty() read the real save files
//     through the ported FileUtils layer; a new-game slot switches to
//     HeroSelectScene and an existing one opens WndGameInProgress, exactly
//     like Java.
//   * Badges.loadGlobal()/Journal.loadGlobal() are wired in create(); a
//     missing save file initialises an empty profile.
//   * ui.ExitButton is the real port now (a menu scene returns to the title).
//   * PixelScene.getCommonInsets() is not declared in the ported PixelScene;
//     commonInsets() is an empty rect (the HAL has no system bars/cutouts).
//   * The slot's hero portrait uses HeroSprite::avatar(cl, armorTier), the
//     ported equivalent of Java's Image(cl.spritesheet(), ...); the class icon
//     beside it is Icons.get(cl), as in Java.
//   * BitmapText(PixelScene.pixelFont) becomes the built-in BitmapText at 7 px.
//   * Assets.Sounds.CLICK is wired through Sample::play(Assets::Sounds::CLICK).
#pragma once

#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace ui {
class Button;
}  // namespace ui

namespace scenes {

class StartScene : public PixelScene {
public:
	// Game::SceneFactory entry point (Java switches by class token).
	static spd::Ref<watabou::noosa::Scene> createScene();

	// Java: public void create()
	void create() override;

	// Port-only test accessors: the save-slot buttons in creation order.
	int saveSlotCount() const;
	spd::Ref<ui::Button> saveSlotButton(int index) const;

protected:
	// Java: protected void onBackPressed()
	void onBackPressed() override;

private:
	// Java: private static final int SLOT_WIDTH = 120; SLOT_HEIGHT = 22;
	static constexpr int SLOT_WIDTH = 120;
	static constexpr int SLOT_HEIGHT = 22;

	// Java: private static class SaveSlotButton extends Button
	class SaveSlotButton;

	std::vector<spd::Ref<ui::Button>> slotButtons_;
};

}  // namespace scenes
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
