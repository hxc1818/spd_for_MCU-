// SPD C++17 port -- com.watabou.noosa.Game (SPN v4.0.3)
//
// Faithful port of the parts that are platform-independent:
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/Game.java
//
// Frame order is the load-bearing part and is copied literally:
//
//   render():  clear -> draw() -> step()
//   step():    handle a requested scene switch -> update()
//   update():  elapsed = min(0.2, delta) * timeScale; timeTotal += elapsed;
//              process input; Music.update; poll the HAL music completion
//              (Music.onTrackCompleted); Sample.update;
//              scene.update(); Camera.updateAll();
//   and the frame is presented to the HAL after step(), matching libGDX's
//   buffer swap after render() returns.
//
// Note that DRAW happens BEFORE UPDATE, so the first frame draws the previous
// state (Java relies on this too). The scene switch itself happens inside
// step(), after the draw, and calls Camera.reset() + old.destroy() +
// new.create().
//
// Java selects the next scene with reflection (Class<? extends Scene>). C++
// has no reflection, so the port uses a factory function pointer:
//     using SceneFactory = spd::Ref<Scene> (*)();
// This is the same "construct a fresh scene" contract without RTTI.
//
// The SDL/libGDX application shell (create/resize/pause/resume) is replaced by
// explicit methods; main_pc.cpp or a test drives them.
#pragma once

#include <cstdint>
#include <memory>

#include "compat/compat.h"
#include "game/com/watabou/input/InputHandler.h"
#include "game/com/watabou/noosa/Renderer.h"
#include "game/com/watabou/noosa/Scene.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Game {
public:
	using SceneFactory = spd::Ref<Scene> (*)();

	class SceneChangeCallback {
	public:
		virtual ~SceneChangeCallback() = default;
		virtual void beforeCreate() = 0;
		virtual void afterCreate() = 0;
	};

	// Java statics. `instance` is the single active Game (the Java code also
	// assumes one).
	inline static Game* instance = nullptr;
	inline static int width = 0;
	inline static int height = 0;
	inline static float density = 1.0f;
	inline static float timeScale = 1.0f;
	inline static float elapsed = 0.0f;
	inline static float timeTotal = 0.0f;
	inline static int64_t realTime = 0;
	inline static spd::Ref<input::InputHandler> inputHandler;

	Game(SceneFactory sceneFactory, int width, int height);
	~Game();

	void create();
	void resize(int w, int h);
	void render();
	void pause();
	void resume();
	void finish();
	void destroy();

	static void resetScene();
	static void switchScene(SceneFactory c);
	static void switchScene(SceneFactory c, SceneChangeCallback* callback);
	static Scene* scene();
	// Port-only: the factory that created (or will create) the current scene,
	// or nullptr before the first switch. The -fno-rtti scene-kind test: a
	// caller compares it with a scene class's createScene entry point
	// (ExitButton uses it for Java's `Game.scene() instanceof TitleScene`).
	static SceneFactory currentSceneFactory();
	static bool switchingScene();
	static Renderer* renderer();

	// Deterministic frame delta, replacing Gdx.graphics.getDeltaTime().
	void setFrameDelta(float dt) { frameDelta_ = dt; }
	float frameDelta() const { return frameDelta_; }

	bool finished() const { return finished_; }
	bool quitRequested() const { return quitRequested_; }
	void setQuitRequested(bool value) { quitRequested_ = value; }

protected:
	void step();
	void draw();
	void update();
	void switchSceneNow();

private:
	SceneFactory sceneFactory_ = nullptr;
	spd::Ref<Scene> scene_;
	spd::Ref<Scene> requestedScene_;
	bool requestedReset_ = true;
	SceneChangeCallback* onChange_ = nullptr;
	std::unique_ptr<Renderer> renderer_;
	float frameDelta_ = 1.0f / 60.0f;
	bool finished_ = false;
	bool quitRequested_ = false;
	bool justResumed_ = false;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
