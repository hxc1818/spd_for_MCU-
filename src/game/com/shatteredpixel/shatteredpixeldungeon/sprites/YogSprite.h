// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.YogSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   YogSprite.java (68 lines)
//
// WHAT THIS IS: Yog-Dzewa's animation set, its raised floating placement, the
// shadowless link and the splash death.
//
// PORTED: the constructor (perspectiveRaise = 5/16 included), the animation
// table (fps, loop flags and frame ids), link()'s renderShadow reset and
// die()'s splash.
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.YOG ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film comes from SpritesAMFrames.h,
// so frame ids and the 20x19 frame size are exact and the UVs are the sheet's when it loads.
//   * link()/die() SHADOW their non-virtual CharSprite members.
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

class YogSprite : public MobSprite {
public:
	YogSprite();

	// Java: @Override public void link(Char ch) (:48-52). SHADOW.
	void link(Char& ch);

	// Java: @Override public void die() (:54-60). SHADOW.
	void die();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
