// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.KingSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/KingSprite.java (47 lines): the dwarf king's
// animation set.
//
// PORTED: the constructor's animation table.
// REPRESENTATION: texture( Assets.Sprites.KING ) is omitted (Assets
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

class KingSprite : public MobSprite {
public:
	// Java: public KingSprite() (:28-47).
	KingSprite();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
