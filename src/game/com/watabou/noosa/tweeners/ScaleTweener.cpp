// SPD C++17 port -- com.watabou.noosa.tweeners.ScaleTweener. See ScaleTweener.h.
#include "game/com/watabou/noosa/tweeners/ScaleTweener.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

ScaleTweener::ScaleTweener(Visual* targetVisual, const utils::PointF& scale, float time)
    : Tweener(targetVisual, time),
      visual(targetVisual),
      start(targetVisual->scale),
      end(scale) {}

void ScaleTweener::updateValues(float progress) {
	// Java: visual.scale = PointF.inter( start, end, progress );
	// PointF's implicit copy assignment is deprecated (-Wdeprecated-copy), so
	// the value goes through set() instead.
	visual->scale.set(utils::PointF::inter(start, end, progress));
}

}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
