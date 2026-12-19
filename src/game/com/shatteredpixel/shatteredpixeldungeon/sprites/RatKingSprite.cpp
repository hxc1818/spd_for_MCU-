// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.RatKingSprite.
// See RatKingSprite.h for the port notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/RatKingSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/Ratmogrify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SpritesAMFrames.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/Holiday.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

namespace {

// Ratmogrify's dotted JVM name (abilities/Ratmogrify.cpp kName).
constexpr const char* kRatmogrifyName =
    "com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
    "Ratmogrify";

// Java: Dungeon.hero != null && Dungeon.hero.armorAbility instanceof
// Ratmogrify.
bool heroHasRatmogrify() {
	if (Dungeon::hero == nullptr || Dungeon::hero->armorAbility == nullptr) {
		return false;
	}
	return std::strcmp(Dungeon::hero->armorAbility->javaClassName(),
	                   kRatmogrifyName) == 0;
}

}  // namespace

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
	switch (utils::Holiday::getCurrentHoliday()) {
	case utils::Holiday::Type::APRIL_FOOLS:
		height = 17;
		c = 16;
		break;
	case utils::Holiday::Type::WINTER_HOLIDAYS:
		height = 17;
		c = 24;
		break;
	default:
		c = 0;
		break;
	}

	// Java: if (Dungeon.hero != null && Dungeon.hero.armorAbility instanceof
	//       Ratmogrify) { c = 8; if (parent != null) aura(0xFFFF00, 5); }
	if (heroHasRatmogrify()) {
		c = 8;
		if (parent != nullptr) {
			aura(0xFFFF00, 5);
		}
	}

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
	if (heroHasRatmogrify()) {
		aura(0xFFFF00, 5);
	}
}

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
