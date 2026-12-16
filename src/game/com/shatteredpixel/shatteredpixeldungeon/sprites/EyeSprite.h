// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.EyeSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/EyeSprite.java (128 lines): the evil eye's
// animation set (idle/charging/run/attack/die), its charge particle emitter
// and its death-gaze completion.
//
// PORTED: the constructor's animation table, link()'s beamCharged check,
// update()/die()/kill()'s emitter guards, charge(), play()'s charging gate,
// zap()'s zapPos capture, and onComplete()'s zap/die branches (including
// Eye::deathGaze() and Actor::next()).
// REPRESENTATION: texture( Assets.Sprites.EYE ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 16x18 frame size are exact and the UVs are the sheet's when it loads.
//   * The emitter pool is unported, so chargeParticles is always null and its
//     branches are inert; MagicMissile.MagicParticle is unported too.
//   * play(Animation) and zap(int) SHADOW CharSprite members (non-virtual
//     here); zap(int) forwards to CharSprite::zap.
//   * Beam.DeathRay and Sample are unported, so the beam and the ray sound in
//     onComplete() are no-ops.
//   * The Eye mob IS ported, so beamCharged/deathGaze() are reached through a
//     javaClassName check -- the port's -fno-rtti stand-in for Java's cast.
// UNPORTED DEPENDENCIES: emitter pool, MagicMissile,
// Beam, Sample.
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

class EyeSprite : public MobSprite {
public:
	// Java: public EyeSprite() (:39-62).
	EyeSprite();

	// Java: @Override public void link(Char ch) (:64-75).
	void link(Char& ch);

	// Java: @Override public void update() (:77-85).
	void update() override;

	// Java: @Override public void die() (:87-93). SHADOW.
	void die();

	// Java: @Override public void kill() (:95-101).
	void kill() override;

	// Java: public void charge(int pos) (:103-107).
	void charge(int pos);

	// Java: @Override public void play(Animation anim) (:109-113). SHADOW.
	void play(const spd::Ref<Animation>& anim);

	// Java: @Override public void zap(int pos) (:115-119). SHADOW.
	using CharSprite::zap;
	void zap(int pos);

	// Java: @Override public void onComplete(Animation anim) (:121-134).
	void onComplete(Animation& anim) override;

private:
	// Java (:31-36). `charging` does not collide with charge(int).
	int zapPos = 0;
	spd::Ref<Animation> charging;
	watabou::noosa::particles::Emitter* chargeParticles = nullptr;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
