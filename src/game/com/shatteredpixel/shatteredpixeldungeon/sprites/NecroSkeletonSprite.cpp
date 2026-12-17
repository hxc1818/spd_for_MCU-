// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.NecroSkeletonSprite.
// See NecroSkeletonSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/NecroSkeletonSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public NecroSkeletonSprite() (:430-433)
NecroSkeletonSprite::NecroSkeletonSprite() {
	// Java's super() is the implicit SkeletonSprite() base construction
	// (12x15 cells over the SKELETON sheet).

	// Java: brightness( 0.75f );
	brightness(0.75f);
}

// Java: @Override public void resetColor() (:435-439)
void NecroSkeletonSprite::resetColor() {
	// Java: super.resetColor();
	CharSprite::resetColor();
	// Java: brightness( 0.75f );
	brightness(0.75f);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
