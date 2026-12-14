// SPD C++17 port -- com.watabou.noosa.Scene (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/Scene.java
//
// Scene is a Group that owns the game's current screen: it listens for the
// BACK key, exposes pause/resume hooks and overrides camera() to return the
// global Camera.main. SPD's PixelScene and every game scene derive from it.
//
// This is the class the batch brief calls "Screen": SPD 4.0.3 has no
// noosa.Screen, scenes ARE the screens (see Aliases.h).
#pragma once

#include "compat/compat.h"
#include "game/com/watabou/input/KeyEvent.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Group.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {

class Scene : public Group {
public:
	Scene() = default;
	// Unregisters the BACK key listener even if destroy() was never called.
	~Scene() override;

	// Java: public void create() -- installs the BACK key listener.
	virtual void create();

	void destroy() override;
	void update() override;

	virtual void onPause();
	virtual void onResume();

	// Java: @Override public Camera camera() { return Camera.main; }
	Camera* camera() override;

protected:
	virtual void onBackPressed();

private:
	class KeyListener : public input::KeyEvent::Listener {
	public:
		explicit KeyListener(Scene* owner) : owner_(owner) {}
		bool onSignal(const spd::Ref<input::KeyEvent>& event) override;
	private:
		Scene* owner_;
	};

	spd::Ref<KeyListener> keyListener_;
};

}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
