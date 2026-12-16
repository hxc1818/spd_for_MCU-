// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.LarvaSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/LarvaSprite.java (59 lines): the larva's animation
// set, blood() and the splashing death.
//
// PORTED: the constructor's animation table and blood().
// REPRESENTATION: texture( Assets.Sprites.LARVA ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 12x8 frame size are exact and the UVs are the sheet's when it loads.
// die()'s Splash.at(center(), blood(), 10) is a documented no-op: Splash is
// unported.
// UNPORTED DEPENDENCIES: Splash.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class LarvaSprite : public MobSprite {
public:
	// Java: public LarvaSprite() (:26-43).
	LarvaSprite();

	// Java: @Override public int blood() (:45-48). SHADOW, see BeeSprite.h.
	int blood();

	// Java: @Override public void die() (:50-53). SHADOW.
	void die();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
