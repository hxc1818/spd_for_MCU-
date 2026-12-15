// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Necromancer
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Necromancer.java (443 lines, including the nested NecroSkeleton and its
//   NecroSkeletonSprite)
//
// A caster that never melees. While hunting it summons a NecroSkeleton next to
// its enemy, then keeps that skeleton alive: it heals it when hurt, otherwise
// grants Adrenaline, and teleports it back to the fight when it falls behind.
// The skeleton is remembered across saves by actor id (storedSkeletonID) and
// re-resolved lazily.
//
// PORTED IN FULL (logic identical): the instance initializer (:52-67), act
// (:77-84), aggro (:86-94), drRoll (:96-99), lootChance/createLoot
// (:101-110), die's skeleton cleanup (:112-127), canAttack (:129-132), the
// save keys and both bundle directions (:134-165), onZapComplete's skeleton
// heal/Adrenaline (:167-197), summonMinion's placement/push/blocker logic
// (:199-262), the Hunting state machine (:266-407) and the NecroSkeleton
// initializer (:409-421).
//
// SEAMS / LIMITATIONS (each documented at its site in the .cpp):
//   * NecromancerSprite/NecroSkeletonSprite/CharSprite and the Beam/Pushing/
//     FloatingText/Sample effects are unported. Every visual site is skipped
//     while the headless sprite is null and refuses loudly if a sprite exists.
//     onZapComplete is the one place where Java's `sprite == null` early
//     return is turned into "keep the gameplay effect, skip the visuals", so
//     the heal/Adrenaline logic stays reachable headlessly (documented there).
//   * ScrollOfTeleportation is unported: re-summoning an existing skeleton
//     refuses loudly.
//   * Badges/Dungeon.fail/GLog: the hero-killed tail of the blocker branch
//     refuses.
//   * Adrenaline is referenced only as a dotted name by Buff::affect, so
//     kLinkAdrenaline anchors its translation unit (the Buff static-archive
//     rule).
//
// NESTED CLASSES: NecroSkeleton is a concrete Bundlable registered under its
// JVM binary name (with '$'), like Shaman's subclasses and Ghoul's life link.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Skeleton.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Necromancer : public Mob {
public:
	// Java: public static class NecroSkeleton extends Skeleton (:409-421)
	class NecroSkeleton : public Skeleton {
	public:
		NecroSkeleton();

		const char* javaClassName() const override;

		// Java: @Override public float spawningWeight() (:423-426)
		float spawningWeight() override;
	};

	Necromancer();

	const char* javaClassName() const override;

	// Java: public boolean summoning = false; (:69) /
	// public int summoningPos = -1; (:70)
	bool summoning = false;
	int32_t summoningPos = -1;

	// Java: protected boolean firstSummon = true; (:72). Public for the
	// test, like Guard::chainsUsed.
	bool firstSummon = true;

	// Java: private NecroSkeleton mySkeleton; (:74) /
	// private int storedSkeletonID = -1; (:75). Public for the test, which
	// must observe the bundle's stored id and the resolved skeleton.
	spd::Ref<NecroSkeleton> mySkeleton;
	int32_t storedSkeletonID = -1;

	// Java: @Override protected boolean act() (:77-84)
	bool act() override;

	// Java: @Override public void aggro(Char ch) (:86-94).
	//
	// C++ SHADOW, NOT AN OVERRIDE: Mob::aggro(Char*) is non-virtual in the
	// frozen base (Mob.h), so a Mob-typed call binds Mob::aggro. Direct calls
	// on a Necromancer (and the Hunting state, which holds a Necromancer&)
	// dispatch here -- the same divergence Ghoul documents for isActive().
	void aggro(Char* ch);

	// Java: @Override public int drRoll() (:96-99)
	int32_t drRoll() override;

	// Java: @Override public float lootChance() (:101-104)
	float lootChance() override;

	// Java: @Override public Item createLoot() (:106-110)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public void die(Object cause) (:112-127). The cause
	// parameter is gone with Char's (Char.h); the skeleton cleanup does not
	// depend on it.
	void die() override;

	// Java: @Override protected boolean canAttack(Char enemy) (:129-132)
	bool canAttack(Char* enemy) override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:139-152)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:154-165)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public void onZapComplete() (:167-197)
	void onZapComplete();

	// Java: public void summonMinion() (:199-262). Virtual because
	// SpectralNecromancer overrides it.
	virtual void summonMinion();

	// Java: public static class SummoningBlockDamage{} (:264). A marker class
	// with no members; -fno-rtti represents it by its JVM binary name in
	// Char::DamageSource, exactly like Warlock$DarkBolt.
	class SummoningBlockDamage {};

	// Java: private class Hunting extends Mob.Hunting (:266-407)
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(Necromancer& n) : Mob::Hunting(n), necro_(n) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

		// Test marker (not in Java): -fno-rtti cannot ask "is this
		// Necromancer::Hunting?", so the suite observes dispatch through this
		// counter (the Guard::Hunting convention).
		static int actCalls;

	private:
		Necromancer& necro_;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
