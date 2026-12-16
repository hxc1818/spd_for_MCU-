// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.BatSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   BatSprite.java (47 lines)
//
// WHAT THIS IS: the bat's animation set.
//
// PORTED: the constructor's animation table (idle/run/attack/die fps, loop
// flags and frame ids) and play(idle).
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.BAT ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film slices it
// (SpritesAMFrames.h's grid otherwise), so
// frame ids and the 15x15 frame size are exact and the UVs are the sheet's when it loads.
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

class BatSprite : public MobSprite {
public:
	// Java: public BatSprite() (:28-47).
	BatSprite();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
