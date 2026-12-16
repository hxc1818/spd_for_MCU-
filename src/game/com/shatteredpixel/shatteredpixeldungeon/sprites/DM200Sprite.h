// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM200Sprite
// (SPN v4.0.3)
//
// Faithful port of sprites/DM200Sprite.java (94 lines): the DM-200's animation
// set, its toxic-vent zap, front placement, die burst and the Vault variant.
//
// PORTED: the constructor's animation table, zap()'s call order
// (super.zap(cell)), place()'s bringToFront, die()'s control flow,
// onComplete()'s zap branch, blood(), and the Vault subclass (offset 24).
// REPRESENTATION: texture( Assets.Sprites.DM200 ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 21x18 frame size are exact and the UVs are the sheet's when it loads.
//   * Vault passes 24 to the protected DM200Sprite(int) constructor (Java's
//     virtual texOffset() cannot dispatch from a C++ constructor).
//   * MagicMissile, Speck, Sample, Messages and GLog are unported: the bolt
//     (and its ((DM200)ch).onZapComplete() callback), the wool burst and the
//     "vent" log line are no-ops.
//   * zap(int)/place(int)/die() SHADOW CharSprite members (non-virtual here).
// UNPORTED DEPENDENCIES: MagicMissile, Speck, Sample,
// Messages, GLog.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class DM200Sprite : public MobSprite {
public:
	// Java: public DM200Sprite() (:30-53).
	DM200Sprite();

	// Java: public void zap(int cell) (:62-78). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void place(int cell) (:80-85). SHADOW.
	void place(int cell);

	// Java: @Override public void die() (:87-91). SHADOW.
	void die();

	// Java: @Override public void onComplete(Animation anim) (:93-100).
	void onComplete(Animation& anim) override;

	// Java: @Override public int blood() (:102-105). SHADOW.
	int blood();

	// Java: public static class Vault extends DM200Sprite (:107-114).
	// Declared here and defined after the class because a nested class cannot
	// derive from its still-incomplete enclosing class.
	class Vault;

protected:
	// C++ stand-in for Java's constructor calling the virtual texOffset().
	explicit DM200Sprite(int texOffset);

	// Java: protected int texOffset() (:55-57).
	virtual int texOffset();
};

// Java: public static class Vault extends DM200Sprite (:107-114).
class DM200Sprite::Vault : public DM200Sprite {
public:
	Vault();

protected:
	int texOffset() override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
