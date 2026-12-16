// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.windows.WndInfoMob (SPN v4.0.3).
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/windows/
//   WndInfoMob.java
//
// WHAT THIS IS: the mob description window -- a WndTitledMessage whose title
// bar shows the mob name, its sprite, a health bar and (Java) the buff icons,
// followed by mob.info().
//
// PORT NOTES / SEAMS
//   * SEAM: Mob::sprite() is a loud refusal in this build (concrete sprites
//     are not ported), so the title has no sprite and lays out with a zero-
//     sized image. The TODO names the call.
//   * BuffIndicator is built from the owning Ref<Char> found in
//     Actor::chars() (the port's shared_ptr aliasing), so the buff row and its
//     overflow layout are real.
//   * SEAM: Char::name() is not declared in the port, so the name is looked up
//     through the Messages class chain built from mob.javaClassName().
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndTitledMessage.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace windows {

class WndInfoMob : public WndTitledMessage {
public:
	// Java: public WndInfoMob( Mob mob )
	explicit WndInfoMob(actors::mobs::Mob& mob);
};

}  // namespace windows
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
