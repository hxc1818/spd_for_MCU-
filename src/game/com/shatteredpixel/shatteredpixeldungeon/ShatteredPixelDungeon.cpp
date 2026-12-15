// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ShatteredPixelDungeon.
// See ShatteredPixelDungeon.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/GameMain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

void ShatteredPixelDungeon::create() {
	// Java: super.create(); updateSystemUI(); SPDAction.loadBindings();
	// then Music/Sample enable+volume from SPDSettings and Sounds.all.
	updateSystemUI();
	SPDAction::installDefaultBindings();
	GameMain::wireDefaultScenes();
	// Music/Sample settings and the sound loader are unported: SPDSettings.h
	// is the quickslotWaterskin seam only, and hal_init_all() owns the HAL
	// audio group.
}

void ShatteredPixelDungeon::finish() {
	// Java: if (!DeviceCompat.isiOS()) super.finish(); else switchScene(Title).
	// There is no iOS target in the port, so only the super path remains.
	if (watabou::noosa::Game::instance != nullptr) {
		watabou::noosa::Game::instance->finish();
	}
}

void ShatteredPixelDungeon::resize(int width, int height) {
	if (width == 0 || height == 0) {
		return;
	}

	// Java: `scene instanceof PixelScene && size changed` -> saveWindows().
	// No RTTI: the PixelScene scene-kind flag stands in for instanceof, and
	// saveWindows() is not ported, so only the no-fade flag is set.
	if (scenes::PixelScene::inGameScene &&
	    (width != watabou::noosa::Game::width ||
	     height != watabou::noosa::Game::height)) {
		scenes::PixelScene::noFade = true;
	}

	if (watabou::noosa::Game::instance != nullptr) {
		watabou::noosa::Game::instance->resize(width, height);
	}

	updateDisplaySize();
}

void ShatteredPixelDungeon::destroy() {
	if (watabou::noosa::Game::instance != nullptr) {
		watabou::noosa::Game::instance->destroy();
	}
	// Java also calls GameScene.endActorThread(); the port has no actor thread.
}

void ShatteredPixelDungeon::switchNoFade(
    watabou::noosa::Game::SceneFactory factory) {
	switchNoFade(factory, nullptr);
}

void ShatteredPixelDungeon::switchNoFade(
    watabou::noosa::Game::SceneFactory factory,
    watabou::noosa::Game::SceneChangeCallback* callback) {
	scenes::PixelScene::noFade = true;
	watabou::noosa::Game::switchScene(factory, callback);
}

void ShatteredPixelDungeon::seamlessResetScene() {
	// Java: if (scene() instanceof PixelScene) { saveWindows();
	// switchNoFade(sceneClass); } else resetScene();
	// saveWindows() is not ported and there is no RTTI; the scene-kind flag
	// stands in for instanceof and Game keeps the current scene factory.
	if (scenes::PixelScene::inGameScene) {
		scenes::PixelScene::noFade = true;
	}
	watabou::noosa::Game::resetScene();
}

void ShatteredPixelDungeon::updateSystemUI() {
	// Java: platform.updateSystemUI(). The HAL has no system UI (no status or
	// navigation bars), so there is nothing to update.
}

void ShatteredPixelDungeon::updateDisplaySize() {
	// Java: platform.updateDisplaySize(). HAL display geometry is fixed
	// (HAL_DISPLAY_W/H); Game::resize() already resized the renderer.
}

void ShatteredPixelDungeon::reportException(const char* message) {
	// Java logs the stack trace (and shows a dialog on Android). The port's
	// non-fatal diagnostic sink is javaLog().
	spd::javaLog("%s", message != nullptr ? message : "");
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
