// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DM201 (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   DM201.java (132 lines)
//
// A stationary DM200 variant: it cannot move, it vents corrosive gas at
// whatever threatens it, and it always drops a MetalShard.
//
// PORTED IN FULL: the instance initializer (:37-45), damageRoll (:47-50), the
// threatened bookkeeping in damage (:54-63), canVent (:83-86) and the Hunting
// state's decision (:111-130). getCloser/getFurther return false (:88-96) and
// are ported as documented SHADOWS (see below).
//
// GUARDED (unported dependencies, loudly refused at the site in DM201.cpp):
//   * CorrosiveGas -- NOT ported (actors/blobs/CorrosiveGas.java). zap()
//     performs Java's decidable prelude (threatened = false; spend(TICK)) and
//     then refuses at Blob.seed(...).setStrength(8); the named guard is
//     corrosiveGasUnported() in DM201.cpp.
//   * MetalShard -- NOT ported (items/quest/MetalShard.java). rollToDropLoot()
//     performs Java's hero guard, super call and neighbour draw, then refuses
//     at `new MetalShard()`; the named guard is metalShardUnported().
//   * sprites -- CharSprite is NOT ported, so `sprite` is always null. Java's
//     `if (sprite != null && (sprite.visible || enemy.sprite.visible))`
//     (DM201.java:117, :120) is false and only the else branch (call zap())
//     is representable.
//
// C++ SHADOW, NOT AN OVERRIDE: Mob::getCloser(int) and Mob::getFurther(int)
// are NON-VIRTUAL in the frozen Mob.h, so DM201's Java overrides cannot
// override them. Direct calls on a DM201 dispatch here, but Mob::Hunting and
// Mob::Fleeing call them through Mob& statically, so the AI still uses Mob's
// versions -- in Java a DM201 never steps through them. This is the same
// documented divergence as DM100::doAttack (see DM100.h). It retires when
// Mob.h's movement members become virtual. onZapComplete() is likewise a
// shadow of DM200's non-virtual method.
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DM200.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class DM201 : public DM200 {
public:
	DM201();

	const char* javaClassName() const override;

	// Java: private boolean threatened = false; (:52). Private in Java;
	// public here because the unit test must read and set it (compare
	// Guard::chainsUsed).
	bool threatened = false;

	// Java: @Override public int damageRoll() (:47-50)
	int32_t damageRoll() override;

	// Java: @Override public void damage(int dmg, Object src) (:54-63)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: public void onZapComplete() (:65-68) -- a C++ SHADOW of DM200's
	// non-virtual method (see the header note).
	void onZapComplete();

	// Java: @Override protected boolean canVent(int target) (:83-86) --
	// returns false. Public in the port for the same reason as DM200's.
	bool canVent(int target) override;

	// Java: @Override protected boolean getCloser(int target) (:88-91) --
	// C++ SHADOW, NOT AN OVERRIDE (see the header note).
	bool getCloser(int target);

	// Java: @Override protected boolean getFurther(int target) (:93-96) --
	// C++ SHADOW, NOT AN OVERRIDE (see the header note).
	bool getFurther(int target);

	// Java: @Override public void rollToDropLoot() (:98-109)
	void rollToDropLoot() override;

	// Java: private class Hunting extends Mob.Hunting (:111-130). Private in
	// Java; public here so the test can drive it.
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(DM201& dm) : Mob::Hunting(dm), dm_(dm) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		DM201& dm_;
	};

private:
	// Java: private void zap() (:70-81)
	void zap();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
