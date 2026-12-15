// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.GnollTricksterSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GnollTricksterSprite.java (62 lines): the gnoll
// trickster's animation set (frame offset 42) and its ranged-attack branch.
//
// PORTED: the constructor's animation table and attack()'s adjacency split
// (Level::adjacent), including play(cast) and turnTo in the ranged branch.
// REPRESENTATION: texture( Assets.Sprites.GNOLL ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 12x15 frame size are exact and only the UVs are placeholders.
// MissileSprite and ParalyticDart are unported (the ItemSprite family belongs
// to another batch), so the ranged branch fires no dart and its
// ch.onAttackComplete() callback never runs; the animation still plays.
// UNPORTED DEPENDENCIES: Assets (texture), MissileSprite, ParalyticDart.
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
