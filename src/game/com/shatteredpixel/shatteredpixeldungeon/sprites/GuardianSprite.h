// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GuardianSprite
// (SPN v4.0.3)
//
// Faithful port of the nested
//   levels/traps/GuardianTrap.java: public static class GuardianSprite
//   extends StatueSprite (:104-116)
//
// WHAT THIS IS: the animated-statue sprite that GuardianTrap spawns, with a
// blue tint (0, 0, 1 at 0.2 strength) applied on construction and re-applied
// after every resetColor().
//
// PORTED: the constructor's tint and resetColor()'s super call + tint.
//
// NESTING: Java declares this class inside GuardianTrap. The C++ GuardianTrap
// (levels/traps/GuardianTrap.{h,cpp}) stores its sprite as a dotted
// Mob::spriteClass name, so the sprite lives here as a top-level class, like
// the other sprite classes Java nests inside actors.
// REGISTRY: Mob.cpp's kSpriteRegistry maps the simple name "GuardianSprite"
// to this class (the name GuardianTrap.cpp stores). GuardianTrap.cpp still
// uses the top-level dotted name "...sprites.GuardianSprite" where Java's
// nested class would be "...levels.traps.GuardianTrap$GuardianSprite"; the
// registry matches on the simple name, so "GuardianSprite" is the key either
// way.
//
// SHADOW: CharSprite::resetColor() is non-virtual in this port (Visual's
// method is not virtual either), so resetColor() here hides it; calls through
// a CharSprite* bind the base version, exactly like the port's play().
//
// UNPORTED DEPENDENCIES: none (the STATUE sheet falls back headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/StatueSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class GuardianSprite : public StatueSprite {
public:
	// Java: public GuardianSprite() (:106-109).
	GuardianSprite();

	// Java: @Override public void resetColor() (:111-115). SHADOW.
	void resetColor();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
