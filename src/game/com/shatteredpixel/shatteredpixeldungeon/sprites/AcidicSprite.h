// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.AcidicSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/AcidicSprite.java (57 lines): the acidic scorpio's
// animation set (a re-skin of ScorpioSprite's 17x17 film) and its blood colour.
//
// PORTED: the constructor's animation table (super()'s table is overwritten,
// zap = attack.clone()) and blood().
// REPRESENTATION: texture( Assets.Sprites.SCORPIO ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 17x17 frame size are exact and the UVs are the sheet's when it loads.
// UNPORTED DEPENDENCIES: none (the sheet falls back headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ScorpioSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class AcidicSprite : public ScorpioSprite {
public:
	// Java: public AcidicSprite() (:29-51).
	AcidicSprite();

	// Java: @Override public int blood() (:53-56). SHADOW.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
