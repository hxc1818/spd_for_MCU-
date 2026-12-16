// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.sprites.FistSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/FistSprite.java (240 lines): the abstract Yog fist
// sprite's animation set, its slam attack (a short jump), its particle
// bookkeeping and the Burning/Soiled/Rotting/Rusted/Bright/Dark variants.
//
// PORTED: the constructor's animation table (per-variant frame offset, attack
// fps from SLAM_TIME), link()/update()/die()/kill()'s particle guards,
// attack()'s jump, zap()'s call order, onComplete()'s shake/zap branches, and
// every variant's offset, blood() and createEmitter().
// REPRESENTATION: texture( Assets.Sprites.FISTS ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 24x17 frame size are exact and the UVs are the sheet's when it loads.
//   * Java's virtual texOffset() is read from a constructor, where C++ cannot
//     dispatch to a subclass override, so the constructor takes the offset.
//     texOffset() stays pure virtual for the variants.
//   * MagicMissile is unported: boltType keeps each variant's bolt distinct
//     through file-local constants, the bolts are not spawned and the
//     ((YogFist)ch).onZapComplete() callbacks do not run.
//   * The emitter pool is unported, so createEmitter() returns null and the
//     particles are never poured. Sample is unported too.
//   * attack(int)/zap(int) SHADOW CharSprite members (non-virtual here).
// UNPORTED DEPENDENCIES: MagicMissile, emitter pool,
// particles, Sample.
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

class FistSprite : public MobSprite {
public:
	// Java: @Override public void link(Char ch) (:61-69).
	void link(Char& ch);

	// Java: @Override public void update() (:71-79).
	void update() override;

	// Java: @Override public void die() (:81-87). SHADOW.
	void die();

	// Java: @Override public void kill() (:89-95).
	void kill() override;

	// Java: @Override public void attack(int cell) (:97-103). SHADOW.
	using CharSprite::attack;
	void attack(int cell);

	// Java: public void zap(int cell) (:105-121). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void onComplete(Animation anim) (:123-132).
	void onComplete(Animation& anim) override;

	// Java: public static class Burning (:134-158), Soiled (:160-184),
	// Rotting (:186-210), Rusted (:212-236), Bright (:238-262),
	// Dark (:264-288).
	class Burning;
	class Soiled;
	class Rotting;
	class Rusted;
	class Bright;
	class Dark;

protected:
	// C++ stand-in for Java's constructor calling the virtual texOffset().
	explicit FistSprite(int texOffset);

	// Java: protected abstract int texOffset() (:46).
	virtual int texOffset() = 0;

	// Java: protected abstract Emitter createEmitter() (:51).
	virtual watabou::noosa::particles::Emitter* createEmitter() = 0;

	// Java: private static final float SLAM_TIME = 0.33f; (:40)
	static constexpr float SLAM_TIME = 0.33f;

	// Java: protected int boltType; (:44)
	int boltType = 0;

private:
	// Java: private Emitter particles; (:49)
	watabou::noosa::particles::Emitter* particles = nullptr;
};

// Java: public static class Burning (:134-158).
class FistSprite::Burning : public FistSprite {
public:
	Burning();

	int blood();

protected:
	int texOffset() override;
	watabou::noosa::particles::Emitter* createEmitter() override;
};

// Java: public static class Soiled (:160-184).
class FistSprite::Soiled : public FistSprite {
public:
	Soiled();

	int blood();

protected:
	int texOffset() override;
	watabou::noosa::particles::Emitter* createEmitter() override;
};

// Java: public static class Rotting (:186-210).
class FistSprite::Rotting : public FistSprite {
public:
	Rotting();

	int blood();

protected:
	int texOffset() override;
	watabou::noosa::particles::Emitter* createEmitter() override;
};

// Java: public static class Rusted (:212-236).
class FistSprite::Rusted : public FistSprite {
public:
	Rusted();

	int blood();

protected:
	int texOffset() override;
	watabou::noosa::particles::Emitter* createEmitter() override;
};

// Java: public static class Bright (:238-262).
class FistSprite::Bright : public FistSprite {
public:
	Bright();

	// Java: @Override public void zap(int cell) (:247-255). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	int blood();

protected:
	int texOffset() override;
	watabou::noosa::particles::Emitter* createEmitter() override;
};

// Java: public static class Dark (:264-288).
class FistSprite::Dark : public FistSprite {
public:
	Dark();

	int blood();

protected:
	int texOffset() override;
	watabou::noosa::particles::Emitter* createEmitter() override;
};

}  // namespace sprites
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
