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
// REPRESENTATION DECISIONS: texture( Assets.Sprites.* ) is omitted --
// Assets/TextureCache are unported. The film comes from
// SpritesAMFrames.h, so frame ids and the 12x16 frame size are exact
// and only the UVs are placeholders.
//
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
