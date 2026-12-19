// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.BlacksmithSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/BlacksmithSprite.java (84 lines): the troll
// blacksmith's animation set and his forge emitter.
//
// PORTED: the constructor's animation table, link()'s emitter setup, update()'s
// visibility propagation and onComplete()'s forge burst gate (Speck.FORGE)
// with the EVOKE sample gated on unpaused music.
// REPRESENTATION: texture( Assets.Sprites.TROLL ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 13x16 frame size are exact and the UVs are the sheet's when it loads.
//   * NAME DEVIATION: the `emitter` field is emitter_ (Java's emitter() method
//     is inherited from CharSprite). It is a spd::Ref so the sprite can own the
//     freshly-created emitter before parent.add() adopts it.
//   * link(Char) SHADOWS CharSprite::link (non-virtual in this port).
//   * CharSprite::emitter() returns null without a live GameScene; every
//     emitter branch is guarded for that headless case.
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

class BlacksmithSprite : public MobSprite {
public:
	// Java: public BlacksmithSprite() (:32-51).
	BlacksmithSprite();

	// Java: @Override public void link(Char ch) (:53-62).
	void link(Char& ch);

	// Java: @Override public void update() (:64-72).
	void update() override;

	// Java: @Override public void onComplete(Animation anim) (:74-83).
	void onComplete(Animation& anim) override;

private:
	// Java: private Emitter emitter; (:30). NAME DEVIATION: emitter_.
	spd::Ref<watabou::noosa::particles::Emitter> emitter_;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
