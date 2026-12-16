// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.VaultMirrorSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   VaultMirrorSprite.java (60 lines)
//
// WHAT THIS IS: the vault mirror's animation set (a long idle of nothing,
// then a nine-frame shine) and its fixed facing.
//
// PORTED: the constructor (render/shadow flags included), the
// idle/run/attack/die clone table, turnTo()'s "never flip" override and
// link()'s renderShadow reset.
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.VAULT_MIRROR ) is
// omitted -- The sheet resolves through Texture::get; the film slices it
// (SpritesAMFrames.h's grid otherwise), so frame ids and the 16x23 frame size are exact and
// the UVs are the sheet's when it loads.
//   * turnTo()/link() SHADOW their non-virtual CharSprite members.
//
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

class VaultMirrorSprite : public MobSprite {
public:
	VaultMirrorSprite();

	// Java: @Override public void turnTo(int from, int to) (:50-53). SHADOW.
	void turnTo(int from, int to);

	// Java: @Override public void link(Char ch) (:55-59). SHADOW.
	void link(Char& ch);
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
