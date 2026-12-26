// SPD-MCU -- Playable Shell bootstrap, implementation. GameMain.h owns the
// scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/GameMain.h"

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "compat/Bundle.h"
#include "debug/Replay.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDAction.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/HeroSelectScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/StartScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/TitleScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/NoosaScript.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/FileUtils.h"
#include "game/com/watabou/utils/GameSettings.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

void GameMain::wireDefaultScenes() {
	scenes::TitleScene::setPlaySceneFactory(&GameMain::startPlayableDemoScene);
	scenes::GameScene::setFallbackSceneFactory(&scenes::TitleScene::createScene);
}

// Java: TitleScene PLAY -> HeroSelectScene/StartScene -> InterlevelScene
// (DESCEND) -> Dungeon.init() + Dungeon.newLevel() + Dungeon.switchLevel().
// Every screen in that chain and GamesInProgress (save slots) are unported, so
// PLAY goes straight to the headless composition in Dungeon::newGame().
spd::Ref<watabou::noosa::Scene> GameMain::startPlayableDemoScene() {
	Dungeon::newGame();
	return scenes::GameScene::createScene();
}

void GameMain::resetDemoState() {
	// Java has no equivalent: it relies on GC and on Dungeon.init()
	// overwriting the statics. The shell needs an explicit reset for
	// re-entering a run deterministically.
	Dungeon::resetRun();
	scenes::TitleScene::setPlaySceneFactory(nullptr);
	scenes::GameScene::setFallbackSceneFactory(nullptr);
	scenes::HeroSelectScene::setStartSceneFactory(nullptr);
}

int GameMain::runHeadlessFrames(int maxFrames, int w, int h) {
	if (scenes::TitleScene::playSceneFactory() == nullptr) {
		wireDefaultScenes();
	}

	watabou::noosa::Game game(&scenes::TitleScene::createScene, w, h);
	game.create();

	// A replay script owns the input timeline: it defines the run length. The
	// loop runs to its last stamped frame plus a margin for the game to process
	// it, an explicit --frames can ask for more, and a script that closes the
	// game still ends early through the quit check below. The unbounded
	// default (INT_MAX on a windowed backend) is clamped to the script end so
	// an automated replay terminates on its own.
	constexpr int kReplayMarginFrames = 5;
	if (spd::debug::Replay::active()) {
		const int replayEnd =
		    spd::debug::Replay::lastFrame() + kReplayMarginFrames;
		if (maxFrames == INT_MAX || maxFrames < replayEnd) {
			maxFrames = replayEnd;
		}
	}

	const bool realTimeLoop =
	    !spd::debug::Replay::active() && maxFrames == INT_MAX &&
	    std::strcmp(hal_backend_name(), "stub") != 0;
	uint64_t prevMs = realTimeLoop ? hal_time_ms() : 0u;

	int rendered = 0;
	while (rendered < maxFrames) {
		if (realTimeLoop) {
			const uint64_t nowMs = hal_time_ms();
			if (rendered == 0) {
				game.setFrameDelta(1.0f / 60.0f);
			} else {
				const uint64_t diffMs =
				    (nowMs >= prevMs) ? (nowMs - prevMs) : 0u;
				float dt = static_cast<float>(diffMs) / 1000.0f;
				if (dt < 0.001f) dt = 0.001f;
				if (dt > 0.2f) dt = 0.2f;
				game.setFrameDelta(dt);
			}
			prevMs = nowMs;
		}
		// Inject this frame's scripted input before the game's update runs, and
		// run end-of-frame captures after it was drawn (Replay.h).
		spd::debug::Replay::onFrameStart(rendered);
		game.render();
		spd::debug::Replay::onFrameEnd(rendered);
		++rendered;
		if (game.quitRequested() || game.finished()) {
			break;
		}
	}

	game.destroy();
	return rendered;
}

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

