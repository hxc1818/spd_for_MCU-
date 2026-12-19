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

namespace {

// The callback Game runs after the pending switch's scene create(). One
// pending switch at a time (Game keeps a single onChange pointer).
ShatteredPixelDungeon::WindowRestoreCallback& windowRestoreCallback() {
	static ShatteredPixelDungeon::WindowRestoreCallback callback;
	return callback;
}

// Java tests `scene instanceof PixelScene`; every scene in the port derives
// from PixelScene, so the downcast is exact without RTTI.
scenes::PixelScene* currentPixelScene() {
	watabou::noosa::Scene* const scene = watabou::noosa::Game::scene();
	return scene != nullptr ? static_cast<scenes::PixelScene*>(scene)
	                        : nullptr;
}

}  // namespace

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

	// Java: `scene instanceof PixelScene && size changed` -> noFade +
	// saveWindows().
	scenes::PixelScene* const scene = currentPixelScene();
	if ((width != watabou::noosa::Game::width ||
	     height != watabou::noosa::Game::height) &&
	    scene != nullptr) {
		scenes::PixelScene::noFade = true;
		scene->saveWindows();
		// Game::resize() re-creates the scene without a callback slot, so the
		// restore runs in the new scene's first update() (PixelScene.h).
		scenes::PixelScene::requestWindowRestore(scene);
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
	// Java's switchScene() override restores the saved windows after the new
	// scene's create; in C++ that hook is the switch callback's afterCreate.
	WindowRestoreCallback& restore = windowRestoreCallback();
	restore.setInner(callback);
	watabou::noosa::Game::switchScene(factory, &restore);
}

void ShatteredPixelDungeon::seamlessResetScene() {
	// Java: if (scene() instanceof PixelScene) { ((PixelScene) scene()).saveWindows();
	//       switchNoFade(sceneClass); } else resetScene();
	scenes::PixelScene* const scene = currentPixelScene();
	if (scene != nullptr) {
		scenes::PixelScene::noFade = true;
		scene->saveWindows();
		// No sceneClass field exists: Game::resetScene() re-creates the
		// current factory but drops the callback slot, so the restore runs in
		// the new scene's first update() (PixelScene::requestWindowRestore).
		scenes::PixelScene::requestWindowRestore(scene);
	}
	watabou::noosa::Game::resetScene();
}

void ShatteredPixelDungeon::WindowRestoreCallback::setInner(
    watabou::noosa::Game::SceneChangeCallback* inner) {
	inner_ = inner;
}

void ShatteredPixelDungeon::WindowRestoreCallback::beforeCreate() {
	if (inner_ != nullptr) {
		inner_->beforeCreate();
	}
}

void ShatteredPixelDungeon::WindowRestoreCallback::afterCreate() {
	if (inner_ != nullptr) {
		watabou::noosa::Game::SceneChangeCallback* const inner = inner_;
		inner_ = nullptr;
		inner->afterCreate();
	}
	// Java: if (scene instanceof PixelScene) ((PixelScene) scene).restoreWindows().
	// The bundle's own scene-kind guard decides whether anything restores.
	if (scenes::PixelScene* const scene = currentPixelScene()) {
		scene->restoreWindows();
	}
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
