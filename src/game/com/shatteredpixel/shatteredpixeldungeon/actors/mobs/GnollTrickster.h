// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollTrickster
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   GnollTrickster.java (176 lines)
//
// The sewers miniboss that guards the Ghost's second quest: a Gnoll that can
// throw at range, escalates a combo on every hit (Poison, then Burning) and
// drops a half-quantity missile weapon.
//
// PORTED:
//   * the instance initializer (:45-61), including the private Wandering state
//     and the MINIBOSS property;
//   * attackSkill/canAttack/attackProc (:65-104): the Ballistica reach test,
//     the combo counter, the quest-score penalty and the Poison/Burning procs;
//   * getCloser/aggro (:106-124), with the FOV gate;
//   * createLoot (:126-138): level 0, curse cleared, identified, half quantity;
//   * the combo save key (:162-174);
//   * die()'s super call (:140-145); the Ghost quest tail is a documented
//     no-op (see the .cpp -- Ghost is unported, so Quest.process's guard can
//     never hold, the Monk/Imp rule).
//
// C++ SHADOWS, NOT OVERRIDES: Mob::getCloser(int) and Mob::aggro(Char*) are
// non-virtual in the frozen Mob.h, so calls through a Mob-typed expression bind
// the base and skip these bodies, where Java's virtual dispatch would run them.
// Direct calls on a GnollTrickster dispatch here. The AI's own call sites use
// Mob&, so the divergence is documented next to the methods (the
// Scorpio/Succubus convention).
#pragma once

#include <cstdint>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Gnoll.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class GnollTrickster : public Gnoll {
public:
	GnollTrickster();

	const char* javaClassName() const override;

	// Java: private int combo = 0; (:63). Private in Java, public here because
	// the unit test reads and sets it -- the port exposes Java-private state
	// when a test needs it (compare Guard::chainsUsed).
	int32_t combo = 0;

	// Java: @Override public int attackSkill( Char target ) (:65-68)
	int32_t attackSkill(Char* target) override;

	// Java: @Override protected boolean canAttack( Char enemy ) (:70-74)
	bool canAttack(Char* enemy) override;

	// Java: @Override public int attackProc( Char enemy, int damage )
	// (:76-104)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override protected boolean getCloser( int target ) (:106-114)
	// C++ SHADOW of the non-virtual Mob::getCloser (see the header note).
	bool getCloser(int target);

	// Java: @Override public void aggro( Char ch ) (:116-124)
	// C++ SHADOW of the non-virtual Mob::aggro (see the header note).
	void aggro(Char* ch);

	// Java: @Override public Item createLoot() (:126-138)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public void die( Object cause ) (:140-145)
	void die() override;

	// Java: @Override public void storeInBundle( Bundle bundle ) (:164-168)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle( Bundle bundle )
	// (:170-174)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: protected class Wandering extends Mob.Wandering (:147-160)
	class Wandering : public Mob::Wandering {
	public:
		explicit Wandering(GnollTrickster& trickster)
			: Mob::Wandering(trickster) {}
		int randomDestination() override;
	};
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
