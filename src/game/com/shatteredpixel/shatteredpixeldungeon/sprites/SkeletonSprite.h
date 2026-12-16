// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SkeletonSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   SkeletonSprite.java (88 lines)
//
// WHAT THIS IS: the skeleton's animation set, its bone-burst death and the
// nested Vault variant (a taller film with a frame offset, "1px taller due to
// beard").
//
// PORTED: the constructor's animation table (fps, loop flags and frame ids,
// including the texOffset/texHeight shift), die()'s heroFOV-gated bone burst
// and blood().
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.SKELETON ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film slices it
// (SpritesAMFrames.h's grid otherwise), so
// frame ids and the 12x15 (Vault 12x16) frame size are exact and only the UVs
// are placeholders.
//   * Java's constructor reads the virtual texOffset()/texHeight(); C++ cannot
//     dispatch to a subclass override from a base constructor, so the base
//     constructor takes both values (the ElementalSprite pattern). The two
//     methods stay virtual for the Vault subclass.
//   * The emitter pool is unported (emitter() is null headless), so the bone
//     burst is guarded; the heroFOV read that gates it is real.
//   * die() SHADOWS MobSprite::die (non-virtual here).
//
// UNPORTED DEPENDENCIES: emitter pool, Speck particles.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class SkeletonSprite : public MobSprite {
public:
	SkeletonSprite();

	// Java: @Override public void die() (:61-68). SHADOW.
	void die();

	// Java: @Override public int blood() (:70-73). SHADOW.
	int blood();

	// Java: public static class Vault extends SkeletonSprite (:75-88).
	class Vault;

protected:
	// C++ stand-in for Java's constructor calling the virtual
	// texOffset()/texHeight().
	SkeletonSprite(int texOffset, int texHeight);

	// Java: protected int texOffset() (:50-52).
	virtual int texOffset();
	// Java: protected int texHeight() (:54-56).
	virtual int texHeight();
};

// Java: public static class Vault extends SkeletonSprite (:75-88).
class SkeletonSprite::Vault : public SkeletonSprite {
public:
	Vault();

protected:
	int texOffset() override;
	int texHeight() override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
