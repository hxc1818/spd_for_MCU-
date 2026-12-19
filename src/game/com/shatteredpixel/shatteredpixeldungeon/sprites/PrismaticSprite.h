// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.PrismaticSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/PrismaticSprite.java (55 lines): the prismatic
// hero-copy's shifting rainbow tint, applied on construction and re-applied
// every frame unless the sprite is flashing.
//
// PORTED: the constructor's tint formula over Game.timeTotal, updateArmor()'s
// armTier read and update()'s per-frame tint.
// REPRESENTATION:
//   * MirrorSprite is ported; its updateArmor() reads a tier that MirrorImage
//     would provide, but the push is not wired. PrismaticImage IS ported, so
//     the cast is done through its JVM class name (-fno-rtti): a null ch NPEs
//     and a non-image throws ClassCastException, exactly like Java's cast.
//   * updateArmor() SHADOWS MirrorSprite::updateArmor() (non-virtual here);
//     the using-declaration keeps the int overload visible. MirrorSprite::link()
//     calls updateArmor() statically, so a linked PrismaticSprite keeps the
//     tier-0 set: Java's virtual dispatch would pick this armTier overload.
//     That is the accepted shadow limitation (MirrorImage's own tier path has
//     the same unwired push), not a new one.
// UNPORTED DEPENDENCIES: none in this class; the armTier push is the
// documented seam.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MirrorSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class PrismaticSprite : public MirrorSprite {
public:
	// Java: public PrismaticSprite() (:29-36).
	PrismaticSprite();

	// Java: @Override public void updateArmor() (:38-41). SHADOW.
	using MirrorSprite::updateArmor;
	void updateArmor();

	// Java: @Override public void update() (:43-53).
	void update() override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
