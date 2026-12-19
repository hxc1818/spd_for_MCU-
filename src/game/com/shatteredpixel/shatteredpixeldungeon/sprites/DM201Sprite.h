// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM201Sprite
// (SPN v4.0.3)
//
// Faithful port of sprites/DM201Sprite.java (85 lines): the DM-201's animation
// set (frame offset 12 of the DM-200 sheet), its corrosion zap, front
// placement and die burst.
//
// PORTED: the constructor's animation table, place()'s bringToFront, die()'s
// wool burst, zap()'s corrosion bolt with the GAS + MISS samples and its
// ((DM201)ch).onZapComplete() callback, onComplete()'s zap branch and blood().
// REPRESENTATION: texture( Assets.Sprites.DM200 ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 21x18 frame size are exact and the UVs are the sheet's when it loads.
// SEAM: GLog.w( Messages.get( DM201.class, "vent" ) ) -- the mob's message
// class lives outside this lane (actors/mobs/DM201).
// zap(int)/place(int)/die() SHADOW CharSprite members (non-virtual here).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class DM201Sprite : public MobSprite {
public:
	// Java: public DM201Sprite() (:30-50).
	DM201Sprite();

	// Java: @Override public void place(int cell) (:52-57). SHADOW.
	void place(int cell);

	// Java: @Override public void die() (:59-63). SHADOW.
	void die();

	// Java: public void zap(int cell) (:65-83). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void onComplete(Animation anim) (:85-92).
	void onComplete(Animation& anim) override;

	// Java: @Override public int blood() (:94-97). SHADOW.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
