// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.GnollTricksterSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GnollTricksterSprite.java (62 lines): the gnoll
// trickster's animation set (frame offset 42) and its ranged-attack branch.
//
// PORTED: the constructor's animation table and attack()'s adjacency split
// (Level::adjacent), including the real MissileSprite flight of a
// ParalyticDart with its ch.onAttackComplete() callback, play(cast) and
// turnTo in the ranged branch.
// REPRESENTATION: texture( Assets.Sprites.GNOLL ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 12x15 frame size are exact and the UVs are the sheet's when it loads.
// The missile is added only when the sprite has a parent group (Java would
// NPE otherwise).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class GnollTricksterSprite : public MobSprite {
public:
	// Java: public GnollTricksterSprite() (:30-51).
	GnollTricksterSprite();

	// Java: @Override public void attack(int cell) (:53-67). SHADOW.
	using CharSprite::attack;
	void attack(int cell);

private:
	// Java: private Animation cast; (:28)
	spd::Ref<Animation> cast_;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
