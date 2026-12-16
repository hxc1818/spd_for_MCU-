// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM100Sprite
// (SPN v4.0.3)
//
// Faithful port of sprites/DM100Sprite.java (113 lines): the DM-100's
// animation set, its lightning zap (eye origin), the zap-returns-to-idle
// completion and the Vault variant.
//
// PORTED: the constructor's animation table, zap()'s call order
// (super.zap(ch.pos), flash()), die()'s control flow, onComplete()'s zap
// branch, blood(), and the Vault subclass (frame offset 16).
// REPRESENTATION: texture( Assets.Sprites.DM100 ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 16x14 frame size are exact and the UVs are the sheet's when it loads.
//   * Java's virtual texOffset() is read from a constructor, where C++ cannot
//     dispatch to a subclass override. Vault therefore passes 16 to the
//     protected DM100Sprite(int) constructor; texOffset() is kept and
//     overridden as documentation of the same value.
//   * Lightning, Speck and Sample are unported: the bolt (and its eye-origin
//     math) and the wool burst are no-ops, so zap() keeps only the animation
//     half.
//   * zap(int)/die() SHADOW CharSprite members (non-virtual here).
// UNPORTED DEPENDENCIES: Lightning, Speck, Sample.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class DM100Sprite : public MobSprite {
public:
	// Java: public DM100Sprite() (:32-56).
	DM100Sprite();

	// Java: public void zap(int pos) (:63-94). SHADOW.
	using CharSprite::zap;
	void zap(int pos);

	// Java: @Override public void die() (:96-100). SHADOW.
	void die();

	// Java: @Override public void onComplete(Animation anim) (:102-109).
	void onComplete(Animation& anim) override;

	// Java: @Override public int blood() (:111-114). SHADOW.
	int blood();

	// Java: public static class Vault extends DM100Sprite (:117-124).
	// Declared here and defined after the class because a nested class cannot
	// derive from its still-incomplete enclosing class.
	class Vault;

protected:
	// C++ stand-in for Java's constructor calling the virtual texOffset().
	explicit DM100Sprite(int texOffset);

	// Java: protected int texOffset() (:58-60).
	virtual int texOffset();
};

// Java: public static class Vault extends DM100Sprite (:117-124).
class DM100Sprite::Vault : public DM100Sprite {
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
