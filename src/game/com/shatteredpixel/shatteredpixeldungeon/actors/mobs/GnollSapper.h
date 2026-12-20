// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollSapper
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   GnollSapper.java (271 lines)
//
// The geomancer's sapper minion: it is linked to a GnollGuard or
// GnollGeomancer partner (sharing its armor), acts just after other mobs, and
// in Hunting destroys boulders: either by throwing one (resolved on its next
// turn through act()) or by calling the geomancer's rockfall.
//
// PORTED:
//   * the instance initializer (:39-56): actPriority MOB_PRIO-1, HP 45,
//     defenseSkill 15, EXP 10, maxLvl -2, MINIBOSS, Hunting/Wandering states,
//     state SLEEPING;
//   * linkPartner/losePartner/getPartner (:67-90);
//   * die()'s partner loss (:92-96);
//   * damageRoll/attackSkill/damage/drRoll/reset/spawningWeight
//     (:98-127);
//   * act()'s pending-rock resolution (:129-148);
//   * the Hunting state (:150-228) and Wandering's spawn-anchored destination
//     (:230-235);
//   * the save keys (:237-270).
//
// SEAMS / LIMITATIONS:
//   * GameScene.targetedCell warnings are wired (a no-op without a scene);
//     Dungeon.hero.interrupt() and the sprite/audio tails are ported/skipped
//     as documented (DM300's precedent: the interrupt only when a hero
//     exists).
//   * Dungeon.level.drop is a loud stub, and doRockThrowAttack inherits the
//     geomancer's documented seams.
//   * linkPartner's instanceof chain uses exact dotted names (-fno-rtti);
//     neither GnollGuard nor GnollGeomancer has subclasses in the Java tree.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class GnollSapper : public Mob {
public:
	GnollSapper();

	const char* javaClassName() const override;

	// Java's public/private state, public here so the unit test can drive and
	// observe it (the Goo convention).
	int32_t spawnPos = 0;
	int32_t partnerID = -1;
	int32_t abilityCooldown;
	bool lastAbilityWasRockfall = false;
	int32_t throwingRockFromPos = -1;
	int32_t throwingRockToPos = -1;

	// Java: public void linkPartner(Char c) (:67-75)
	void linkPartner(Char* c);

	// Java: public void losePartner() (:77-86)
	void losePartner();

	// Java: public Actor getPartner() (:88-90). An empty Ref is Java's null.
	spd::Ref<Actor> getPartner();

	// Java: @Override public void die(Object cause) (:92-96)
	void die() override;

	// Java: @Override public int damageRoll() (:98-101)
	int32_t damageRoll() override;

	// Java: @Override public int attackSkill( Char target ) (:103-106)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public void damage(int dmg, Object src) (:108-112)
	void damage(int32_t dmg, const Char::DamageSource& src) override;

	// Java: @Override public int drRoll() (:114-117)
	int32_t drRoll() override;

	// Java: @Override public boolean reset() (:119-122)
	bool reset() override;

	// Java: @Override public float spawningWeight() (:124-127)
	float spawningWeight() override;

	// Java: @Override protected boolean act() (:129-148)
	bool act() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:246-257)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle)
	// (:259-270)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: public class Hunting extends Mob.Hunting (:150-228)
	class Hunting : public Mob::Hunting {
	public:
		explicit Hunting(GnollSapper& s) : Mob::Hunting(s), sapper_(s) {}
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		GnollSapper& sapper_;
	};

	// Java: public class Wandering extends Mob.Wandering (:230-235)
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(GnollSapper& s) : Mob::Wandering(s), sapper_(s) {}

		int32_t randomDestination() override;

	private:
		GnollSapper& sapper_;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
