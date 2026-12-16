// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.RotHeartSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/RotHeartSprite.java (99 lines): the rotting heart's
// animation set, its toxic cloud emitter, its no-turn rule and its blood
// colour.
//
// PORTED: the constructor's animation table (perspectiveRaise = 0.2f),
// link()'s shadow/cloud setup, turnTo()'s no-op, update()/die()'s emitter
// guards and blood().
// REPRESENTATION: texture( Assets.Sprites.ROT_HEART ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 16x16 frame size are exact and the UVs are the sheet's when it loads.
//   * The emitter pool is unported, so cloud is null without a scene and the
//     Speck.TOXIC pour is skipped.
//   * link(Char)/die()/turnTo(...)/blood() SHADOW CharSprite members
//     (non-virtual here).
// UNPORTED DEPENDENCIES: emitter pool, Speck particles.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class RotHeartSprite : public MobSprite {
public:
	// Java: public RotHeartSprite() (:35-57).
	RotHeartSprite();

	// Java: @Override public void link( Char ch ) (:59-69). SHADOW.
	void link(Char& ch);

	// Java: @Override public void turnTo(int from, int to) (:71-74). SHADOW.
	void turnTo(int from, int to);

	// Java: @Override public void update() (:76-84).
	void update() override;

	// Java: @Override public void die() (:86-93). SHADOW.
	void die();

	// Java: @Override public int blood() (:95-98). SHADOW.
	int blood();

private:
	// Java: private Emitter cloud; (:33) -- borrowed from the scene.
	watabou::noosa::particles::Emitter* cloud = nullptr;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
