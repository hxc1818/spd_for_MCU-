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
//   * The title sprite comes from Mob::newSprite() (the owning factory half of
//     Java's mob.sprite(); Mob.h), so a sprite class the port has not got
//     leaves a zero-sized image and the layout guards stay.
//   * BuffIndicator is built from the owning Ref<Char> found in
//     Actor::chars() (the port's shared_ptr aliasing), so the buff row and its
//     overflow layout are real.
//   * Char::name() exists, but its message chain is the base Char chain
//     (Object -> Actor -> Char); a mob's Java runtime chain starts at its own
//     class. The name is therefore looked up through the Messages class chain
//     built from mob.javaClassName().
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
