// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.GnollGeomancerSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GnollGeomancerSprite.java (122 lines): the gnoll
// geomancer's animation set, its statue form (rock armor swaps the frame
// offset) and its earth-armor emitter.
//
// PORTED: updateAnims()'s two animation tables (statue offset 21), link(),
// setupArmor()/loseArmor(), update(), die(), kill(), onComplete(), idle() and
// blood().
// REPRESENTATION: texture( Assets.Sprites.GNOLL_GEOMANCER ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 12x16 frame size are exact and the UVs are the sheet's when it loads.
//   * The GnollGeomancer mob (and GnollGeomancer.RockArmor) is unported, so
//     link()'s sapper/rock-armor checks and idle()'s armor check are
//     documented no-ops; the isStatue state and its animation swap stay.
//   * idle() SHADOWS CharSprite::idle (non-virtual here). link(Char) and die()
//     shadow too.
//   * The emitter pool is unported, so earthArmor is always null and its
//     branches are inert; EarthParticle is unported too.
// UNPORTED DEPENDENCIES: GnollGeomancer, emitter pool,
// EarthParticle.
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

class GnollGeomancerSprite : public MobSprite {
public:
	// Java: public GnollGeomancerSprite() (:31-39).
	GnollGeomancerSprite();

	// Java: @Override public void link(Char ch) (:41-50).
	void link(Char& ch);

	// Java: public void setupArmor() (:65-75).
	void setupArmor();

	// Java: public void loseArmor() (:77-82).
	void loseArmor();

	// Java: @Override public void update() (:84-92).
	void update() override;

	// Java: @Override public void die() (:94-101). SHADOW.
	void die();

	// Java: @Override public void kill() (:103-111).
	void kill() override;

	// Java: @Override public void onComplete(Animation anim) (:113-119).
	void onComplete(Animation& anim) override;

	// Java: @Override public void idle() (:121-128).
	void idle();

	// Java: @Override public int blood() (:130-133). SHADOW.
	int blood();

	// Java: boolean isStatue = false; (:25) -- package-private, public here
	// like the other sprite fields.
	bool isStatue = false;

private:
	// Java: private void updateAnims() (:52-63).
	void updateAnims();

	// Java: private Emitter earthArmor; (:27)
	watabou::noosa::particles::Emitter* earthArmor = nullptr;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
