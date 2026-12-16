// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SpawnerSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   SpawnerSprite.java (82 lines)
//
// WHAT THIS IS: the demon-spawner's animation set, its bobbing placement, its
// splash death and its "no blood burst once dead" guard.
//
// PORTED: the constructor (perspective/shadow geometry included), the
// idle/run/attack/die clone table, place()'s baseY capture, update()'s
// sine bob, die()'s splash + killAndErase and bloodBurstA()'s alive guard.
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.SPAWNER ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film comes from SpritesAMFrames.h,
// so frame ids and the 16x16 frame size are exact and the UVs are the sheet's when it loads.
//   * place()/die()/bloodBurstA() SHADOW their non-virtual CharSprite members.
//   * `alive` is Gizmo's flag (the Java field lives on Gizmo too), so the
//     guard is exact.
//
// UNPORTED DEPENDENCIES: none (the sheet falls back headlessly).
#pragma once

#include <limits>

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class SpawnerSprite : public MobSprite {
public:
	SpawnerSprite();

	// Java: @Override public void place(int cell) (:54-58). SHADOW.
	void place(int cell);

	// Java: @Override public void update() (:60-68).
	void update() override;

	// Java: @Override public void die() (:70-74). SHADOW.
	void die();

	// Java: @Override public void bloodBurstA(PointF from, int damage) (:76-81).
	// SHADOW.
	void bloodBurstA(const watabou::utils::PointF& from, int damage);

private:
	// Java: private float baseY = Float.NaN; (:52)
	float baseY = std::numeric_limits<float>::quiet_NaN();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
