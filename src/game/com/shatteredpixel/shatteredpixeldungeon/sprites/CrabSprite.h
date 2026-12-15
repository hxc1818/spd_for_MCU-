// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.CrabSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/CrabSprite.java (43 lines): the crab's animation
// set plus blood().
//
// PORTED: the constructor's animation table and blood().
// REPRESENTATION: texture( Assets.Sprites.CRAB ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 16x16 frame size are exact and only the UVs are placeholders.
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

class CrabSprite : public MobSprite {
public:
	// Java: public CrabSprite() (:28-41).
	CrabSprite();

	// Java: @Override public int blood() (:42). SHADOW, see BeeSprite.h.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
