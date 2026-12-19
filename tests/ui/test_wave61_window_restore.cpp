// Wave 61 lane A: window save/restore wiring.
//
// WHAT THIS PINS
//  1. Every zero-arg window registers its Java binary name with
//     SPD_REGISTER_WINDOW: a second registration under the same name is
//     refused. Referencing the class here also anchors its translation unit
//     into the static link, so the registration really runs.
//  2. The switchNoFade() path: a window created through the factory is saved by
//     one scene and restored as a FRESH instance in the next scene of the same
//     kind (ShatteredPixelDungeon::WindowRestoreCallback runs it in
//     afterCreate, Java's switchScene() override).
//  3. seamlessResetScene(): Game::resetScene() has no callback slot, so the
//     restore is deferred to the next scene's first update() and still runs.
//  4. resize(): the size change saves the windows and the re-created scene
//     restores them (same deferred path).
//  5. The scene-kind guard: a bundle saved under a different scene-kind token
//     restores nothing and is cleared.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_wave60_ui_tails.cpp.

#include <cstdio>

#include "hal/hal.h"
#include "hal_stub.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/ShatteredPixelDungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Window.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndAndroidLocalBackupRestore.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndDailies.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndEnchantSelect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGame.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndGlyphSelect.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndHero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndJournal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphChoose.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndMetamorphReplace.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndScoreBreakdown.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndSupportPrompt.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTabbed.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndVictoryCongrats.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Gizmo.h"
#include "game/com/watabou/noosa/Scene.h"

namespace spdn = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace noosa = spd::game::com::watabou::noosa;
namespace windows = spdn::windows;
namespace ui = spdn::ui;
using spdn::scenes::PixelScene;

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void step(const char* what) {
	std::printf("[wave61a] %s\n", what);
	std::fflush(stdout);
}

int finish() {
	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave61 window restore: all %d checks passed\n", g_checks);
	return 0;
}

// A PixelScene whose create() leaves the scene-kind token at `inGame`.
class RestoreScene : public PixelScene {
public:
	explicit RestoreScene(bool inGame) : inGame_(inGame) {}

	void create() override {
		PixelScene::create();
		inGameScene = inGame_;
	}

private:
	bool inGame_;
};

bool g_factoryInGame = true;
spd::Ref<PixelScene> g_lastScene;
int g_sceneCount = 0;

spd::Ref<noosa::Scene> sceneFactory() {
	g_lastScene = spd::makeRef<RestoreScene>(g_factoryInGame);
	++g_sceneCount;
	return g_lastScene;
}

PixelScene* currentScene() {
	return static_cast<PixelScene*>(noosa::Game::scene());
}

int windowCount(noosa::Scene* scene) {
	int count = 0;
	if (scene == nullptr) return 0;
	for (int i = 0; i < scene->length; ++i) {
		const spd::Ref<noosa::Gizmo> member = scene->get(i);
		if (member != nullptr && ui::Window::isWindow(member.get())) {
			++count;
		}
	}
	return count;
}

// The top member: addToFront fills trailing holes, so length-1 may be null.
spd::Ref<noosa::Gizmo> topMember(noosa::Scene* scene) {
	if (scene == nullptr) return nullptr;
	for (int i = scene->length - 1; i >= 0; --i) {
		const spd::Ref<noosa::Gizmo> member = scene->get(i);
		if (member != nullptr) return member;
	}
	return nullptr;
}

// Detaches and destroys every Window in a scene, so each sub-test starts from
// an empty scene (erase() transfers the owning Ref to us; dropping it runs the
// window destructor and its listener cleanup).
void clearWindows(noosa::Scene* scene) {
	if (scene == nullptr) return;
	for (int i = scene->length - 1; i >= 0; --i) {
		const spd::Ref<noosa::Gizmo> member = scene->get(i);
		if (member != nullptr && ui::Window::isWindow(member.get())) {
			scene->erase(member.get());
		}
	}
}

