// SPD C++17 port -- com.watabou.noosa.Gizmo. See Gizmo.h.
#include "game/com/watabou/noosa/Gizmo.h"

#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Group.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

void Gizmo::destroy() {
	parent = nullptr;
}

void Gizmo::update() {}

void Gizmo::draw() {}

void Gizmo::kill() {
	alive = false;
	exists = false;
}

void Gizmo::revive() {
	alive = true;
	exists = true;
}

Camera* Gizmo::camera() {
	if (camera_ != nullptr) {
		return camera_;
	} else if (parent != nullptr) {
		return camera_ = parent->camera();
	} else {
		return nullptr;
	}
}

bool Gizmo::isVisible() {
	if (parent == nullptr) {
		return visible;
	} else {
		return visible && parent->isVisible();
	}
}

bool Gizmo::isActive() {
	if (parent == nullptr) {
		return active;
	} else {
		return active && parent->isActive();
	}
}

void Gizmo::killAndErase() {
	kill();
	if (parent != nullptr) {
		parent->erase(this);
	}
}

void Gizmo::remove() {
	if (parent != nullptr) {
		parent->remove(this);
	}
}

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
