// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GhoulSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GhoulSprite.java (59 lines): the ghoul's animation
// set, its crumple animation (used while life-linked) and the death-frame fix.
//
// PORTED: the constructor's animation table, crumple() and die()'s frame
// rewrite when dying out of the crumple animation.
// REPRESENTATION: texture( Assets.Sprites.GHOUL ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 12x14 frame size are exact and the UVs are the sheet's when it loads.
// NAME DEVIATION: Java has both the `crumple` field and a crumple() method, so
// the field is crumple_.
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

class GhoulSprite : public MobSprite {
public:
	// Java: public GhoulSprite() (:28-52).
	GhoulSprite();

	// Java: public void crumple() (:54-58).
	void crumple();

	// Java: @Override public void die() (:60-66). SHADOW.
	void die();

private:
	// Java: private Animation crumple; (:30). NAME DEVIATION: crumple_.
	spd::Ref<Animation> crumple_;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
