// SPD C++17 port -- com.watabou.noosa.Game. See Game.h.
#include "game/com/watabou/noosa/Game.h"

#include <algorithm>
#include <chrono>

#include "hal/hal.h"
#include "game/com/watabou/noosa/Audio.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/input/PointerEvent.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

Game::Game(SceneFactory sceneFactory, int w, int h)
    : sceneFactory_(sceneFactory) {
	instance = this;
	width = w;
	height = h;
}

Game::~Game() {
	destroy();
	if (instance == this) {
		instance = nullptr;
	}
}

void Game::create() {
	// Java: inputHandler = new InputHandler( Gdx.input );
	inputHandler = spd::makeRef<input::InputHandler>();
	// Java refreshes texture/vertex caches here; the software renderer owns
	// its framebuffer instead.
	if (!renderer_) {
		renderer_.reset(new Renderer(width, height));
	}
}

void Game::resize(int w, int h) {
	if (w == 0 || h == 0) {
		return;
	}

	if (w != width || h != height) {
		width = w;
		height = h;
		if (renderer_) renderer_->resize(w, h);
		resetScene();
	}
}

void Game::render() {
	// Java: the first frame after resume is skipped on Android because the GL
	// context may have been lost. The software renderer has no context to
	// lose, so the flag is simply consumed.
	justResumed_ = false;

	if (renderer_) {
		renderer_->clear(0);
	}
	draw();
	step();
	// libGDX swaps buffers after render() returns; present last so the HAL
	// commit happens after update(), like the real frame boundary.
	if (renderer_) {
		renderer_->present();
	}
}

void Game::pause() {
	if (scene_) {
		scene_->onPause();
	}
}

void Game::resume() {
	// Faithful to Java: resume() only flags the next frame. Android's shell
	// calls Scene.onResume(); this port exposes it for the entry point.
	justResumed_ = true;
}

void Game::finish() {
	// Java: Gdx.app.exit(). The port records the request; the entry point's
	// loop decides when to stop.
	finished_ = true;
}

void Game::destroy() {
	if (scene_) {
		scene_->destroy();
		scene_ = nullptr;
	}
	requestedScene_ = nullptr;
	sceneFactory_ = nullptr;

	Music::instance().reset();
	Sample::instance().reset();

	if (renderer_) {
		renderer_.reset();
	}
}

void Game::resetScene() {
	if (instance != nullptr) {
		switchScene(instance->sceneFactory_);
	}
}

void Game::switchScene(SceneFactory c) {
	switchScene(c, nullptr);
}

void Game::switchScene(SceneFactory c, SceneChangeCallback* callback) {
	if (instance == nullptr) return;
	instance->sceneFactory_ = c;
	instance->requestedReset_ = true;
	instance->onChange_ = callback;
}

Scene* Game::scene() {
	if (instance == nullptr) return nullptr;
	return instance->scene_.get();
}

Game::SceneFactory Game::currentSceneFactory() {
	if (instance == nullptr) return nullptr;
	return instance->sceneFactory_;
}

bool Game::switchingScene() {
	if (instance == nullptr) return false;
	return instance->requestedReset_;
}

Renderer* Game::renderer() {
	if (instance == nullptr) return nullptr;
	return instance->renderer_.get();
}

void Game::step() {
	if (requestedReset_) {
		requestedReset_ = false;
		requestedScene_ = sceneFactory_ ? sceneFactory_() : nullptr;
		if (requestedScene_) {
			switchSceneNow();
		}
	}

	update();
}

void Game::draw() {
	if (scene_) scene_->draw();
}

void Game::update() {
	// Java: game will not process more than 200ms of graphics time per frame.
	const float frameDelta = std::min(0.2f, frameDelta_);
	elapsed = timeScale * frameDelta;
	timeTotal += elapsed;

	const int64_t wallMs =
	    std::chrono::duration_cast<std::chrono::milliseconds>(
	        std::chrono::system_clock::now().time_since_epoch())
	        .count();
	realTime = wallMs > 1000000000000LL
	               ? wallMs
	               : static_cast<int64_t>(hal_time_ms());

	if (inputHandler) {
		// Port bridge: libGDX delivers events asynchronously; the HAL is
		// polled once per frame instead, before dispatching.
		inputHandler->pollHal();
		quitRequested_ = inputHandler->quitRequested();
		inputHandler->processAllEvents();
	}

	Music::instance().update();
	// Java advances its playlist from libGDX's OnCompletionListener. The HAL
	// reports the end of a non-looping music stream through a one-shot query,
	// so poll it here, on the same frame boundary as the rest of the update.
	if (hal_audio_music_completed()) {
		Music::instance().onTrackCompleted();
	}
	Sample::instance().update();

	if (scene_) scene_->update();
	Camera::updateAll();
}

void Game::switchSceneNow() {
	Camera::reset();

	if (scene_) {
		scene_->destroy();
		scene_ = nullptr;
	}

	scene_ = requestedScene_;
	requestedScene_ = nullptr;

	if (onChange_ != nullptr) onChange_->beforeCreate();
	scene_->create();
	if (onChange_ != nullptr) onChange_->afterCreate();
	onChange_ = nullptr;

	elapsed = 0.0f;
	timeScale = 1.0f;
	timeTotal = 0.0f;
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
