// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.CausticSlimeSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/CausticSlimeSprite.java (50 lines): the caustic
// slime's animation set, which starts at frame offset 9 of the slime film.
//
// PORTED: the constructor's animation table (the `c = 9` offset included).
// REPRESENTATION: texture( Assets.Sprites.SLIME ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 14x12 frame size are exact and only the UVs are placeholders.
// UNPORTED DEPENDENCIES: Assets (texture).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class CausticSlimeSprite : public MobSprite {
public:
	// Java: public CausticSlimeSprite() (:28-50).
	CausticSlimeSprite();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
