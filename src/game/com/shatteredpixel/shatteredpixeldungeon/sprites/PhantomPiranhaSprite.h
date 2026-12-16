// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.PhantomPiranhaSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/PhantomPiranhaSprite.java (110 lines): the phantom
// piranha's animation set (frame offset 21 of the piranha sheet), its sparkle
// emitter bookkeeping and the attack-complete water ripple.
//
// PORTED: the constructor's animation table (renderShadow = false,
// perspectiveRaise = 0.2f), link()'s sparkle emitter creation, update()/die()/
// kill()'s emitter guards, and onComplete()'s attack ripple branch.
// REPRESENTATION: texture( Assets.Sprites.PIRANHA ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 12x16 frame size are exact and the UVs are the sheet's when it loads.
//   * The emitter pool is unported, so sparkles is null without a scene and
//     the Speck.LIGHT pour is skipped.
//   * GameScene.ripple is unported; the branch body is a documented no-op.
//   * link(Char) SHADOWS CharSprite::link (non-virtual here).
// UNPORTED DEPENDENCIES: emitter pool, Speck particles,
// GameScene.ripple.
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

class PhantomPiranhaSprite : public MobSprite {
public:
	// Java: public PhantomPiranhaSprite() (:36-61).
	PhantomPiranhaSprite();

	// Java: @Override public void link(Char ch) (:63-72). SHADOW.
	void link(Char& ch);

	// Java: @Override public void update() (:74-81).
	void update() override;

	// Java: @Override public void die() (:83-90). SHADOW.
	void die();

	// Java: @Override public void kill() (:92-99).
	void kill() override;

	// Java: @Override public void onComplete( MovieClip.Animation anim )
	// (:101-108).
	void onComplete(Animation& anim) override;

private:
	// Java: private Emitter sparkles; (:34) -- borrowed from the scene.
	watabou::noosa::particles::Emitter* sparkles = nullptr;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
