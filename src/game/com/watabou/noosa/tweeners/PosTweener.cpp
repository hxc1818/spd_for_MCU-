// SPD C++17 port -- com.watabou.noosa.tweeners.PosTweener. See PosTweener.h.
#include "game/com/watabou/noosa/tweeners/PosTweener.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

PosTweener::PosTweener(Visual* targetVisual, const utils::PointF& pos, float time)
    : Tweener(targetVisual, time),
      visual(targetVisual),
      start(targetVisual->point()),
      end(pos) {}

void PosTweener::updateValues(float progress) {
	// Java: visual.point( PointF.inter( start, end, progress ) );
	// Visual::point takes a non-const PointF&, so the interpolated value needs
	// a named local.
	utils::PointF p = utils::PointF::inter(start, end, progress);
	visual->point(p);
}

}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
