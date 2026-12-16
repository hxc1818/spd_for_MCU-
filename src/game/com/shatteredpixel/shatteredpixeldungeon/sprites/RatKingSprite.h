// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.RatKingSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/RatKingSprite.java (93 lines): the rat king's
// holiday-dependent animation set and its ratmogrify aura.
//
// PORTED: resetAnims()'s frame table for the current variant (c offset, film
// height), the idle/run/attack/die table and play(idle), and link()'s aura
// call site.
// REPRESENTATION: texture( Assets.Sprites.RATKING ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 16x16 frame size are exact and the UVs are the sheet's when it loads.
//   * Holiday is unported, so the switch keeps its default branch: c = 0,
//     height = 16 (the APRIL_FOOLS 16/17 and WINTER_HOLIDAYS 24/17 branches
//     need the holiday clock).
//   * Ratmogrify is unported, so the `Dungeon.hero.armorAbility instanceof
//     Ratmogrify` branches (c = 8 + aura in resetAnims, aura in link) are
//     documented but cannot run.
//   * link(Char) SHADOWS CharSprite::link (non-virtual here).
// UNPORTED DEPENDENCIES: Holiday, Ratmogrify.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class RatKingSprite : public MobSprite {
public:
	// Java: public boolean festive; (:33)
	bool festive = false;

	// Java: public RatKingSprite() (:35-39).
	RatKingSprite();

	// Java: public void resetAnims() (:41-83).
	void resetAnims();

	// Java: @Override public void link(Char ch) (:86-92). SHADOW.
	void link(Char& ch);
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
