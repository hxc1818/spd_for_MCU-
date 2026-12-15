// SPD C++17 port -- com.watabou.noosa.tweeners.AlphaTweener. See AlphaTweener.h.
#include "game/com/watabou/noosa/tweeners/AlphaTweener.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

AlphaTweener::AlphaTweener(Visual* targetVisual, float alpha, float time)
    : Tweener(targetVisual, time), image(targetVisual) {
	start = image->alpha();
	delta = alpha - start;
}

void AlphaTweener::updateValues(float progress) {
	// Java: image.alpha( start + delta * progress );
	image->alpha(start + delta * progress);
}

}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
