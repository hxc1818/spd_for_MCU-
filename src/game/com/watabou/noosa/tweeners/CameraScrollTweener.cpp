// SPD C++17 port -- com.watabou.noosa.tweeners.CameraScrollTweener.
// See CameraScrollTweener.h.
#include "game/com/watabou/noosa/tweeners/CameraScrollTweener.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

CameraScrollTweener::CameraScrollTweener(Camera* cameraValue,
                                         const utils::PointF& pos, float time)
    : Tweener(cameraValue, time),
      camera(cameraValue),
      start(cameraValue != nullptr ? cameraValue->scroll : utils::PointF()),
      end(pos) {}

void CameraScrollTweener::updateValues(float progress) {
	// Java: camera.scroll = PointF.inter( start, end, progress );
	if (camera != nullptr) {
		const utils::PointF p = utils::PointF::inter(start, end, progress);
		camera->scroll.x = p.x;
		camera->scroll.y = p.y;
	}
}

}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
