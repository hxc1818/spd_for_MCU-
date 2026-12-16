// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GhoulSprite.
// See GhoulSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GhoulSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public GhoulSprite() (:28-52)
GhoulSprite::GhoulSprite() {
	// Java: texture( Assets.Sprites.GHOUL );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::GHOUL, 12, 14);

	idle_ = headless::animation(2, true, frames, {0, 0, 0, 1});

	run_ = headless::animation(12, true, frames, {2, 3, 4, 5, 6, 7});

	attack_ = headless::animation(12, false, frames, {0, 8, 9});

	crumple_ = headless::animation(15, false, frames, {0, 10, 11, 12});

	die_ = headless::animation(15, false, frames, {0, 10, 11, 12, 13});

	play(idle_);
}

// Java: public void crumple() (:54-58)
void GhoulSprite::crumple() {
	hideEmo();
	processStateRemoval(State::PARALYSED);
	play(crumple_);
}

// Java: @Override public void die() (:60-66)
void GhoulSprite::die() {
	if (curAnim == crumple_) {
		// Java: die.frames[0] = die.frames[1] = die.frames[2] = die.frames[3];
		// "causes the sprite to not rise then fall again when dying."
		die_->frames[0] = die_->frames[1] = die_->frames[2] = die_->frames[3];
	}
	MobSprite::die();
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
