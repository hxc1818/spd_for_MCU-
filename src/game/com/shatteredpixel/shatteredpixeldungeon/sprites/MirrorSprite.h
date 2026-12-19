// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.MirrorSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/MirrorSprite.java (71 lines): the mirror image's
// animation set, rebuilt from the hero's tier film for a given armor tier.
//
// PORTED: updateArmor(int tier) (idle/run/die/attack tables from
// HeroSprite::tiers()), link()'s call order, the no-op bloodBurstA and
// updateArmor()'s control flow.
// REPRESENTATION: the texture resolves through Texture::get (the BitmapCache
// HAL loader). MirrorImage is ported, but its act() does not push armTier into
// the sprite, so link()'s updateArmor() reads no armTier and keeps the tier-0
// animations, documented at the call site.
// bloodBurstA SHADOWS CharSprite::bloodBurstA (non-virtual here).
// UNPORTED DEPENDENCIES: none in this class; the armTier push is the
// documented seam.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/utils/PointF.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class MirrorSprite : public MobSprite {
public:
	// Java (:34-36).
	static constexpr int FRAME_WIDTH = 12;
	static constexpr int FRAME_HEIGHT = 15;

	// Java: public MirrorSprite() (:38-43).
	MirrorSprite();

	// Java: @Override public void link(Char ch) (:45-49).
	void link(Char& ch);

	// Java: @Override public void bloodBurstA(PointF from, int damage)
	// (:51-54). SHADOW.
	void bloodBurstA(const watabou::utils::PointF& from, int damage);

	// Java: public void updateArmor() (:56-58).
	void updateArmor();

	// Java: public void updateArmor(int tier) (:60-79).
	void updateArmor(int tier);
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
