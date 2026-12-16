// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.RatKingSprite.
// See RatKingSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatKingSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

// Java: public RatKingSprite() (:35-39)
RatKingSprite::RatKingSprite() {
	resetAnims();
}

// Java: public void resetAnims() (:41-83)
void RatKingSprite::resetAnims() {
	int height = 16;

	int c;
	// Java: switch (Holiday.getCurrentHoliday()) { default: c = 0;
	//       case APRIL_FOOLS: height = 17; c = 16;
	//       case WINTER_HOLIDAYS: height = 17; c = 24; }
	// Holiday is unported: the default branch is the only one reachable.
	c = 0;

	// Java: if (Dungeon.hero != null && Dungeon.hero.armorAbility instanceof
	//       Ratmogrify) { c = 8; if (parent != null) aura(0xFFFF00, 5); }
	// Ratmogrify is unported (see the header).

	// Java: texture( Assets.Sprites.RATKING );
	const watabou::noosa::TextureFilm frames = sheet(Assets::Sprites::RATKING, 16, height);

	idle_ = headless::animation(2, true, frames, {c + 0, c + 0, c + 0, c + 1});

	run_ = headless::animation(10, true, frames,
	                          {c + 2, c + 3, c + 4, c + 5, c + 6});

	attack_ = headless::animation(15, false, frames, {c + 0});

	die_ = headless::animation(10, false, frames, {c + 0});

	play(idle_);
}

// Java: @Override public void link(Char ch) (:86-92)
void RatKingSprite::link(Char& ch) {
	CharSprite::link(ch);
	// Java: if (Dungeon.hero != null && Dungeon.hero.armorAbility instanceof
	//       Ratmogrify) aura(0xFFFF00, 5);
	// Ratmogrify is unported (see the header).
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
