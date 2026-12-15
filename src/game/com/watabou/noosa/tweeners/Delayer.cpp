// SPD C++17 port -- com.watabou.noosa.tweeners.Delayer. See Delayer.h.
#include "game/com/watabou/noosa/tweeners/Delayer.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

Delayer::Delayer() : Tweener(nullptr, 0) {}

Delayer::Delayer(float time) : Tweener(nullptr, time) {}

void Delayer::updateValues(float) {
	// Java: empty body -- the delay is the whole behaviour.
}

}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
