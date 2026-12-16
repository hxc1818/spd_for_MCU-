// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GolemSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GolemSprite.java (120 lines): the golem's animation
// set, its teleport particle emitter and the zap-returns-to-idle completion.
//
// PORTED: the constructor's animation table, link()/update()/kill()'s emitter
// bookkeeping, teleParticles(boolean), play(Animation, boolean)'s emitter
// reset, onComplete()'s die burst guard and zap branch, and blood().
// REPRESENTATION: texture( Assets.Sprites.GOLEM ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 17x19 frame size are exact and the UVs are the sheet's when it loads.
//   * NAME DEVIATION: Java has both the `teleParticles` field and a
//     teleParticles(boolean) method; the field is teleParticles_.
//   * play(Animation, boolean) SHADOWS MovieClip::play(anim, force); a using
//     keeps CharSprite::play(anim) visible. The body calls MovieClip::play
//     explicitly, exactly Java's super.play(anim, force).
//   * ElmoParticle and the emitter pool are unported, so teleParticles_ is
//     always null and the particle branches are inert; MagicMissile and Sample
//     in zap() are unported too, and ((Golem)ch).onZapComplete() is the bolt's
//     callback, so it is not called here.
// UNPORTED DEPENDENCIES: ElmoParticle, emitter pool,
// MagicMissile, Sample.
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

class GolemSprite : public MobSprite {
public:
	// Java: public GolemSprite() (:40-59).
	GolemSprite();

	// Java: @Override public void link(Char ch) (:61-68).
	void link(Char& ch);

	// Java: @Override public void update() (:70-77).
	void update() override;

	// Java: @Override public void kill() (:79-86).
	void kill() override;

	// Java: public void teleParticles(boolean value) (:88-90).
	void teleParticles(bool value);

	// Java: @Override public synchronized void play(Animation anim,
	// boolean force) (:92-95). No locks in the single-threaded port.
	using CharSprite::play;
	void play(const spd::Ref<Animation>& anim, bool force);

	// Java: @Override public int blood() (:97-100). SHADOW.
	int blood();

	// Java: public void zap(int cell) (:102-118). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void onComplete(Animation anim) (:120-131).
	void onComplete(Animation& anim) override;

private:
	// Java: private Emitter teleParticles; (:38). NAME DEVIATION:
	// teleParticles_.
	watabou::noosa::particles::Emitter* teleParticles_ = nullptr;

	// Java: private boolean died = false; (:120)
	bool died = false;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
