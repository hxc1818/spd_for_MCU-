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
	// -fno-rtti: Game::currentSceneFactory() is the scene-kind tag (the factory
	// that created the live scene), so comparing it with TitleScene's entry
	// point is exactly Java's instanceof. With no scene at all, quitting keeps
	// the old no-scene behaviour.
	const bool onTitleScene =
	    watabou::noosa::Game::currentSceneFactory() ==
	    &scenes::TitleScene::createScene;
	if (watabou::noosa::Game::scene() == nullptr || onTitleScene) {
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
