// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ExitButton
// (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/ui/
//   ExitButton.java
//
// WHAT THIS IS: the EXIT icon button. On the title screen it quits the game;
// anywhere else it returns to the title screen. The width grows to 40 in
// landscape on non-desktop builds.
//
// PORT NOTES
//   * Java's `Game.scene() instanceof TitleScene` is resolved through the
//     port's -fno-rtti scene-kind tag: Game::currentSceneFactory() compared
//     with TitleScene::createScene. On the title screen the button quits
//     (Game::finish); from every other live scene it switches back to the
//     title, exactly like Java.
//   * IconButton's constructor chain runs createChildren() in Java; here the
//     ExitButton constructor calls init() once the object is fully built.
#pragma once

#include <string>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/IconButton.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

class ExitButton : public IconButton {
public:
	// Java: public ExitButton() (:35-40)
	ExitButton();

protected:
	// Java: @Override protected void onClick() (:42-49)
	void onClick() override;
	// Java: @Override public GameAction keyAction() (:51-54)
	watabou::input::GameAction keyAction() override;

	// Java: @Override protected String hoverText() (:56-59).
	std::string hoverText() override;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
