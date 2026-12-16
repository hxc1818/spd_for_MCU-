// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GnollExileSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GnollExileSprite.java (40 lines): the exiled gnoll's
// animation set (frame offset 21).
//
// PORTED: the constructor's animation table.
// REPRESENTATION: texture( Assets.Sprites.GNOLL ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 12x15 frame size are exact and the UVs are the sheet's when it loads.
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

class GnollExileSprite : public MobSprite {
public:
	// Java: public GnollExileSprite() (:26-40).
	GnollExileSprite();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
