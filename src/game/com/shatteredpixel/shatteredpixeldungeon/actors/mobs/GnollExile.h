// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollExile
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   GnollExile.java (206 lines)
//
// An elite gnoll that starts PASSIVE and wanders instead of aggroing: it has
// double a scout's HP, +50% other stats, +1 reach (canAttack's distance-2
// path check) and extra loot. It turns hostile when debuffed, and its two
// inner AI states swap the passive wander for the normal one.
//
// PORTED:
//   * the instance initializer (:46-57): PASSIVE/WANDERING state objects,
//     state = PASSIVE, defenseSkill 6, HP 24, lootChance 0;
//   * damageRoll/attackSkill/drRoll (:59-72);
//   * canAttack's reach check (:74-96) -- the BArray.not of solid, the char
//     occupancy overlay and the limited distance map;
//   * rollToDropLoot's extra-item loop (:98-118) up to the drop;
//   * beckon()'s passive guidance and the seenNotifyCooldown share (:120-130);
//   * description() (:132-141) and the Passive/Wandering inner states
//     (:146-181, :198-204);
//   * the "seen_notif_cd" save key (:183-195).
//
// SEAMS / LIMITATIONS:
//   * GLog.p/GLog.w in Passive.act and Wandering.noticeEnemy are unported
//     notification text with no game-state effect: they are skipped with a
//     SEAM comment.
//   * description() cannot call Gnoll/Mob's description(): Mob::description()
//     is a loud refusal in the port (the message chain is not wired there).
//     Java's Mob body is exactly Messages.get(this, "desc"), so it is inlined
//     here on the ported Messages layer before the passive/aggro suffix.
//   - beckon() is a C++ SHADOW, not an override: frozen Mob.h declares
//     beckon() non-virtual.
//   * rollToDropLoot needs Dungeon.hero; with no hero Java NPEs and the port
//     throws the same NullPointerException (Mob::rollToDropLoot's policy).
//     Level::drop is a loud stub in this build, so the item loop refuses once
//     a drop is actually attempted, after Java's exact RNG draws.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Gnoll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class GnollExile : public Gnoll {
public:
	GnollExile();

	const char* javaClassName() const override;

	// Java: private int seenNotifyCooldown = 0; (:143). Public for the test
	// and for the two inner states (Java's inner classes read it directly).
	int32_t seenNotifyCooldown = 0;

	// Java: @Override public int damageRoll() (:59-62)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:64-67)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:69-72)
	int32_t drRoll() override;

	// Java: @Override protected boolean canAttack( Char enemy ) (:74-96)
	bool canAttack(Char* enemy) override;

	// Java: @Override public void rollToDropLoot() (:98-118)
	void rollToDropLoot() override;

	// Java: @Override public void beckon(int cell) (:120-130). C++ SHADOW of
	// the non-virtual Mob::beckon.
	void beckon(int32_t cell);

	// Java: @Override public String description() (:132-141)
	spd::String description() override;

	// Java: private class Passive extends Mob.Wandering (:146-181)
	class Passive : public Mob::Wandering {
	public:
		explicit Passive(GnollExile& e) : Mob::Wandering(e), exile_(e) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		GnollExile& exile_;
	};

	// Java: private class Wandering extends Mob.Wandering (:198-204)
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(GnollExile& e) : Mob::Wandering(e) {}

	protected:
		bool noticeEnemy() override;
	};

	// Java: @Override public void storeInBundle(Bundle bundle) (:186-189)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:192-195)
	void restoreFromBundle(spd::Bundle& bundle) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
