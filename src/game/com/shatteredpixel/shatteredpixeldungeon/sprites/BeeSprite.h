// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.BeeSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/BeeSprite.java (52 lines): the bee's animation set
// plus blood().
//
// PORTED: the constructor's animation table and blood().
// REPRESENTATION: texture( Assets.Sprites.BEE ) is omitted (Assets unported);
// the film is the headless one from SpritesAMFrames.h, so frame ids and the
// 16x16 frame size are exact and only the UVs are placeholders.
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

class BeeSprite : public MobSprite {
public:
	// Java: public BeeSprite() (:28-47).
	BeeSprite();

	// Java: @Override public int blood() (:49-51). SHADOW: CharSprite::blood
	// is non-virtual in this port.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
