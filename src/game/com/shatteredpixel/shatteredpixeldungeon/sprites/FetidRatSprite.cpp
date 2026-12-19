// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.FetidRatSprite.
// See FetidRatSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/FetidRatSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public FetidRatSprite() (:29-51)
FetidRatSprite::FetidRatSprite() {
	// Java: texture( Assets.Sprites.RAT );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::RAT, 16, 15);

	idle_ = headless::animation(2, true, frames, {32, 32, 32, 33});

	run_ = headless::animation(10, true, frames, {38, 39, 40, 41, 42});

	attack_ = headless::animation(15, false, frames, {34, 35, 36, 37, 32});

	die_ = headless::animation(10, false, frames, {43, 44, 45, 46});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:53-62)
void FetidRatSprite::link(Char& ch) {
	CharSprite::link(ch);

	if (cloud == nullptr) {
		cloud = CharSprite::emitter();
		if (cloud != nullptr) {
			// Java: cloud.pour( Speck.factory( Speck.STENCH ), 0.7f );
			cloud->pour(effects::Speck::factory(effects::Speck::STENCH), 0.7f);
		}
	}
}

// Java: @Override public void update() (:64-72)
void FetidRatSprite::update() {
	MobSprite::update();
	if (cloud != nullptr) {
		cloud->visible = visible;
	}
}

// Java: @Override public void kill() (:74-82)
void FetidRatSprite::kill() {
	MobSprite::kill();
	if (cloud != nullptr) {
		cloud->on = false;
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
