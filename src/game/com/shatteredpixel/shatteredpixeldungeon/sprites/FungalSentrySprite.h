// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.FungalSentrySprite
// (SPN v4.0.3)
//
// Faithful port of sprites/FungalSentrySprite.java (75 lines): the fungal
// sentry's animation set, its melee/ranged attack split and the zap
// completion.
//
// PORTED: the constructor's animation table, attack()'s adjacency split (via
// Level::adjacent), onComplete()'s zap branch and control flow, turnTo()'s
// no-op and blood().
// REPRESENTATION: texture( Assets.Sprites.FUNGAL_SENTRY ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 18x18 frame size are exact and the UVs are the sheet's when it loads.
// MagicMissile is unported: the poison bolt is not spawned, and
// ch.onAttackComplete() (Char-level, so no mob cast is needed) runs directly at
// the end of the zap animation instead of on the bolt's arrival.
// UNPORTED DEPENDENCIES: MagicMissile.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class FungalSentrySprite : public MobSprite {
public:
	// Java: public FungalSentrySprite() (:26-46).
	FungalSentrySprite();

	// Java: @Override public void attack(int cell) (:49-58). SHADOW.
	using CharSprite::attack;
	void attack(int cell);

	// Java: @Override public void onComplete(Animation anim) (:60-73).
	void onComplete(Animation& anim) override;

	// Java: @Override public void turnTo(int from, int to) (:75-78).
	void turnTo(int from, int to);

	// Java: @Override public int blood() (:80-83). SHADOW.
	int blood();

private:
	// Java: private int cellToAttack; (:28)
	int cellToAttack = 0;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
