// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.BeeSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/BeeSprite.java (52 lines): the bee's animation set
// plus blood().
//
// PORTED: the constructor's animation table and blood().
// REPRESENTATION: texture( Assets.Sprites.BEE ) is resolved through Texture::get;
// the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids and the
// 16x16 frame size are exact and the UVs are the sheet's when it loads.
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

class BeeSprite : public MobSprite {
public:
	// Java: public BeeSprite() (:28-47).
	BeeSprite();

	// Java: @Override public int blood() (:49-51). SHADOW: CharSprite::blood
	// is non-virtual in this port.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
