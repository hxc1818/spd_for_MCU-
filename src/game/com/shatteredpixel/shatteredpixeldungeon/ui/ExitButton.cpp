// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ExitButton.
// See ExitButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ExitButton.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/watabou/input/GameAction.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/utils/DeviceCompat.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace ui {

// Java: public ExitButton() (:35-40)
ExitButton::ExitButton() : IconButton(ui::get(Icons::EXIT)) {
	width_ = (scenes::PixelScene::landscape() &&
	          !watabou::utils::DeviceCompat::isDesktop())
	             ? 40
	             : 20;
	height_ = 20;
	init();
}

// Java: @Override protected void onClick() (:42-49)
void ExitButton::onClick() {
	// The `instanceof TitleScene` stand-in is documented in ExitButton.h.
	if (!scenes::PixelScene::inGameScene) {
		if (watabou::noosa::Game::instance != nullptr) {
			watabou::noosa::Game::instance->finish();
		}
	} else {
		ShatteredPixelDungeon::switchNoFade(&scenes::TitleScene::createScene);
	}
}

// Java: @Override public GameAction keyAction() (:51-54)
watabou::input::GameAction ExitButton::keyAction() {
	return watabou::input::GameAction::back();
}

// Java: @Override protected String hoverText() (:56-59)
std::string ExitButton::hoverText() {
	// TODO: Messages.titleCase(Messages.get(WndKeyBindings.class, "back")) --
	// WndKeyBindings is not ported.
	return std::string();
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
