// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Golem (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Golem.java (288 lines)
//
// A large inorganic cave brute whose two teleport tricks define its AI: it can
// teleport itself toward a wandering destination, and when it hunts it can
// teleport the target to a cell farther away from itself. Both are gated by
// per-mob cooldowns that tick down in act().
//
// PORTED IN FULL:
//   * the instance initializer (:43-60): stats, the WEAPON/ARMOR loot draw,
//     INORGANIC + LARGE, and the replaced WANDERING/HUNTING states;
//   * damageRoll (:62-65), attackSkill (:67-70), drRoll (:72-75);
//   * lootChance (:77-82), createLoot (:90-98);
//   * the teleporting/selfTeleCooldown/enemyTeleCooldown fields and their save
//     keys (:100-122), act()'s cooldown decrements and teleport branch
//     (:124-140);
//   * selfTeleport's cell validation, PinCushion detach and cooldown
//     (:142-153);
//   * onZapComplete (:155-158);
//   * teleportEnemy's best-neighbour search, MagicImmune veto and cooldown
//     (:160-187);
//   * canTele's distance-map reachability test (:189-197);
//   * the Wandering and Hunting states (:199-286), including the self-teleport
//     branches and the unreachable-target target swap.
//
// SEAMS / LIMITATIONS (unported dependencies, documented at each site in the
// .cpp):
//   * CharSprite -- the sprite package is unported, so `sprite` is always
//     null. GolemSprite.teleParticles and sprite.zap are VFX-only; a non-null
//     sprite refuses loudly and the null-sprite branch (Java's else) runs.
//   * ScrollOfTeleportation.appear -- the class is unported. Its headless-
//     observable effect is `ch.move(pos,false)` (Char.move already calls
//     Level.occupyCell); every other line is sprite/audio/camera VFX. The
//     helper in Golem.cpp reproduces the move and refuses the VFX half.
//   * Imp.Quest.oldProcess -- Imp is unported and its quest statics cannot be
//     evaluated, so rollToDropLoot() refuses before Mob's loot roll (a silent
//     skip would lose the quest side effect).
//   * PinCushion and MagicImmune are unported buffs; like every buff class they
//     are named by their dotted Java name through Char::buff(name) (-fno-rtti,
//     Buff.h's rule), so a test double can exercise the branches.
//   * `state instanceof Mob.StealthGameplayWandering` has no -fno-rtti marker:
//     the frozen Mob.h exposes no way to tell the stealth Wandering from the
//     plain one. The stealth state is only installed by the unported dwarven-
//     vault content, so every reachable state here is the plain Wandering; see
//     handleUnreachableTarget() in the .cpp.
//
// C++ SHADOWS, NOT OVERRIDES (frozen Mob.h declares them non-virtual):
//   * Mob.Wandering.continueWandering() and Mob.Hunting.handleUnreachableTarget()
//     are overridden in Java. Here they are hidden, so Golem::Wandering
//     reimplements act() (the base act would bind the base continueWandering),
//     while Golem::Hunting::act's own call binds the Golem version but a call
//     from inside Mob::Hunting::act binds the base (the Shaman::doAttack note).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Golem : public Mob {
public:
	Golem();

	const char* javaClassName() const override;

	// Java: @Override public int damageRoll() (:62-65)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill(Char target) (:67-70)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:72-75)
	int32_t drRoll() override;

	// Java: @Override public float lootChance() (:77-82)
	float lootChance() override;

	// Java: @Override public void rollToDropLoot() (:84-88). Imp's quest
	// hook is unported, so the body refuses loudly.
	void rollToDropLoot() override;

	// Java: public Item createLoot() (:90-98)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public void storeInBundle(Bundle) (:108-114)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle) (:116-122)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override protected boolean act() (:124-140)
	bool act() override;

	// Java: public void onZapComplete() (:155-158)
	void onZapComplete();

	// Java: public void teleportEnemy() (:160-187)
	void teleportEnemy();

	// Java: private boolean selfTeleport(int cell) (:142-153). Public here
	// because the unit test drives it directly (compare Guard::chain).
	bool selfTeleport(int cell);

	// Java: private boolean canTele(int target) (:189-197). Public for the
	// same reason.
	bool canTele(int target);

	// Java-private AI state (:100-102), public here because the unit test
	// must read and set it (compare DM200::ventCooldown, Guard::chainsUsed).
	bool teleporting = false;
	int32_t selfTeleCooldown = 0;
	int32_t enemyTeleCooldown = 0;

	// Java: private class Wandering extends Mob.Wandering (:199-220)
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(Golem& g);
		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		// Java: @Override protected boolean continueWandering() (:202-219).
		// A C++ SHADOW of the non-virtual Mob::Wandering::continueWandering()
		// (see the header note); act() above calls this one.
		bool continueWandering();

	private:
		Golem& golem_;
	};

	// Java: private class Hunting extends Mob.Hunting (:222-286)
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(Golem& g);
		bool act(bool enemyInFOV, bool justAlerted) override;

	protected:
		// Java: @Override protected boolean handleUnreachableTarget(...)
		// (:271-285). A C++ SHADOW of the non-virtual Mob method (see the
		// header note).
		bool handleUnreachableTarget(bool enemyInFOV, bool justAlerted);

	private:
		Golem& golem_;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
