// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.BlacksmithSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/BlacksmithSprite.java (84 lines): the troll
// blacksmith's animation set and his forge emitter.
//
// PORTED: the constructor's animation table, link()'s emitter setup, update()'s
// visibility propagation and onComplete()'s forge burst gate.
// REPRESENTATION: texture( Assets.Sprites.TROLL ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 13x16 frame size are exact and the UVs are the sheet's when it loads.
//   * NAME DEVIATION: the `emitter` field is emitter_ (Java's emitter() method
//     is inherited from CharSprite).
//   * link(Char) SHADOWS CharSprite::link (non-virtual in this port).
//   * The emitter pool is unported, so CharSprite::emitter() is null and every
//     emitter branch is inert. parent.add(emitter) needs a Ref<Gizmo> that a
//     raw emitter pointer cannot provide, so it is omitted too.
//   * Speck, Music and Sample are unported: the forge particles and the evok
//     sound are no-ops.
// UNPORTED DEPENDENCIES: emitter pool, Speck, Music,
// Sample.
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
	watabou::noosa::particles::Emitter* emitter_ = nullptr;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
