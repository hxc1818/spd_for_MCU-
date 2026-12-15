// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GuardSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GuardSprite.java (48 lines): the prison guard's
// animation set plus a shadow burst when the death animation starts.
//
// PORTED: the constructor's animation table and play()'s die branch.
// REPRESENTATION: texture( Assets.Sprites.GUARD ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 12x16 frame size are exact and only the UVs are placeholders.
// ShadowParticle and the emitter pool are unported, so the burst is a no-op.
// play() SHADOWS CharSprite::play (non-virtual in this port); it forwards to
// CharSprite::play explicitly.
// UNPORTED DEPENDENCIES: Assets (texture), ShadowParticle, emitter.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class GuardSprite : public MobSprite {
public:
	// Java: public GuardSprite() (:28-43).
	GuardSprite();

	// Java: @Override public void play(Animation anim) (:45-50).
	void play(const spd::Ref<Animation>& anim);
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
