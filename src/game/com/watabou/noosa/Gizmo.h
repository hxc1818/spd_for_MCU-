// SPD C++17 port -- com.watabou.noosa.Gizmo (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/Gizmo.java
//
// Gizmo is the base of everything that lives in a Group: it owns the four
// lifetime flags (exists / alive / active / visible) and the parent link.
//
// Field/method name note: Java happily has BOTH `public Camera camera` and
// `public Camera camera()`. C++ does not allow a data member and a member
// function with the same name, so the field is private (`camera_`) and the
// method keeps Java's name `camera()`.
//
// Ownership: a Group owns its members through spd::Ref<Gizmo> (see Group.h);
// `parent` is a non-owning back-pointer, exactly like Java's reference without
// the GC cycle.
#pragma once

#include "compat/compat.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Camera;
class Group;

class Gizmo {
public:
	Gizmo() = default;
	virtual ~Gizmo() = default;

	// Java: public boolean exists, alive, active, visible;
	bool exists = true;
	bool alive = true;
	bool active = true;
	bool visible = true;

	// Java: public Group parent;
	Group* parent = nullptr;

	// Java: public Camera camera;
	Camera* camera_ = nullptr;

	// Java: public void destroy() { parent = null; }
	virtual void destroy();

	// Java: public void update() {}
	virtual void update();

	// Java: public void draw() {}
	virtual void draw();

	// Java: public void kill() { alive = false; exists = false; }
	// Virtual because Group overrides it (Java methods are virtual by default).
	virtual void kill();

	// Java: public void revive() { alive = true; exists = true; }
	// Virtual because Emitter (and sprites.ItemSprite) override it, exactly
	// like every Java method.
	virtual void revive();

	// Java: public Camera camera()
	// Caches the parent's camera in camera_ exactly like the Java version.
	virtual Camera* camera();

	// Java: public boolean isVisible()
	virtual bool isVisible();

	// Java: public boolean isActive()
	bool isActive();

	// Java: public void killAndErase()
	void killAndErase();

	// Java: public void remove()
	void remove();
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
