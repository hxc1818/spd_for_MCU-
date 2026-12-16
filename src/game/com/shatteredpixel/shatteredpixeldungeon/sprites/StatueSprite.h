// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.StatueSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   StatueSprite.java (76 lines)
//
// WHAT THIS IS: the animated-statue's animation set, its per-armor-tier
// animation shift (setArmor) and its stone blood colour.
//
// PORTED: the constructor's animation table (fps, loop flags and frame ids),
// setArmor()'s GameMath.gate-clamped tier offset with all four animation
// rewrites ("death animation is always armorless") and blood().
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.STATUE ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film comes from SpritesAMFrames.h,
// so frame ids and the 12x15 frame size are exact and the UVs are the sheet's when it loads.
//   * Java's play( idle, true ) is MovieClip's two-argument play, not
//     CharSprite's dying-gated override; C++ name hiding would find only the
//     one-argument CharSprite::play, so the call is qualified.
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

class StatueSprite : public MobSprite {
public:
	StatueSprite();

	// Java: public void setArmor( int tier ) (:53-70).
	void setArmor(int tier);

	// Java: @Override public int blood() (:72-75). SHADOW.
	int blood();

private:
	// Java: private static int[] tierFrames = {0, 21, 32, 43, 54, 65}; (:51)
	inline static constexpr int tierFrames[6] = {0, 21, 32, 43, 54, 65};
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
