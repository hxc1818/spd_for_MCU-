// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.ui.ExitButton.
// See ExitButton.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ExitButton.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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

namespace {

// Java: Messages.get(WndKeyBindings.class, "back"). WndKeyBindings is ported;
// only its Messages chain is needed here.
const messages::MessageClass WND_KEY_BINDINGS = {
    "com.shatteredpixel.shatteredpixeldungeon.windows.WndKeyBindings", nullptr};

}  // namespace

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
	// Java: if (Game.scene() instanceof TitleScene) Game.instance.finish();
	//       else ShatteredPixelDungeon.switchNoFade(TitleScene.class).
	//
	// Scene has no RTTI and no type tag, and PixelScene::inGameScene is false
	// in every menu scene, not just TitleScene -- quitting on it would quit
	// from About/Journal/Rankings/.... Until scenes/ gains a kind tag, return
	// to the title from every live scene (the non-title branch) and only quit
	// when there is no scene at all.
	if (watabou::noosa::Game::scene() == nullptr) {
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
	return messages::Messages::titleCase(
	    messages::Messages::get(&WND_KEY_BINDINGS, "back")).str();
}

}  // namespace ui
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
