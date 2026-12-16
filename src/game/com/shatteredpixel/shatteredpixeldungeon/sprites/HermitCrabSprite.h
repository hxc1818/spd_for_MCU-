// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.HermitCrabSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/HermitCrabSprite.java (44 lines): the hermit crab's
// animation set (frame offset 16) plus blood().
//
// PORTED: the constructor's animation table and blood().
// REPRESENTATION: texture( Assets.Sprites.CRAB ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 16x16 frame size are exact and the UVs are the sheet's when it loads.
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

class HermitCrabSprite : public MobSprite {
public:
	// Java: public HermitCrabSprite() (:27-42).
	HermitCrabSprite();

	// Java: @Override public int blood() (:44). SHADOW, see BeeSprite.h.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
