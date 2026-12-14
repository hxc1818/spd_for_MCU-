// SPD-MCU -- Playable Shell bootstrap.
//
// This is the C++ replacement for the Android/desktop application shell of
// Shattered Pixel Dungeon: it wires the title scene to an in-game scene, builds
// a deterministic demo dungeon, and drives a headless frame loop. The real
// entry point (spd_game_main) lives here too, so main_pc.cpp can stay a thin
// platform bootstrap.
//
// PORT NOTES
//   * The scene graph is entered through Game::SceneFactory function pointers
//     (C++ has no reflection), so wireDefaultScenes() installs the two seams
//     TitleScene and GameScene expose.
//   * The demo level is deliberately small and hand-built: the real generator
//     needs the item/mob classes that are still unported.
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

	// Builds the demo Hero/Level when they are missing and returns a fresh
	// GameScene. Used as TitleScene's play-scene factory.
	static spd::Ref<watabou::noosa::Scene> startPlayableDemoScene();

	// Clears the demo world state and the scene factory seams. Idempotent.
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
