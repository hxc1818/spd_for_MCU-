// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Ghoul.java (377 lines)
//
// An undead mob that never truly dies alone: a Ghoul that drops to 0 HP while
// another Ghoul of its alignment is nearby is removed from the level and kept
// "downed" by a Ghoul$GhoulLifeLink buff on that partner. The link counts down
// and then revives the downed Ghoul at a tenth of its HT, or kills it when the
// partner is lost. The nested buff is registered under its exact JVM binary
// name, "$" included, so a save written by Java restores through the same
// registry key.
//
// PORTED IN FULL (logic identical): the instance initializer (:45-62),
// damageRoll (:64-67), attackSkill (:69-72), drRoll (:74-77),
// spawningWeight (:79-82), the partner_id/times_downed save keys (:84-102),
// the child-spawning half of act (:104-148), die's life-link branch (:150-168),
// isAlive/isActive (:170-178), onRemove's buff bookkeeping (:180-196), the
// Sleeping/Wandering partner states (:198-233) and the whole GhoulLifeLink
// class (:235-376) -- except for the seams below.
//
// SEAMS / LIMITATIONS (all forced by frozen or unported dependencies):
//   * die(Object cause): the cause parameter is gone with Char's (Char.h
//     documents the same drop). The two cause exclusions cannot be evaluated
//     here. GhoulLifeLink calls dieWhileLifeLinked(), which is exactly Java's
//     `ghoul.die(this)` path (cause == GhoulLifeLink skips the search and runs
//     Mob.die). Chasm is unported and no ported path can produce it, so the
//     ordinary die() equals Java for every reachable cause; the unreachable
//     Chasm case is documented rather than guessed.
//   * isActive(): the frozen Char.h declares it NON-virtual, so Ghoul's
//     override is a C++ shadow, not a virtual override (the same divergence
//     Mob.h documents for fixTime). Direct calls on a Ghoul dispatch here;
//     Char-typed calls reach Char::isActive, whose virtual isAlive() still
//     sees beingLifeLinked. The only lost part is the extra !beingLifeLinked
//     gate, and a downed Ghoul has been removed from the scheduler anyway.
//   * sprite/VFX: GhoulSprite and Pushing are ported, so the Pushing sites
//     (act's child, the life-link shuffle), die()'s crumple and the revival's
//     idle/showStatusWithIcon are wired; every one is skipped while the
//     headless sprite is null, exactly like Java's null checks.
//     GhoulLifeLink::fx is wired through GameScene::addSprite(Mob) (Wave 66)
//     and then runs Java's (GhoulSprite) cast + crumple(); with no live
//     GameScene the addSprite NPE is reproduced, exactly like Java.
//     GhoulLifeLink::updateVisibility() is fully ported (it only sets
//     CharSprite::visible from the hero FOV) and GameScene::afterObserve
//     calls the Ghoul half through updateLifeLinkVisibility().
//   * SacrificialFire.Marked (:184-186): the blob is unported, so prolonging
//     its Marked buff is a loud refusal; revivePersists buffs are kept and
//     every other buff is detached exactly like Java.
//   * Challenge.DuelParticipant / Challenge.SpectatorFreeze (:265, :364):
//     the two classes are only ever tested by exact dotted name here, which
//     is the -fno-rtti form of Java's Class.isInstance query -- no unported
//     member is read, so these checks are faithful.
//   * DwarfKing.DKGhoul and VaultGhoul extend Ghoul in Java. Both are
//     unported, so the exact-name checks that stand in for `instanceof Ghoul`
//     refuse loudly when such a name is encountered instead of silently
//     treating the mob as a plain Ghoul.
//
// OWNERSHIP: Ghoul is Ref-owned (Char's enable_shared_from_this).
// GhoulLifeLink holds a Ref<Ghoul> to the downed Ghoul because Java's GC kept
// it alive after Actor.remove/level.mobs.remove; the downed Ghoul does not
// hold the link (it lives on the partner), so there is no ownership cycle.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Ghoul : public Mob {
public:
	Ghoul();

	const char* javaClassName() const override;

	// Java: protected int partnerID = -1; (:85). Protected in Java (DKGhoul
	// reads it); public here because the unit test must read and set it --
	// the port exposes Java-protected state when a test needs it (compare
	// Guard::chainsUsed).
	int32_t partnerID = -1;

	// Java: private int timesDowned = 0; (:84). Public for the test, like
	// partnerID.
	int32_t timesDowned = 0;

	// Java: private boolean beingLifeLinked = false; (:150). Public for the
	// test and for GhoulLifeLink, which is a nested class and would have
	// private access anyway.
	bool beingLifeLinked = false;

	// Java: @Override protected boolean act() (:104-148)
	bool act() override;

	// Java: @Override public void die(Object cause) (:152-168). The cause is
	// not representable; see the header note.
	void die() override;

	// Java: @Override public boolean isAlive() (:170-173)
	bool isAlive() const override;

	// Java: @Override public boolean isActive() (:175-178). C++ shadow, not
	// an override: the frozen Char.h declares isActive() non-virtual; see the
	// header note.
	bool isActive() const;

	// Port-only entry point for the Ghoul half of GameScene.afterObserve()
	// (GameScene.java:1513-1520): for every Ghoul in level.mobs, update every
	// GhoulLifeLink's visibility. GameScene.cpp belongs to another lane, so
	// the one-line call site stays a documented seam there.
	static void updateLifeLinkVisibility(levels::Level& level);

	// Java: @Override public void storeInBundle(Bundle bundle) (:90-95)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:97-102)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public int damageRoll() (:64-67)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:69-72)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:74-77)
	int32_t drRoll() override;

	// Java: @Override public float spawningWeight() (:79-82)
	float spawningWeight() override;

	// Java: private class Sleeping extends Mob.Sleeping (:198-210)
	class Sleeping : public Mob::Sleeping {
	public:
		explicit Sleeping(Ghoul& g) : Mob::Sleeping(g), ghoul_(g) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		Ghoul& ghoul_;
	};

	// Java: private class Wandering extends Mob.Wandering (:212-233)
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(Ghoul& g) : Mob::Wandering(g), ghoul_(g) {}

		// Java's continueWandering() override cannot be a C++ override: the
		// frozen Mob.h declares the base one NON-virtual. act() is virtual,
		// so the override lives there instead and reproduces Mob.Wandering's
		// body verbatim before calling this class's continueWandering().
		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		bool continueWandering();

	private:
		Ghoul& ghoul_;
	};

	// Java: public static class GhoulLifeLink extends Buff (:235-376),
	// registered as "...mobs.Ghoul$GhoulLifeLink" (the JVM binary name).
	class GhoulLifeLink : public buffs::Buff {
	public:
		// Java: @Override public boolean act() (:240-306)
		bool act() override;

		// Java: public void updateVisibility() (:308-312)
		void updateVisibility();

		// Java: public void set(int turns, Ghoul ghoul) (:314-317)
		void set(int32_t turns, spd::Ref<Ghoul> ghoul);

		// Java: @Override public void fx(boolean on) (:319-325)
		void fx(bool on) override;

		// Java: @Override public void detach() (:327-338)
		void detach() override;

		// Java: @Override public void storeInBundle(Bundle bundle) (:343-348)
		void storeInBundle(spd::Bundle& bundle) const override;

		// Java: @Override public void restoreFromBundle(Bundle bundle)
		// (:350-356)
		void restoreFromBundle(spd::Bundle& bundle) override;

		// Java: public static Ghoul searchForHost(Ghoul dieing) (:358-375)
		static spd::Ref<Ghoul> searchForHost(Ghoul& dieing);

		const char* javaClassName() const override;
		bool isInstanceOf(const char* javaClassName) const override;
		const messages::MessageClass* messageClass() const override;

		// Java: private Ghoul ghoul; (:237) / private int turnsToRevive;
		// (:238). Public for the test, which must observe what the bundle
		// restored and how many turns remain.
		spd::Ref<Ghoul> ghoul;
		int32_t turnsToRevive = 0;
	};

protected:
	// Java: @Override protected synchronized void onRemove() (:180-196)
	void onRemove() override;

private:
	// The Ref `this` needs wherever Java passed the Ghoul into the level or
	// the scheduler. Unmanaged instances are outside the ownership contract
	// and refuse loudly.
	spd::Ref<Ghoul> selfRef();

	// Java: (Ghoul) Actor.findById(partnerID) (:201, :218). An empty Ref is
	// Java's null; a non-Ghoul actor is Java's ClassCastException.
	spd::Ref<Ghoul> findPartner();

	// Java's `ghoul.die(this)` from GhoulLifeLink (:260, :336): the cause is a
	// GhoulLifeLink, so Ghoul.die skips the life-link search and runs
	// Mob.die. die() cannot know its cause (see the header note).
	void dieWhileLifeLinked();
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
