// SPD C++17 port -- com.watabou.noosa.tweeners.CameraScrollTweener (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/tweeners/CameraScrollTweener.java
//
// Interpolates a Camera's scroll from where it was at construction to `pos`
// over `time` seconds. Tweener owns the timing; this class only supplies
// updateValues(progress).

#pragma once

#include "compat/compat.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/tweeners/Tweener.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

class CameraScrollTweener : public Tweener {
public:
	// Java: public CameraScrollTweener( Camera camera, PointF pos, float time )
	CameraScrollTweener(Camera* camera, const utils::PointF& pos, float time);

	// Java: public Camera camera;
	Camera* camera = nullptr;

	// Java: public PointF start; public PointF end;
	utils::PointF start;
	utils::PointF end;

protected:
	void updateValues(float progress) override;
};

}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
