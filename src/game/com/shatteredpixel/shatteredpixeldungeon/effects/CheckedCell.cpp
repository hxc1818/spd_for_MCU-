// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.effects.CheckedCell.
// See CheckedCell.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CheckedCell.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/utils/PointF.h"

#include <cmath>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace effects {

using levels::Level;
using tiles::DungeonTilemap;
using watabou::noosa::Game;
using watabou::noosa::Texture;
using watabou::utils::PointF;

// Java: public CheckedCell() (:32-34)
CheckedCell::CheckedCell()
    : watabou::noosa::Image(Texture::solid(0xFF55AAFF)) {}

// Java: public void reset( int pos, int visSource ) (:36-52)
void CheckedCell::reset(int pos, int visSource) {
	revive();
	origin.set(0.5f);

	SPD_ASSERT(Dungeon::level != nullptr, "CheckedCell::reset: no Dungeon.level");
	if (Dungeon::level == nullptr) {
		return;
	}

	PointF p = DungeonTilemap::tileToWorld(pos);
	p.offset(DungeonTilemap::SIZE / 2.0f, DungeonTilemap::SIZE / 2.0f);
	point(p);

	alpha_ = 0.8f;
	scale.set(DungeonTilemap::SIZE * alpha_);

	delay = Dungeon::level->trueDistance(pos, visSource) - 1.0f;
	// delay steadily accelerates as distance increases
	if (delay > 0) {
		delay = static_cast<float>(
		            std::pow(static_cast<double>(delay), 0.67)) /
		        10.0f;
		alpha(0);
	}
}

// Java: @Override public void update() (:54-65)
void CheckedCell::update() {
	if ((delay -= Game::elapsed) > 0) {
		alpha(0);
	} else if ((alpha_ -= Game::elapsed) > 0) {
		alpha(alpha_);
		scale.set(DungeonTilemap::SIZE * alpha_);
	} else {
		kill();
	}
}

}  // namespace effects
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
