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
//   * Java's `Game.scene() instanceof TitleScene` cannot be spelled directly:
//     the port builds without RTTI and Scene carries no type tag. The port
//     therefore never quits from a live scene -- it always switches back to
//     TitleScene, which is exactly Java's branch for every non-title scene
//     (About, Journal, Rankings, Start, ...). On TitleScene this re-creates
//     the title instead of exiting; the quit branch needs the scene-kind tag
//     that lives in scenes/PixelScene.h, which this ui/ batch does not own.
//     Quitting is still done when no scene is active.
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

	// Java: @Override protected String hoverText() (:56-59). Port-only
	// declaration: Button has no hover hook yet.
	std::string hoverText() override;
};

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
