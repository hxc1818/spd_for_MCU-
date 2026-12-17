// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.AfterImageSprite
// (SPN v4.0.3)
//
// Faithful port of the nested
//   actors/hero/abilities/duelist/Feint.java:
//   public static class AfterImage extends Mob { ...
//       public static class AfterImageSprite extends MirrorSprite (:252-277)
//
// WHAT THIS IS: the fading mirror image the Duelist's Feint leaves behind.
// It keeps MirrorSprite's hero-tier animation table and 12x15 frame geometry,
// forces the heroic armor tier (6), runs at 60% alpha, and on die() starts a
// 3-second fade instead of interrupting the current animation, erasing itself
// when the fade completes.
//
// PORTED: updateArmor()'s fixed tier, resetColor()'s super call + 0.6 alpha,
// and die()'s parent-guarded AlphaTweener that calls killAndErase().
//
// NESTING: Java declares this class inside Feint.AfterImage. The C++
// AfterImage (actors/hero/abilities/duelist/Feint.{h,cpp}) stores its sprite
// as a dotted Mob::spriteClass name, so the sprite lives here as a top-level
// class.
// REGISTRY: Mob.cpp's kSpriteRegistry maps "Feint$AfterImage$AfterImageSprite"
// to this class (the Java nested name keeps its '$' spelling). Feint.cpp's
// AfterImage::sprite() and act() still refuse on a non-null sprite: that file
// is lane C's, and its guard can drop now that the sprite class exists.
//
// SHADOWS (C++ methods are non-virtual in this port): updateArmor() hides
// MirrorSprite::updateArmor(), and die() hides CharSprite::die() -- Java's
// die() deliberately does NOT call super.die() so the fake attack animation
// keeps playing during the fade. resetColor() hides CharSprite::resetColor().
//
// UNPORTED DEPENDENCIES: none (MirrorImage and the hero sheets fall back
// headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MirrorSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class AfterImageSprite : public MirrorSprite {
public:
	// Java has no explicit constructor; the implicit default runs
	// MirrorSprite().
	AfterImageSprite() = default;

	// Java: @Override public void updateArmor() (:253-256). SHADOW.
	// The using keeps MirrorSprite's updateArmor(int) visible, like Java.
	using MirrorSprite::updateArmor;
	void updateArmor();

	// Java: @Override public void resetColor() (:258-262). SHADOW.
	void resetColor();

	// Java: @Override public void die() (:264-276). SHADOW.
	void die();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
