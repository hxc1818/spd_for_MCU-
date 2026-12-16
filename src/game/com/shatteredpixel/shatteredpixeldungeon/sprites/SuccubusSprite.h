// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SuccubusSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   SuccubusSprite.java (58 lines)
//
// WHAT THIS IS: the succubus's animation set and its heart/shadow death burst.
//
// PORTED: the constructor's animation table (fps, loop flags and frame ids)
// and die()'s two particle bursts.
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.SUCCUBUS ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film comes from SpritesAMFrames.h,
// so frame ids and the 12x15 frame size are exact and the UVs are the sheet's when it loads.
//   * The emitter pool is unported (emitter() is null headless), so the
//     bursts are guarded.
//   * die() SHADOWS MobSprite::die (non-virtual here).
//
// UNPORTED DEPENDENCIES: emitter pool, Speck and
// ShadowParticle particles.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class SuccubusSprite : public MobSprite {
public:
	SuccubusSprite();

	// Java: @Override public void die() (:46-51). SHADOW.
	void die();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
