// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.NecroSkeletonSprite
// (SPN v4.0.3)
//
// Faithful port of the nested
//   actors/mobs/Necromancer.java:
//   public static class NecroSkeleton extends Skeleton { ...
//       public static class NecroSkeletonSprite extends SkeletonSprite
//       (:428-440)
//
// WHAT THIS IS: the necromancer's summoned skeleton sprite. It keeps
// SkeletonSprite's animation table and 12x15 SKELETON sheet geometry and only
// dims the sheet with brightness(0.75), re-applied after every resetColor().
//
// PORTED: the constructor's brightness and resetColor()'s super call +
// brightness.
//
// NESTING: Java declares this class inside the NecroSkeleton mob. The C++
// NecroSkeleton (actors/mobs/Necromancer.{h,cpp}) stores its sprite as a
// dotted Mob::spriteClass name, so the sprite lives here as a top-level
// class.
// REGISTRY: Mob.cpp's kSpriteRegistry maps
// "Necromancer$NecroSkeleton$NecroSkeletonSprite" to this class (the Java
// nested name keeps its '$' spelling).
//
// SHADOW: CharSprite::resetColor() is non-virtual in this port, so
// resetColor() here hides it; calls through a CharSprite* bind the base
// version.
//
// UNPORTED DEPENDENCIES: none (the SKELETON sheet falls back headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/SkeletonSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class NecroSkeletonSprite : public SkeletonSprite {
public:
	// Java: public NecroSkeletonSprite() (:430-433).
	NecroSkeletonSprite();

	// Java: @Override public void resetColor() (:435-439). SHADOW.
	void resetColor();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
