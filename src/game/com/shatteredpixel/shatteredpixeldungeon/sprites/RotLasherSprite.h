// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.RotLasherSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   RotLasherSprite.java
//
// WHAT THIS IS: RotLasherSprite's animation set.
//
// PORTED: the constructor's animation table (fps, loop flags and
// frame ids) and blood().
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.ROT_LASH ) is resolved through Texture::get; the film
// slices that sheet (SpritesAMFrames.h's grid stands in when it is
// unavailable), so frame ids and the 12x16 frame size are exact
// and the UVs are the sheet's when it loads.
//
// UNPORTED DEPENDENCIES: none (the sheet falls back headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class RotLasherSprite : public MobSprite {
public:
	RotLasherSprite();

	// SHADOW: CharSprite::blood is non-virtual here.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
