// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.WarlockSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   WarlockSprite.java (81 lines)
//
// WHAT THIS IS: the warlock's animation set, its shadow-bolt zap and the
// zap-completion return to idle.
//
// PORTED: the constructor's animation table (fps, loop flags and frame ids,
// zap cloned from attack), zap()'s call order and onComplete()'s zap branch.
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.WARLOCK ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film comes from SpritesAMFrames.h,
// so frame ids and the 12x15 frame size are exact and the UVs are the sheet's when it loads.
//   * MagicMissile bolt spawning, the ((Warlock)ch).onZapComplete() callback
//     and Sample are effect/audio wiring the sprites batch does not do (the
//     same split every existing sprite port documents). The animation half of
//     zap() is preserved.
//   * zap(int) SHADOWS CharSprite::zap (non-virtual here).
//
// UNPORTED DEPENDENCIES: MagicMissile, Sample.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class WarlockSprite : public MobSprite {
public:
	WarlockSprite();

	// Java: @Override public void zap( int cell ) (:54-69). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void onComplete( Animation anim ) (:71-78).
	void onComplete(Animation& anim) override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
