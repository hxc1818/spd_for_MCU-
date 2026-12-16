// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.NewbornElementalSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/NewbornElementalSprite.java (73 lines): the newborn
// fire elemental's animation set (frame offset 21 of the elemental sheet), its
// permanent BURNING state and its blood colour.
//
// PORTED: the constructor's animation table, link()'s BURNING addition,
// die()'s BURNING removal and blood().
// REPRESENTATION: texture( Assets.Sprites.ELEMENTAL ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 12x14 frame size are exact and the UVs are the sheet's when it loads.
//   * link(Char)/die()/blood() SHADOW CharSprite members (non-virtual here).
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

class NewbornElementalSprite : public MobSprite {
public:
	// Java: public NewbornElementalSprite() (:32-54).
	NewbornElementalSprite();

	// Java: @Override public void link( Char ch ) (:56-60). SHADOW.
	void link(Char& ch);

	// Java: @Override public void die() (:62-66). SHADOW.
	void die();

	// Java: @Override public int blood() (:68-71). SHADOW.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
