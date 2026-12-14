// SPD-MCU -- Playable Shell bootstrap.
//
// This is the C++ replacement for the Android/desktop application shell of
// Shattered Pixel Dungeon: it wires the title scene to an in-game scene, starts
// a deterministic headless run through Dungeon::newGame(), and drives a
// headless frame loop. The real entry point (spd_game_main) lives here too, so
// main_pc.cpp can stay a thin platform bootstrap.
//
// PORT NOTES
//   * The scene graph is entered through Game::SceneFactory function pointers
//     (C++ has no reflection), so wireDefaultScenes() installs the two seams
//     TitleScene and GameScene expose.
//   * The interactive Java screens between the title and a run (HeroSelectScene,
//     StartScene/save slots, InterlevelScene) and the concrete SewerLevel are
//     unported; Dungeon::newGame() composes their representable headless core.
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Scene.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

class GameMain {
public:
	// Installs the default scene seams:
	//   TitleScene PLAY  -> startPlayableDemoScene
	//   GameScene  BACK  -> TitleScene::createScene
	static void wireDefaultScenes();

	// Starts a fresh headless run through Dungeon::newGame() and returns a
	// fresh GameScene. Used as TitleScene's play-scene factory. (The name is
	// the playable-shell seam the scene tests pin; it now starts a real run.)
	static spd::Ref<watabou::noosa::Scene> startPlayableDemoScene();

	// Drops the run world state (Dungeon::resetRun) and the scene factory
	// seams. Idempotent.
	static void resetDemoState();

	// Drives up to maxFrames frames of a headless Game, starting on the title
	// scene. Stops early when the game requests a quit or finishes. Returns the
	// number of frames actually rendered.
	static int runHeadlessFrames(int maxFrames, int w = HAL_DISPLAY_W,
	                            int h = HAL_DISPLAY_H);
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

// The game-layer entry point main_pc.cpp hands over to. C linkage so the
// platform bootstrap can declare it without knowing the SPD namespaces.
extern "C" int spd_game_main(int argc, char** argv);
