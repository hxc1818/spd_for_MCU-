// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.sprites.DiscardedItemSprite.
// See DiscardedItemSprite.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/DiscardedItemSprite.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace sprites {

// Java (:29-37).
void DiscardedItemSprite::drop() {
	scale.set(1);
	am = 1;
	if (emitter != nullptr) emitter->killAndErase();

	origin.set(width / 2, height - tiles::DungeonTilemap::SIZE / 2.0f);
	angularSpeed = 720;
}

// Java (:39-49).
void DiscardedItemSprite::update() {
	ItemSprite::update();

	// Java: scale.set( scale.x -= Game.elapsed );
	const float newScale = scale.x - watabou::noosa::Game::elapsed;
	scale.set(newScale);

	y += 12 * watabou::noosa::Game::elapsed;

	if ((am -= watabou::noosa::Game::elapsed) <= 0) {
		remove();
	}
}

}  // namespace sprites
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
