// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.BanditSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   BanditSprite.java (46 lines)
//
// WHAT THIS IS: the bandit's animation set.
//
// PORTED: the constructor's animation table (idle/run/die/attack fps, loop
// flags and frame ids) and idle().
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.THIEF ) is omitted --
// Assets/TextureCache are unported. The film comes from SpritesAMFrames.h, so
// frame ids and the 12x13 frame size are exact and only the UVs are
// placeholders.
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

class BanditSprite : public MobSprite {
public:
	// Java: public BanditSprite() (:28-46).
	BanditSprite();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
