// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.WandmakerSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   WandmakerSprite.java (79 lines)
//
// WHAT THIS IS: the wandmaker's animation set, his shielded link state and his
// burning death.
//
// PORTED: the constructor's animation table (fps, loop flags and frame ids),
// link()'s SHIELDED state and die()'s SHIELDED removal plus emitter start.
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.MAKER ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film comes from SpritesAMFrames.h,
// so frame ids and the 12x14 frame size are exact and the UVs are the sheet's when it loads.
//   * The never-assigned private ShieldHalo field is dropped with the
//     unported effect.
//   * The emitter pool is unported (emitter() is null headless), so the Elmo
//     flame is guarded; Sample is unported too, so the burning sound is
//     skipped.
//   * link()/die() SHADOW their non-virtual CharSprite members.
//
// UNPORTED DEPENDENCIES: ShieldHalo, ElmoParticle,
// Sample, emitter pool.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class WandmakerSprite : public MobSprite {
public:
	WandmakerSprite();

	// Java: @Override public void link( Char ch ) (:51-55). SHADOW.
	void link(Char& ch);

	// Java: @Override public void die() (:57-68). SHADOW.
	void die();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
