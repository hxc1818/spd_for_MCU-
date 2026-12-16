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
// REPRESENTATION DECISIONS: texture( Assets.Sprites.MAKER ) is omitted --
// Assets/TextureCache are unported. The film comes from SpritesAMFrames.h,
// so frame ids and the 12x14 frame size are exact and only the UVs are
// placeholders.
//   * The never-assigned private ShieldHalo field is dropped with the
//     unported effect.
//   * The emitter pool is unported (emitter() is null headless), so the Elmo
//     flame is guarded; Sample is unported too, so the burning sound is
//     skipped.
//   * link()/die() SHADOW their non-virtual CharSprite members.
//
// UNPORTED DEPENDENCIES: Assets (texture/sounds), ShieldHalo, ElmoParticle,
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
