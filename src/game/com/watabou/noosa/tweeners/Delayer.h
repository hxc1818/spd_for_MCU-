// SPD C++17 port -- com.watabou.noosa.tweeners.Delayer (SPN v4.0.3)
//
// Faithful port of
//   shattered-pixel-dungeon/SPD-classes/src/main/java/com/watabou/noosa/tweeners/Delayer.java
//
// A Tweener with no target and no values to update: it exists only to fire
// onComplete after `interval` seconds. With the default interval 0 it
// completes on its first update.
#pragma once

#include "game/com/watabou/noosa/tweeners/Tweener.h"

namespace spd {
namespace game {
namespace com {
namespace watabou {
namespace noosa {
namespace tweeners {

class Delayer : public Tweener {
public:
	Delayer();
	explicit Delayer(float time);

protected:
	void updateValues(float) override;
};

}  // namespace tweeners
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game
}  // namespace spd
