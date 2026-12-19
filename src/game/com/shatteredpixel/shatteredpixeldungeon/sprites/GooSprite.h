// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.GooSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/GooSprite.java (189 lines): the Goo boss's
// animation set (idle/run/pump/pumpAttack/attack/die), its pump-up warning
// state and its spray emitter.
//
// PORTED: the constructor's animation table, link()'s low-HP spray, pumpUp(),
// pumpAttack(), play()'s pump gate, spray(boolean), update()'s pump position
// bookkeeping, onComplete()'s pumpAttack/die branches, and blood().
// REPRESENTATION: texture( Assets.Sprites.GOO ) is resolved through Texture::get;
// the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids and the
// 20x14 frame size are exact and the UVs are the sheet's when it loads.
//   * NAME DEVIATIONS: Java has both the `pumpAttack` field and a
//     pumpAttack() method, and both the `spray` field and spray(boolean);
//     they are pumpAttack_ and spray_.
//   * play(Animation) SHADOWS CharSprite::play (non-virtual here); it
//     forwards to CharSprite::play explicitly.
//   * The particle wiring is real (Wave 60): the constructor's spray pours
//     effects::GooParticle::FACTORY, updateEmitters() pours it from every
//     CellEmitter in Goo's field of view, and triggerEmitters() bursts
//     ElmoParticle::FACTORY. CellEmitter::get returns null when no GameScene
//     is active, so a headless run pours nothing there (documented in
//     CellEmitter.h); the CHARGEUP/BURNING sounds are real.
#pragma once

#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/MobSprite.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace sprites {

class GooSprite : public MobSprite {
public:
	// Java: public GooSprite() (:44-76).
	GooSprite();

	// Java: @Override public void link(Char ch) (:78-84).
	void link(Char& ch);

	// Java: public void pumpUp(int warnDist) (:86-93).
	void pumpUp(int warnDist);

	// Java: public void updateEmitters() (:95-115).
	void updateEmitters();

	// Java: public void clearEmitters() (:117-122).
	void clearEmitters();

	// Java: public void triggerEmitters() (:124-131).
	void triggerEmitters();

	// Java: public void pumpAttack() (:133)
	void pumpAttack();

	// Java: @Override public void play(Animation anim) (:135-142).
	void play(const spd::Ref<Animation>& anim);

	// Java: @Override public int blood() (:144-147). SHADOW.
	int blood();

	// Java: public void spray(boolean on) (:149-151).
	void spray(bool on);

	// Java: @Override public void update() (:153-165).
	void update() override;

	// Java: @Override public void onComplete(Animation anim) (:190-204).
	void onComplete(Animation& anim) override;

private:
	// Java (:38-42). NAME DEVIATIONS: pumpAttack_, spray_.
	spd::Ref<Animation> pump;
	spd::Ref<Animation> pumpAttack_;
	watabou::noosa::particles::Emitter* spray_ = nullptr;

	int pumpUpEmitterDist = 0;
	int lastPumpUpPos = -1;
	std::vector<watabou::noosa::particles::Emitter*> pumpUpEmitters;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
