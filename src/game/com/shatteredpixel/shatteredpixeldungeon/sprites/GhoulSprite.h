// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GhoulSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GhoulSprite.java (59 lines): the ghoul's animation
// set, its crumple animation (used while life-linked) and the death-frame fix.
//
// PORTED: the constructor's animation table, crumple() and die()'s frame
// rewrite when dying out of the crumple animation.
// REPRESENTATION: texture( Assets.Sprites.GHOUL ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 12x14 frame size are exact and only the UVs are placeholders.
// NAME DEVIATION: Java has both the `crumple` field and a crumple() method, so
// the field is crumple_.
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