// A second registration under the same Java name is refused, so the window's
// own translation unit (anchored by this reference) registered it.
template <class T>
void checkRegistered(const char* label) {
	++g_checks;
	if (PixelScene::registerWindowType<T>(T::JAVA_NAME)) {
		std::fprintf(stderr, "FAIL: %s is not registered\n", label);
		++g_failures;
	}
}

// ---------------------------------------------------------------------------
// 1. Every zero-arg window is registered.
// ---------------------------------------------------------------------------
void testRegistrations() {
	step("registrations: the zero-arg windows");

	checkRegistered<windows::WndGame>("WndGame");
	checkRegistered<windows::WndHero>("WndHero");
	checkRegistered<windows::WndJournal>("WndJournal");
	checkRegistered<windows::WndSettings>("WndSettings");
	checkRegistered<windows::WndTabbed>("WndTabbed");
	checkRegistered<windows::WndDailies>("WndDailies");
	checkRegistered<windows::WndScoreBreakdown>("WndScoreBreakdown");
	checkRegistered<windows::WndSupportPrompt>("WndSupportPrompt");
	checkRegistered<windows::WndVictoryCongrats>("WndVictoryCongrats");
	checkRegistered<windows::WndEnchantSelect>("WndEnchantSelect");
	checkRegistered<windows::WndConfirmCancel>("WndConfirmCancel");
	checkRegistered<windows::WndGlyphSelect>("WndGlyphSelect");
	checkRegistered<windows::WndMetamorphChoose>("WndMetamorphChoose");
	checkRegistered<windows::WndMetamorphReplace>("WndMetamorphReplace");
	checkRegistered<windows::WndAndroidLocalBackupRestore>(
	    "WndAndroidLocalBackupRestore");

	check(PixelScene::makeRestorableWindow("unregistered.Window") == nullptr,
	      "an unregistered name builds nothing");
}

// ---------------------------------------------------------------------------
// 2. switchNoFade(): the afterCreate callback restores the saved window.
// ---------------------------------------------------------------------------
void testSwitchNoFadeRestore(noosa::Game& game) {
	step("switchNoFade: restore in afterCreate");

	PixelScene* const scene = currentScene();
	check(scene != nullptr, "the first scene is active");
	if (scene == nullptr) return;
	clearWindows(scene);

	const spd::Ref<ui::Window> opened =
	    PixelScene::makeRestorableWindow(windows::WndTabbed::JAVA_NAME);
	check(opened != nullptr, "the WndTabbed factory built a window");
	if (opened == nullptr) return;
	scene->add(opened);
	scene->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "saveWindows saved the factory-created window");
	ui::Window* const oldWindow = opened.get();

	spdn::ShatteredPixelDungeon::switchNoFade(&sceneFactory);
	game.render();

	PixelScene* const next = currentScene();
	check(next != nullptr && next != scene, "a fresh scene was created");
	if (next == nullptr) return;
	checkEq(windowCount(next), 1, "the window was restored in the new scene");
	check(topMember(next).get() != oldWindow,
	      "the restored window is a fresh instance (same factory class)");
	check(ui::Window::isWindow(topMember(next).get()),
	      "the restored member is a Window");
	checkEq(PixelScene::savedWindowCount(), 0, "the bundle is cleared");
}

