// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GnollSapperSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GnollSapperSprite.java (47 lines): the gnoll
// sapper's animation set plus the zap-returns-to-idle completion.
//
// PORTED: the constructor's animation table and onComplete().
// REPRESENTATION: texture( Assets.Sprites.GNOLL_SAPPER ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 12x15 frame size are exact and only the UVs are placeholders.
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

class GnollSapperSprite : public MobSprite {
public:
	// Java: public GnollSapperSprite() (:27-44).
	GnollSapperSprite();

	// Java: @Override public void onComplete(Animation anim) (:45-52).
	void onComplete(Animation& anim) override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
