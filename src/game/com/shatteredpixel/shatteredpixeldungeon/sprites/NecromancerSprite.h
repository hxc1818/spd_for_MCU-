// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.NecromancerSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/NecromancerSprite.java (148 lines): the
// necromancer's animation set, its summoning-bones emitter bookkeeping and its
// charge/idle handshake with the Necromancer mob.
//
// PORTED: the constructor's animation table (idle() entry, attack = zap
// clone), link()'s summoning zap, update()'s emitter visibility,
// die()/kill()/cancelSummoning()/finishSummoning()/charge(), zap()'s emitter
// setup and onComplete()'s zap branch (charge while summoning, otherwise
// onZapComplete + idle).
// REPRESENTATION: texture( Assets.Sprites.NECRO ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 16x16 frame size are exact and the UVs are the sheet's when it loads.
//   * Java tests `ch instanceof Necromancer`; the port has -fno-rtti and keys
//     off Char::javaClassName() (MimicSprite's pattern), accepting both
//     Necromancer and its ported subclass SpectralNecromancer, exactly like
//     instanceof.
//   * The emitter pool is unported, so CellEmitter::get() returns null without
//     a scene and the particle pour/burst are skipped. The BONES/CHARGEUP
//     sounds are real (Sample is ported).
//   * link()/die()/zap(int) SHADOW CharSprite members (non-virtual here).
// UNPORTED DEPENDENCIES: Speck particles (the types
// exist, the scene emitter pool does not).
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

class NecromancerSprite : public MobSprite {
public:
	// Java: public NecromancerSprite() (:39-63).
	NecromancerSprite();

	// Java: @Override public void link(Char ch) (:65-71). SHADOW.
	void link(Char& ch);

	// Java: @Override public void update() (:73-79).
	void update() override;

	// Java: @Override public void die() (:81-87). SHADOW.
	void die();

	// Java: @Override public void kill() (:89-95).
	void kill() override;

	// Java: public void cancelSummoning() (:97-101).
	void cancelSummoning();

	// Java: public void finishSummoning() (:103-112).
	void finishSummoning();

	// Java: public void charge() (:114-116).
	void charge();

	// Java: @Override public void zap(int cell) (:118-130). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void onComplete(Animation anim) (:132-147).
	void onComplete(Animation& anim) override;

private:
	// Java: private Animation charging; (:36)
	spd::Ref<Animation> charging;
	// Java: private Emitter summoningBones; (:37) -- borrowed from the scene
	// group, like every ported emitter field.
	watabou::noosa::particles::Emitter* summoningBones = nullptr;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
