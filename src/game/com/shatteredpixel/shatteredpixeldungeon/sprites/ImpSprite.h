// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ImpSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/ImpSprite.java (59 lines): the imp's animation set
// and its death completion (wool burst, then killAndErase).
//
// PORTED: the constructor's animation table and onComplete()'s control flow.
// REPRESENTATION: texture( Assets.Sprites.IMP ) is resolved through Texture::get;
// the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids and the
// 12x14 frame size are exact and the UVs are the sheet's when it loads.
// onComplete()'s Speck burst is a documented no-op (Speck and the emitter pool
// are unported); the killAndErase() that follows is kept.
// UNPORTED DEPENDENCIES: Speck, emitter.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class ImpSprite : public MobSprite {
public:
	// Java: public ImpSprite() (:28-47).
	ImpSprite();

	// Java: @Override public void onComplete(Animation anim) (:49-58).
	void onComplete(Animation& anim) override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
