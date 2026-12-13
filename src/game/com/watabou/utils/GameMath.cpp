// SPD C++17 port -- com.watabou.utils.GameMath (SPN v4.0.3). See GameMath.h.
#include "game/com/watabou/utils/GameMath.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace utils {

namespace {
// Java's `public static float Game.elapsed`. Zero until the Game port pushes the
// first frame time, which matches a Game that has not ticked yet.
float g_elapsed = 0.0f;
}  // namespace

void GameMath::setElapsed(float seconds) {
	g_elapsed = seconds;
}

float GameMath::elapsed() {
	return g_elapsed;
}

float GameMath::speed(float speed_, float acc, float elapsed) {
	if (acc != 0) {
		speed_ += acc * elapsed;
	}
	return speed_;
}

float GameMath::speed(float speed_, float acc) {
	// NOTE: the parameter is named speed_, not speed. In C++ a parameter named
	// `speed` would shadow the member function of the same name, making
	// `speed(speed, acc, elapsed)` parse as "call the float speed(...)" and
	// fail with "'speed' cannot be used as a function". Java has no such
	// shadowing because the call is always qualified as GameMath.speed(...).
	return GameMath::speed(speed_, acc, g_elapsed);
}

}  // namespace utils
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
