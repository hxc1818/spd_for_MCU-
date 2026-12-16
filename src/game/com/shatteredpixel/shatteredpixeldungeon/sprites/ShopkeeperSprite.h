// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.ShopkeeperSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/ShopkeeperSprite.java (65 lines): the shopkeeper's
// animation table and the coin particle that pops out each idle loop.
//
// PORTED: the constructor's animation table (run/attack = idle clones, idle()
// entry) and onComplete()'s coin reset (position, colour, size, lifespan,
// upward speed and gravity).
// REPRESENTATION: texture( Assets.Sprites.KEEPER ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 14x14 frame size are exact and the UVs are the sheet's when it loads.
//   * The coin is a Ref because Java's field and the parent group share the
//     same object; the parent owns it too, exactly like Java's two references.
//   * Java adds the coin to parent unconditionally; a headless sprite has no
//     parent, so the add is guarded.
// UNPORTED DEPENDENCIES: none (the sheet falls back headlessly).
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/noosa/particles/PixelParticle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class ShopkeeperSprite : public MobSprite {
public:
	// Java: public ShopkeeperSprite() (:32-49).
	ShopkeeperSprite();

	// Java: @Override public void onComplete( Animation anim ) (:51-64).
	void onComplete(Animation& anim) override;

private:
	// Java: private PixelParticle coin; (:30)
	spd::Ref<watabou::noosa::particles::PixelParticle> coin;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
