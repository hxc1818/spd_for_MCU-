// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.PiranhaSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/PiranhaSprite.java (70 lines): the piranha's
// animation set, its shadow-less water placement and the attack-complete
// water ripple.
//
// PORTED: the constructor's animation table (renderShadow = false,
// perspectiveRaise = 0.2f), link()'s shadow reset, and onComplete()'s attack
// ripple branch.
// REPRESENTATION: texture( Assets.Sprites.PIRANHA ) is omitted (Assets
// unported); the film is the headless one from SpritesAMFrames.h, so frame ids
// and the 12x16 frame size are exact and only the UVs are placeholders.
// GameScene.ripple is unported (GameScene has no ripple in this build), so the
// branch body is a documented no-op.
//   * link(Char) SHADOWS CharSprite::link (non-virtual here).
// UNPORTED DEPENDENCIES: Assets (texture), GameScene.ripple.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class PiranhaSprite : public MobSprite {
public:
	// Java: public PiranhaSprite() (:31-54).
	PiranhaSprite();

	// Java: @Override public void link(Char ch) (:56-60). SHADOW.
	void link(Char& ch);

	// Java: @Override public void onComplete( Animation anim ) (:62-69).
	void onComplete(Animation& anim) override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
