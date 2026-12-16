// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GnollSapperSprite.
// See GnollSapperSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollSapperSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public GnollSapperSprite() (:27-44)
GnollSapperSprite::GnollSapperSprite() {
	// Java: texture( Assets.Sprites.GNOLL_SAPPER );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GNOLL_SAPPER, 12, 15);

	idle_ = headless::animation(2, true, frames, {0, 0, 0, 1, 0, 0, 1, 1});

	run_ = headless::animation(12, true, frames, {4, 5, 6, 7});

	attack_ = headless::animation(12, false, frames, {2, 3, 0});

	zap_ = headless::clone(attack_);

	die_ = headless::animation(12, false, frames, {8, 9, 10});

	play(idle_);
}

// Java: @Override public void onComplete(Animation anim) (:45-52)
void GnollSapperSprite::onComplete(Animation& anim) {
	if (&anim == zap_.get()) {
		idle();
	}
	MobSprite::onComplete(anim);
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
