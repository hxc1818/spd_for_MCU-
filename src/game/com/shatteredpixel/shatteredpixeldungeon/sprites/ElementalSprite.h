// SPD C++17 port --
// com.shatteredpixel.shatteredpixeldungeon.sprites.ElementalSprite
// (SPN v4.0.3)
//
// Faithful port of sprites/ElementalSprite.java (255 lines): the abstract
// elemental's animation set and its particle bookkeeping, plus the Fire,
// NewbornFire, Frost, Shock and Chaos variants.
//
// PORTED: the constructor's animation table (per-variant frame offset),
// link()/update()/die()/kill()'s particle guards, zap()'s call order,
// onComplete()'s zap branch, and every variant's offset, blood() and
// createEmitter().
// REPRESENTATION: texture( Assets.Sprites.ELEMENTAL ) is resolved through Texture::get; the film slices the sheet when it loads (SpritesAMFrames.h's
// grid otherwise), so frame ids
// and the 12x14 frame size are exact and the UVs are the sheet's when it loads.
//   * Java's virtual texOffset() is read from a constructor, where C++ cannot
//     dispatch to a subclass override, so the constructor takes the offset.
//     texOffset() stays pure virtual for the variants.
//   * MagicMissile is unported: boltType keeps each variant's bolt distinct
//     through file-local constants (the real MagicMissile ids cannot be
//     referenced), the bolts are not spawned and the ((Elemental)ch)
//     .onZapComplete() callbacks do not run.
//   * The emitter pool is unported, so createEmitter() returns null and
//     FlameParticle/ElmoParticle/MagicParticle/SparkParticle/RainbowParticle
//     are not poured. Sample is unported too.
//   * zap(int)/die() SHADOW CharSprite members (non-virtual here).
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

class ElementalSprite : public MobSprite {
public:
	// Java: @Override public void link(Char ch) (:57-65).
	void link(Char& ch);

	// Java: @Override public void update() (:67-75).
	void update() override;

	// Java: @Override public void die() (:77-83). SHADOW.
	void die();

	// Java: @Override public void kill() (:85-91).
	void kill() override;

	// Java: public void zap(int cell) (:93-107). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	// Java: @Override public void onComplete(Animation anim) (:109-115).
	void onComplete(Animation& anim) override;

	// Java: public static class Fire (:117-142), NewbornFire
	// (:144-169), Frost (:171-196), Shock (:198-227), Chaos (:229-255).
	class Fire;
	class NewbornFire;
	class Frost;
	class Shock;
	class Chaos;

protected:
	// C++ stand-in for Java's constructor calling the virtual texOffset().
	explicit ElementalSprite(int texOffset);

	// Java: protected abstract int texOffset() (:40).
	virtual int texOffset() = 0;

	// Java: protected abstract Emitter createEmitter() (:45).
	virtual watabou::noosa::particles::Emitter* createEmitter() = 0;

	// Java: protected int boltType; (:38)
	int boltType = 0;

private:
	// Java: private Emitter particles; (:43)
	watabou::noosa::particles::Emitter* particles = nullptr;
};

// Java: public static class Fire (:117-142).
class ElementalSprite::Fire : public ElementalSprite {
public:
	Fire();

	int blood();

protected:
	int texOffset() override;
	watabou::noosa::particles::Emitter* createEmitter() override;
};

// Java: public static class NewbornFire (:144-169).
class ElementalSprite::NewbornFire : public ElementalSprite {
public:
	NewbornFire();

	int blood();

protected:
	int texOffset() override;
	watabou::noosa::particles::Emitter* createEmitter() override;
};

// Java: public static class Frost (:171-196).
class ElementalSprite::Frost : public ElementalSprite {
public:
	Frost();

	int blood();

protected:
	int texOffset() override;
	watabou::noosa::particles::Emitter* createEmitter() override;
};

// Java: public static class Shock (:198-227).
class ElementalSprite::Shock : public ElementalSprite {
public:
	Shock();

	// Java: @Override public void zap(int cell) (:203-212). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

	int blood();

protected:
	int texOffset() override;
	watabou::noosa::particles::Emitter* createEmitter() override;
};

// Java: public static class Chaos (:229-255).
class ElementalSprite::Chaos : public ElementalSprite {
public:
	Chaos();

	// Java: @Override public void zap(int cell) (:234-239). SHADOW.
	using CharSprite::zap;
	void zap(int cell);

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
