// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.FetidRatSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/FetidRatSprite.java (73 lines): the fetid rat's
// animation set (frames 32-46 of the rat sheet) and its stench cloud.
//
// PORTED: the constructor's animation table and link()/update()/kill()'s
// cloud bookkeeping.
// REPRESENTATION: texture( Assets.Sprites.RAT ) is omitted (Assets unported);
// the film is the headless one from SpritesAMFrames.h, so frame ids and the
// 16x15 frame size are exact and only the UVs are placeholders.
// link(Char) SHADOWS CharSprite::link (non-virtual here). The emitter pool is
// unported, so CharSprite::emitter() is null and the cloud is inert; Speck is
// unported too.
// UNPORTED DEPENDENCIES: Assets (texture), emitter pool, Speck.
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

class FetidRatSprite : public MobSprite {
public:
	// Java: public FetidRatSprite() (:29-51).
	FetidRatSprite();

	// Java: @Override public void link(Char ch) (:53-62).
	void link(Char& ch);

	// Java: @Override public void update() (:64-72).
	void update() override;

	// Java: @Override public void kill() (:74-82).
	void kill() override;

private:
	// Java: private Emitter cloud; (:27)
	watabou::noosa::particles::Emitter* cloud = nullptr;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
