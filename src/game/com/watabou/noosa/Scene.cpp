// SPD C++17 port -- com.watabou.noosa.Scene. See Scene.h.
#include "game/com/watabou/noosa/Scene.h"

#include "game/com/watabou/input/KeyBindings.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

bool Scene::KeyListener::onSignal(const spd::Ref<input::KeyEvent>& event) {
	if (Game::instance != nullptr && event && event->pressed) {
		if (input::KeyBindings::getActionForKey(*event) == input::GameAction::back()) {
			if (owner_ != nullptr) owner_->onBackPressed();
		}
	}
	return false;
}

Scene::~Scene() {
	if (keyListener_) {
		input::KeyEvent::removeKeyListener(keyListener_);
		keyListener_ = nullptr;
	}
}

void Scene::create() {
	keyListener_ = spd::makeRef<KeyListener>(this);
	input::KeyEvent::addKeyListener(keyListener_);
}

void Scene::destroy() {
	if (keyListener_) {
		input::KeyEvent::removeKeyListener(keyListener_);
		keyListener_ = nullptr;
	}
	Group::destroy();
}

void Scene::update() {
	Group::update();
}

void Scene::onPause() {}

void Scene::onResume() {}

Camera* Scene::camera() {
	return Camera::main.get();
}

void Scene::onBackPressed() {
	if (Game::instance != nullptr) {
		Game::instance->finish();
	}
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
