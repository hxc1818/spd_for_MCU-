// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.UndeadSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   UndeadSprite.java (59 lines)
//
// WHAT THIS IS: the undead's animation set, its bone-burst death and its
// pale blood colour.
//
// PORTED: the constructor's animation table (fps, loop flags and frame ids),
// die()'s heroFOV-gated bone burst and blood().
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.UNDEAD ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film comes from SpritesAMFrames.h,
// so frame ids and the 12x16 frame size are exact and the UVs are the sheet's when it loads.
//   * The emitter pool is unported (emitter() is null headless), so the bone
//     burst is guarded; the heroFOV read that gates it is real.
//   * die() SHADOWS MobSprite::die (non-virtual here).
//
// UNPORTED DEPENDENCIES: emitter pool, Speck particles.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class UndeadSprite : public MobSprite {
public:
	UndeadSprite();

	// Java: @Override public void die() (:47-54). SHADOW.
	void die();

	// Java: @Override public int blood() (:56-59). SHADOW.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
