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
// REPRESENTATION: texture( Assets.Sprites.ELEMENTAL ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 12x14 frame size are exact and only the UVs are placeholders.
//   * link(Char)/die()/blood() SHADOW CharSprite members (non-virtual here).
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
