// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.SpinnerSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   SpinnerSprite.java (96 lines)
//
// WHAT THIS IS: the spinner's animation set, its back-of-the-wall link, the
// web-shot zap and its run-after-zap completion.
//
// PORTED: the constructor (perspectiveRaise = 0 included), the animation
// table with zap cloned from attack, link()'s sendToBack and renderShadow
// reset, zap()'s call order, onComplete()'s zap->run transition and blood().
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.SPINNER ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film comes from SpritesAMFrames.h,
// so frame ids and the 16x16 frame size are exact and the UVs are the sheet's when it loads.
//   * CharSprite has no `aura` field (the Aura gizmo is unported), so the
//     second sendToBack is skipped.
//   * MagicMissile bolt spawning (and with it the ((Spinner)ch).shootWeb()
//     callback) and Sample are effect/audio wiring the sprites batch does not
//     do; the animation half of zap() is preserved.
//   * link()/zap(int) SHADOW their non-virtual CharSprite members.
//
// UNPORTED DEPENDENCIES: MagicMissile, Sample, aura.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class SpinnerSprite : public MobSprite {
public:
	SpinnerSprite();

	// Java: @Override public void link(Char ch) (:49-59). SHADOW.
	void link(Char& ch);

	// Java: public void zap( int cell ) (:61-75). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void onComplete( Animation anim ) (:77-84).
	void onComplete(Animation& anim) override;

	// Java: @Override public int blood() (:86-89). SHADOW.
	int blood();
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