extern "C" int spd_game_main(int argc, char** argv) {
	using spd::game::com::shatteredpixel::shatteredpixeldungeon::GameMain;

	bool framesSpecified = false;
	int frameCap = 0;
	for (int i = 1; i < argc; ++i) {
		if (std::strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
			char* end = nullptr;
			const long parsed = std::strtol(argv[i + 1], &end, 10);
			if (end != argv[i + 1] && parsed > 0 && parsed <= INT_MAX) {
				frameCap = static_cast<int>(parsed);
				framesSpecified = true;
			}
			++i;
		}
	}

	if (hal_init_all(HAL_DISPLAY_W, HAL_DISPLAY_H) != HAL_OK) {
		std::fprintf(stderr, "[spd_game_main] hal_init_all failed\n");
		return 1;
	}

	// Java's launchers set the save-file root before the game starts
	// (DesktopLauncher: FileUtils.setDefaultFileProperties(baseFileType,
	// basePath); Android/iOS use Local). This port's HAL has ONE file
	// namespace -- relative paths live under its writable root -- so the
	// libGDX root type is informational and the base path is empty.
	spd::game::com::watabou::utils::FileUtils::setDefaultFileProperties(
	    spd::game::com::watabou::utils::FileUtils::FileType::Local,
	    spd::String(""));

	// Boot: load persisted preferences and apply audio/brightness state before
	// creating the first scene.
	spd::game::com::watabou::utils::GameSettings::load();
	{
		using spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDSettings;
		SPDSettings::music(SPDSettings::music());
		SPDSettings::musicVol(SPDSettings::musicVol());
		SPDSettings::soundFx(SPDSettings::soundFx());
		SPDSettings::SFXVol(SPDSettings::SFXVol());
		spd::game::com::watabou::noosa::NoosaScript::brightness(
		    1.0f /
		    (1.0f - static_cast<float>(SPDSettings::brightness()) / 10.0f));
	}

	// Boot: make the HAL-backed loader (asset_manifest -> HAL files -> PNG
	// decode) the process-wide BitmapCache source. This is one function-
	// pointer assignment, nothing is allocated and nothing runs per frame;
	// every texture and the pixel font then load through the same path.
	spd::game::com::watabou::utils::BitmapCache::installHalAssetLoader();

	// Boot: resolve the item sheets (sprites/items.png + sprites/item_icons.png)
	// through the same loader, so ItemSprite and the item-icon film use real
	// art. Headless-safe: without staged assets both stay unset and the sprite
	// simply draws nothing, exactly like Image with a null texture.
	spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::
	    ItemSpriteSheet::initFromAssets();

	int maxFrames = 0;
	if (framesSpecified) {
		maxFrames = frameCap;
	} else if (std::strcmp(hal_backend_name(), "stub") == 0) {
		// Headless stub: one frame is enough to prove the shell boots, and
		// guarantees the loop terminates without a display.
		maxFrames = 1;
	} else {
		maxFrames = INT_MAX;  // run until the backend asks to quit
	}

	// Boot: load persisted HAL -> SPDAction key bindings (falling back to
	// defaults when keybinds.dat is missing or invalid).
	spd::game::com::shatteredpixel::shatteredpixeldungeon::SPDAction::
	    loadBindings();

	// Boot: pull bundle_class_registry.generated.cpp (all 820 Bundlable
	// ClassAnchor TUs and Bundle save aliases) into the link so Generator and
	// save/load never miss unreferenced classes.
	(void)spd::registeredClassCount();

	spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::
	    TitleScene::setPlaySceneFactory(
	        &spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::
	            StartScene::createScene);
	spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::
	    GameScene::setFallbackSceneFactory(
	        &spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::
	            TitleScene::createScene);
	spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::
	    HeroSelectScene::setStartSceneFactory(
	        &spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::
	            InterlevelScene::createScene);

	GameMain::runHeadlessFrames(maxFrames, HAL_DISPLAY_W, HAL_DISPLAY_H);

	hal_shutdown_all();
	GameMain::resetDemoState();
	return 0;
}
