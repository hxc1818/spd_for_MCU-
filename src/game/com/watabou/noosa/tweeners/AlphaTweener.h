// SPD C++17 port -- com.watabou.noosa.tweeners.AlphaTweener (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/tweeners/AlphaTweener.java
//
// Interpolates a Visual's alpha linearly from its value at construction time
// to the requested alpha over `interval` seconds.
#pragma once

#include "game/com/watabou/noosa/Visual.h"
#include "game/com/watabou/noosa/tweeners/Tweener.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

class AlphaTweener : public Tweener {
public:
	AlphaTweener(Visual* targetVisual, float alpha, float time);

	// Java: public Visual image;
	Visual* image = nullptr;

	// Java: public float start; public float delta;
	float start = 0;
	float delta = 0;

protected:
	void updateValues(float progress) override;
};

}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
