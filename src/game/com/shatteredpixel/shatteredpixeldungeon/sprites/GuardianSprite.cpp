// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GuardianSprite.
// See GuardianSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GuardianSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public GuardianSprite() (:106-109)
GuardianSprite::GuardianSprite() {
	// Java's super() is the implicit StatueSprite() base construction.

	// Java: tint( 0, 0, 1, 0.2f ); -- a faint blue over the statue's stone.
	tint(0, 0, 1, 0.2f);
}

// Java: @Override public void resetColor() (:111-115)
void GuardianSprite::resetColor() {
	// Java: super.resetColor();
	CharSprite::resetColor();
	// Java: tint( 0, 0, 1, 0.2f );
	tint(0, 0, 1, 0.2f);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
