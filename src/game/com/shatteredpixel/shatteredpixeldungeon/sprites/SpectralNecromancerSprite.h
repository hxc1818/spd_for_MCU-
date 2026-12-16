// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.SpectralNecromancerSprite
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/sprites/
//   SpectralNecromancerSprite.java (149 lines)
//
// WHAT THIS IS: the spectral necromancer's animation set (idle/run/zap/
// charging/die), the summoning-particle bookkeeping around its zap, and the
// charge/finish/cancel summoning flow.
//
// PORTED: the constructor's animation table (film offset c = 16, fps, loop
// flags and frame ids, attack cloned from zap, idle() entry), link()'s
// summoning zap, update()'s particle visibility, die()/kill()/
// cancelSummoning() particle teardown, finishSummoning()'s burst-vs-stop,
// charge(), zap()'s call order and onComplete()'s zap branch.
//
// REPRESENTATION DECISIONS: texture( Assets.Sprites.NECRO ) is resolved through Texture::get --
// The sheet resolves through Texture::get; the film comes from SpritesAMFrames.h,
// so frame ids and the 16x16 frame size are exact and the UVs are the sheet's when it loads.
//   * NAME DEVIATION: Java has both the `charging` field and charge(); the
//     field is charging_.
//   * `(Necromancer) ch` has no RTTI: the port tests the dotted class name
//     (Necromancer and its ported subclass SpectralNecromancer) and then
//     static_casts, the DM300Sprite convention.
//   * CellEmitter::get returns null when no GameScene is active; Java would
//     NPE on the next pour, the port skips the (visual-only) pour and the
//     heroFOV read it feeds.
//   * Sample and the ShadowParticle pours are audio/particle wiring; the
//     particle teardown flags are kept.
//   * link()/die()/zap(int) SHADOW non-virtual CharSprite members.
//
// UNPORTED DEPENDENCIES: Sample, GameScene emitter
// pool.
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

class SpectralNecromancerSprite : public MobSprite {
public:
	SpectralNecromancerSprite();

	// Java: @Override public void link(Char ch) (:65-71). SHADOW.
	void link(Char& ch);

	// Java: @Override public void update() (:73-79).
	void update() override;

	// Java: @Override public void die() (:81-88). SHADOW.
	void die();

	// Java: @Override public void kill() (:90-97).
	void kill() override;

	// Java: public void cancelSummoning() (:99-104).
	void cancelSummoning();

	// Java: public void finishSummoning() (:106-115).
	void finishSummoning();

	// Java: public void charge() (:117-119).
	void charge();

	// Java: @Override public void zap(int cell) (:121-133). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void onComplete(Animation anim) (:135-147).
	void onComplete(Animation& anim) override;

private:
	// Java: private Animation charging; (:36). NAME DEVIATION: charging_.
	spd::Ref<Animation> charging_;
	// Java: private Emitter summoningParticles; (:37)
	watabou::noosa::particles::Emitter* summoningParticles = nullptr;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