// ---------------------------------------------------------------------------
// 3. seamlessResetScene(): the deferred restore runs in the next update().
// ---------------------------------------------------------------------------
void testSeamlessResetRestore(noosa::Game& game) {
	step("seamlessResetScene: deferred restore");

	PixelScene* const scene = currentScene();
	const spd::Ref<ui::Window> opened =
	    PixelScene::makeRestorableWindow(windows::WndTabbed::JAVA_NAME);
	check(opened != nullptr, "the factory built the second window");
	if (opened == nullptr || scene == nullptr) return;
	clearWindows(scene);
	scene->add(opened);

	// seamlessResetScene() saves the windows itself (Java's
	// `((PixelScene) scene()).saveWindows()`).
	spdn::ShatteredPixelDungeon::seamlessResetScene();
	checkEq(PixelScene::savedWindowCount(), 1,
	        "seamlessResetScene saved the window bundle");

	game.render();
	PixelScene* const next = currentScene();
	check(next != nullptr && next != scene, "the scene was re-created");
	if (next == nullptr) return;
	checkEq(windowCount(next), 1,
	        "the deferred restore ran in the new scene's update()");
	checkEq(PixelScene::savedWindowCount(), 0,
	        "the deferred bundle is cleared");
}

// ---------------------------------------------------------------------------
// 4. resize(): save on the size change, restore in the re-created scene.
// ---------------------------------------------------------------------------
void testResizeRestore(noosa::Game& game) {
	step("resize: save and restore");

	PixelScene* const scene = currentScene();
	const spd::Ref<ui::Window> opened =
	    PixelScene::makeRestorableWindow(windows::WndTabbed::JAVA_NAME);
	check(opened != nullptr, "the factory built the third window");
	if (opened == nullptr || scene == nullptr) return;
	clearWindows(scene);
	scene->add(opened);

	spdn::ShatteredPixelDungeon::resize(481, 320);
	checkEq(noosa::Game::width, 481, "resize changed the game width");
	checkEq(PixelScene::savedWindowCount(), 1,
	        "resize saved the window bundle");
	// Back to the HAL display size before anything renders.
	spdn::ShatteredPixelDungeon::resize(480, 320);
	checkEq(noosa::Game::width, 480, "resize restored the game width");

	game.render();
	PixelScene* const next = currentScene();
	check(next != nullptr && next != scene, "the scene was re-created");
	if (next == nullptr) return;
	checkEq(windowCount(next), 1, "the resize restore ran in the new scene");
}

// ---------------------------------------------------------------------------
// 5. The scene-kind guard.
// ---------------------------------------------------------------------------
void testSceneKindGuard(noosa::Game& game) {
	step("scene-kind guard: a mismatched bundle restores nothing");

	PixelScene* const scene = currentScene();
	const spd::Ref<ui::Window> opened =
	    PixelScene::makeRestorableWindow(windows::WndTabbed::JAVA_NAME);
	check(opened != nullptr, "the factory built the fourth window");
	if (opened == nullptr || scene == nullptr) return;
	clearWindows(scene);
	scene->add(opened);
	scene->saveWindows();
	checkEq(PixelScene::savedWindowCount(), 1, "the bundle is saved");

	// No RTTI: the scene-kind token stands in for getClass(); a save from an
	// in-game scene must not restore into a menu scene.
	g_factoryInGame = false;
	spdn::ShatteredPixelDungeon::switchNoFade(&sceneFactory);
	game.render();
	g_factoryInGame = true;

	PixelScene* const next = currentScene();
	check(next != nullptr && next != scene, "a fresh scene was created");
	if (next == nullptr) return;
	checkEq(windowCount(next), 0,
	        "a different scene kind restores nothing");
	checkEq(PixelScene::savedWindowCount(), 0,
	        "the mismatched bundle is cleared");
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "display init failed\n");
		return 1;
	}

	noosa::Game game(&sceneFactory, 480, 320);
	game.create();
	game.setFrameDelta(1.0f / 60.0f);
	game.render();
	check(g_sceneCount == 1, "the initial scene was created");
	check(noosa::Game::scene() != nullptr, "the initial scene is active");

	testRegistrations();
	testSwitchNoFadeRestore(game);
	testSeamlessResetRestore(game);
	testResizeRestore(game);
	testSceneKindGuard(game);

	step("cleanup: destroy");
	game.destroy();
	g_lastScene = nullptr;

	return finish();
}
