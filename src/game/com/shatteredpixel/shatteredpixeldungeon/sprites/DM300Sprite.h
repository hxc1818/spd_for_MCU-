// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.DM300Sprite
// (SPN v4.0.3)
//
// Faithful port of sprites/DM300Sprite.java (148 lines): the DM-300 boss's
// animation set with its enraged variant, charge/slam states, supercharge
// sparks and the zap/slam completion callbacks.
//
// PORTED: the constructor, updateChargeState()'s two animation tables and
// one-time charge/slam/zap/die setup, zap(), charge(), slam(), onComplete()'s
// idle/slam-complete/die-blast flow, place(), link(), update(), die(), kill()
// and blood().
// REPRESENTATION: texture( Assets.Sprites.DM300 ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 25x22 frame size are exact and the UVs are the sheet's when it loads.
//   * NAME DEVIATION: the `charge` and `slam` Animation fields are charge_ and
//     slam_ (Java also has charge() and slam(int) methods).
//   * MagicMissile, Speck, BlastParticle, SparkParticle and Sample are
//     unported: the bolts, the supercharge sparks and the death blast are
//     no-ops. The emitter is always null (no pool).
//   * The DM300 mob IS ported, so ((DM300)ch).onSlamComplete()/
//     isSupercharged() are reached through a javaClassName check -- the
//     port's -fno-rtti stand-in for Java's instanceof + cast.
//   * link(Char)/zap(int)/place(int)/die() SHADOW CharSprite members
//     (non-virtual here).
// UNPORTED DEPENDENCIES: MagicMissile, Speck,
// BlastParticle, SparkParticle, Sample.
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

class DM300Sprite : public MobSprite {
public:
	// Java: public DM300Sprite() (:42-49).
	DM300Sprite();

	// Java: public void updateChargeState(boolean enraged) (:51-82).
	void updateChargeState(bool enraged);

	// Java: public void zap(int cell) (:84-99). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: public void charge() (:101-103).
	void charge();

	// Java: public void slam(int cell) (:105-110).
	void slam(int cell);

	// Java: @Override public void onComplete(Animation anim) (:112-130).
	void onComplete(Animation& anim) override;

	// Java: @Override public void place(int cell) (:132-137). SHADOW.
	void place(int cell);

	// Java: @Override public void link(Char ch) (:139-150). SHADOW.
	void link(Char& ch);

	// Java: @Override public void update() (:152-160).
	void update() override;

	// Java: @Override public void die() (:162-168). SHADOW.
	void die();

	// Java: @Override public void kill() (:170-177).
	void kill() override;

	// Java: @Override public int blood() (:179-182). SHADOW.
	int blood();

private:
	// Java (:38-40). NAME DEVIATION: charge_, slam_.
	spd::Ref<Animation> charge_;
	spd::Ref<Animation> slam_;

	watabou::noosa::particles::Emitter* superchargeSparks = nullptr;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
