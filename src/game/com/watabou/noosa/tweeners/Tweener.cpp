// SPD C++17 port -- com.watabou.noosa.tweeners.Tweener. See Tweener.h.
#include "game/com/watabou/noosa/tweeners/Tweener.h"

#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

Tweener::Tweener(Gizmo* targetGizmo, float intervalTime)
    : target(targetGizmo), interval(intervalTime) {
	elapsed = 0;
}

void Tweener::update() {
	// Java: if (elapsed < 0) { onComplete(); kill(); return; }
	// A cancelled tweener (stop(false) sets elapsed = -1) still runs
	// onComplete on its next update; that is the Java behaviour.
	if (elapsed < 0) {
		onComplete();
		kill();
		return;
	}
	elapsed += Game::elapsed;

	// it's better to skip this frame ahead and finish one frame early
	// if doing one more frame would result in lots of overshoot
	if ((interval - elapsed) < Game::elapsed / 2.0f) {
		elapsed = interval;
	}

	if (elapsed >= interval) {
		updateValues(1);
		onComplete();
		kill();
	} else {
		updateValues(elapsed / interval);
	}
}

void Tweener::stop(bool complete) {
	elapsed = complete ? interval : -1;
}

void Tweener::onComplete() {
	if (listener != nullptr) {
		listener->onComplete(this);
	}
}

}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
