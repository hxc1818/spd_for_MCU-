// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.NewbornElementalSprite.
// See NewbornElementalSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/NewbornElementalSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public NewbornElementalSprite() (:32-54)
NewbornElementalSprite::NewbornElementalSprite() {
	// Java: texture( Assets.Sprites.ELEMENTAL );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::ELEMENTAL, 12, 14);

	const int ofs = 21;

	idle_ = headless::animation(10, true, frames, {ofs + 0, ofs + 1, ofs + 2});

	run_ = headless::animation(12, true, frames, {ofs + 0, ofs + 1, ofs + 3});

	attack_ = headless::animation(15, false, frames, {ofs + 4, ofs + 5, ofs + 6});

	die_ = headless::animation(15, false, frames,
	                          {ofs + 7, ofs + 8, ofs + 9, ofs + 10, ofs + 11,
	                           ofs + 12, ofs + 13, ofs + 12});

	play(idle_);
}

// Java: @Override public void link( Char ch ) (:56-60)
void NewbornElementalSprite::link(Char& ch) {
	CharSprite::link(ch);
	add(CharSprite::State::BURNING);
}

// Java: @Override public void die() (:62-66)
void NewbornElementalSprite::die() {
	MobSprite::die();
	processStateRemoval(CharSprite::State::BURNING);
}

// Java: @Override public int blood() (:68-71)
int NewbornElementalSprite::blood() {
	return 0xFFFF7D13;
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
