// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SpawnerSprite.
// See SpawnerSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpawnerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cmath>

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/watabou/noosa/Game.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public SpawnerSprite() (:33-51)
SpawnerSprite::SpawnerSprite() {
	perspectiveRaise = 8 / 16.0f;
	shadowOffset = 1.25f;
	shadowHeight = 0.4f;
	shadowWidth = 1.0f;

	// Java: texture( Assets.Sprites.SPAWNER );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::SPAWNER, 16, 16);

	idle_ = headless::animation(8, true, frames,
	                           {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
	                            14, 15});

	run_ = headless::clone(idle_);

	attack_ = headless::clone(idle_);

	die_ = headless::clone(idle_);

	play(idle_);
}

// Java: @Override public void place(int cell) (:54-58)
void SpawnerSprite::place(int cell) {
	CharSprite::place(cell);
	baseY = y;
}

// Java: @Override public void update() (:60-68)
void SpawnerSprite::update() {
	MobSprite::update();
	if (!paused) {
		if (std::isnan(baseY)) {
			baseY = y;
		}
		// Java: (float)(Math.sin(Game.timeTotal)/3f) -- the sine is computed
		// in double, like java.lang.Math.
		const float bob = static_cast<float>(
		    std::sin(static_cast<double>(watabou::noosa::Game::timeTotal)) /
		    3.0);
		y = baseY + bob;
		shadowOffset = 1.25f - 0.6f * bob;
	}
}

// Java: @Override public void die() (:70-74)
void SpawnerSprite::die() {
	effects::Splash::around(this, blood(), 100);
	killAndErase();
}

// Java: @Override public void bloodBurstA(PointF from, int damage) (:76-81)
void SpawnerSprite::bloodBurstA(const watabou::utils::PointF& from,
                               int damage) {
	if (alive) {
		CharSprite::bloodBurstA(from, damage);
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
