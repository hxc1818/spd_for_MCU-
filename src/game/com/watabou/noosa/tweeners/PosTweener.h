// SPD C++17 port -- com.watabou.noosa.tweeners.PosTweener (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/tweeners/PosTweener.java
//
// Interpolates a Visual's position from where it was when the tweener was
// constructed to `end` over `interval` seconds.
#pragma once

#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/tweeners/Tweener.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

class PosTweener : public Tweener {
public:
	PosTweener(Visual* targetVisual, const utils::PointF& pos, float time);

	// Java: public Visual visual;
	Visual* visual = nullptr;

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
