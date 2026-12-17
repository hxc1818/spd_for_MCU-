// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.PylonSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/PylonSprite.java (103 lines): the pylon's two idle
// states, its die burst, front placement, attack flash and blood colour.
//
// PORTED: the constructor's animation table (activeIdle, run/attack = idle
// clones; perspectiveRaise = 5/16, renderShadow = false), link()'s enemy
// activation, place()'s bringToFront, activate()'s idle swap, play()'s die
// branch (turn right, blast burst), onComplete()'s attack flash and blood().
// REPRESENTATION: texture( Assets.Sprites.PYLON ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 10x20 frame size are exact and the UVs are the sheet's when it loads.
//   * Java tests `ch instanceof Pylon`; the port has -fno-rtti and keys off
//     Char::javaClassName() (MimicSprite's pattern). Pylon has no subclasses.
//   * The emitter pool is unported, so emitter() is null without a scene and
//     the BlastParticle burst is skipped. The BLAST sound is real (Sample is
//     ported).
//   * link(Char)/place(int)/play(Animation)/blood() SHADOW CharSprite members
//     (non-virtual here).
// UNPORTED DEPENDENCIES: emitter pool.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class PylonSprite : public MobSprite {
public:
	// Java: public PylonSprite() (:35-59).
	PylonSprite();

	// Java: @Override public void link(Char ch) (:61-68). SHADOW.
	void link(Char& ch);

	// Java: @Override public void place(int cell) (:70-74). SHADOW.
	void place(int cell);

	// Java: public void activate() (:76-79).
	void activate();

	// Java: @Override public void play(Animation anim) (:81-89). SHADOW.
	void play(const spd::Ref<Animation>& anim);

	// Java: @Override public void onComplete(Animation anim) (:91-97).
	void onComplete(Animation& anim) override;

	// Java: @Override public int blood() (:99-102). SHADOW.
	int blood();

private:
	// Java: private Animation activeIdle; (:33)
	spd::Ref<Animation> activeIdle;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
