// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.ShatteredPixelDungeon (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/
//   ShatteredPixelDungeon.java
//
// WHAT THIS IS: the application shell glue. Java's class extends libGDX Game
// and owns create/finish/resize/destroy plus the scene-switch helpers. The C++
// port already has that shell split in two:
//   * watabou::noosa::Game (game/com/watabou/noosa/Game.h) is the scene loop and
//     application lifecycle;
//   * GameMain (GameMain.h) is the SPD bootstrap: scene seams, a headless run,
//     and the entry point main_pc.cpp calls.
// This class is the thin glue between them, keeping the parts of the Java
// class that are meaningful in C++: the version codes, the save-version alias
// metadata (already installed by bundle_class_registry.generated.cpp) and the
// lifecycle helpers that delegate to Game / PixelScene / SPDAction.
//
// PORT NOTES
//   * There is no iOS target, so Java's DeviceCompat.isiOS() branch in
//     finish() collapses to the super.finish() path (the port records a quit
//     request on the Game).
//   * No RTTI: Java's `scene instanceof PixelScene` becomes the PixelScene
//     scene-kind flag (PixelScene::inGameScene), and every scene in the port
//     derives from PixelScene anyway. Java's switchScene() override (which
//     restores the saved windows after the new scene's create) rides on the
//     switch's SceneChangeCallback: switchNoFade() installs
//     WindowRestoreCallback, and the Game::resetScene() paths (resize(),
//     seamlessResetScene()) defer the restore to the next scene's first
//     update() (PixelScene::requestWindowRestore).
//   * updateSystemUI()/updateDisplaySize() are platform hooks; the HAL has no
//     system UI and a fixed display geometry, so they are documented no-ops.
//   * SPDAction.loadBindings() becomes SPDAction::installDefaultBindings():
//     the keybinds.dat persistence layer is not ported.
#pragma once

#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

class ShatteredPixelDungeon {
public:
	// Java (ShatteredPixelDungeon.java:36-46). Rankings from v1.2.3 and older
	// use a different score formula, so v1_2_3 is kept as a reference.
	static constexpr int v1_2_3 = 628;

	// Savegames older than v3.1.1 are no longer supported.
	static constexpr int v3_1_1 = 850;
	static constexpr int v3_2_1 = 861;  // last version for Android 4.4- / Java 8
	static constexpr int v3_2_5 = 877;
	static constexpr int v3_3_0 = 883;

	// From here on there are two version codes per public update; code-1
	// covers both.
	static constexpr int v4_0_0 = 911;

	// Java's constructor registers this Bundle alias (old name -> live class).
	// In C++ the generated class registry already does it at startup:
	//   Bundle::addAlias(SAVE_ALIAS_NEW, SAVE_ALIAS_OLD)
	// These constants keep the pair visible and testable.
	static constexpr const char* SAVE_ALIAS_NEW =
	    "com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey";
	static constexpr const char* SAVE_ALIAS_OLD =
	    "com.shatteredpixel.shatteredpixeldungeon.items.keys.SkeletonKey";

	// Java: public void create(). Loads key bindings and wires the shell.
	static void create();

	// Java: public void finish(). Asks the active Game to stop.
	static void finish();

	// Java: public void resize(int width, int height).
	static void resize(int width, int height);

	// Java: public void destroy().
	static void destroy();

	// Java: switchNoFade(Class<? extends PixelScene>)
	//       switchNoFade(Class<? extends PixelScene>, SceneChangeCallback).
	static void switchNoFade(watabou::noosa::Game::SceneFactory factory);
	static void switchNoFade(watabou::noosa::Game::SceneFactory factory,
	                         watabou::noosa::Game::SceneChangeCallback* callback);

	// Java: the switchScene() override's PixelScene branch (:106-112): after
	// the new scene's create(), call restoreWindows() on it. Game keeps the
	// callback by raw pointer until the requested switch runs, so one static
	// instance wraps the single pending switch.
	class WindowRestoreCallback
	    : public watabou::noosa::Game::SceneChangeCallback {
	public:
		void beforeCreate() override;
		void afterCreate() override;
		void setInner(watabou::noosa::Game::SceneChangeCallback* inner);

	private:
		watabou::noosa::Game::SceneChangeCallback* inner_ = nullptr;
	};

	// Java: seamlessResetScene() / seamlessResetScene(SceneChangeCallback).
	static void seamlessResetScene();

	// Java: updateSystemUI() / updateDisplaySize().
	static void updateSystemUI();
	static void updateDisplaySize();

	// Java: reportException(Exception). The port's diagnostic sink is
	// spd::javaLog().
	static void reportException(const char* message);
};

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
