// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Bee.java (236 lines)
//
// A weak flying swarm mob (EXP 0) that usually guards a shattered honeypot:
// while its pot exists it stays near potPos (within 3 tiles) and treats the
// pot's holder as its enemy; once an AllyBuff charms it (elixir of honeyed
// healing) it follows the hero instead. The class also owns the pot
// bookkeeping (potPos/potHolder), the level-scaled stats (spawn()) and the
// save keys, including Java's misspelled ALIGMNENT constant (the value it
// writes is the plain "alignment").
//
// PORTED IN FULL (logic identical):
//   * the instance initializer (:39-51): BeeSprite name, viewDistance 4,
//     EXP 0, flying, WANDERING, intelligentAlly;
//   * spawn() (:89-94) and setPotInfo()/potPos()/potHolderID() (:96-110);
//   * attackSkill()/damageRoll() (:112-120);
//   * attackProc() (:122-129): the normal proc, then aggro() on a Mob target;
//   * add(Buff) (:131-142): an AllyBuff drops the pot ownership;
//   * chooseEnemy() (:144-210): pot-holder targeting, the
//     StoneOfAggression-limited aggression scan, and the closest-enemy-near-
//     the-pot search;
//   * getCloser() (:212-226): hero-following for charmed bees, pot-holder
//     chasing, and the pot retarget when wandering or too far away;
//   * storeInBundle/restoreFromBundle (:65-81) with Java's exact keys and
//     restore order (spawn() overwrites HT/defenseSkill after super).
//
// SEAMS / LIMITATIONS (each named at its site in the .cpp):
//   * StoneOfAggression.Aggression is unported: the buff query uses its
//     dotted Java name, the -fno-rtti class identity (Buff.h's rule).
//   * AllyBuff/Amok are ported buffs named only as strings here, so the .cpp
//     carries never-invoked linker anchors (the static-archive rule).
//   * description()'s "desc_honey" branch goes through Messages with Bee's
//     message-class chain; the base Mob::description() is itself a loud
//     refusal in this build.
//   * BeeSprite is unported: spriteClass keeps the dotted name only.
//
// NAME DEVIATIONS: Java's private `potPos` field becomes potPos_ because C++
// cannot also declare the potPos() method (the Mob::lootChance_ convention).
// potHolder keeps its name (its method is potHolderID()).
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

class Bee : public Mob {
public:
	Bee();

	const char* javaClassName() const override;

	// Java: private int level; (:53). Public here because the unit test drives
	// the saved value (compare Goo::pumpedUp).
	int32_t level = 0;

	// Java: private int potPos; (:56) -- -1 refers to a pot that has gone
	// missing. Trailing underscore, see the header note.
	int32_t potPos_ = 0;
	// Java: private int potHolder; (:58) -- -1 for no owner.
	int32_t potHolder = 0;

	// Java: public void spawn(int level) (:89-94)
	void spawn(int32_t level);

	// Java: public void setPotInfo(int potPos, Char potHolder) (:96-102).
	// A null holder is Java's -1.
	void setPotInfo(int32_t potPos, Char* potHolder);

	// Java: public int potPos() (:104-106) / public int potHolderID()
	// (:108-110)
	int32_t potPos() const;
	int32_t potHolderID() const;

	// Java: @Override public void die(Object cause) (:84-87). The cause is
	// gone with Char's parameterless die() (Char.h); a bee falls when it dies.
	void die() override;

	// Java: @Override public int attackSkill(Char target) (:112-115)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int damageRoll() (:117-120)
	int32_t damageRoll() override;

	// Java: @Override public int attackProc(Char enemy, int damage)
	// (:122-129)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public boolean add(Buff buff) (:131-142)
	bool add(const spd::Ref<buffs::Buff>& buff) override;

	// Java: @Override protected Char chooseEnemy() (:144-210)
	Char* chooseEnemy() override;

	// Java: @Override protected boolean getCloser(int target) (:212-226).
	// C++ SHADOW, NOT AN OVERRIDE: frozen Mob.h declares getCloser()
	// non-virtual (the Goo::getCloser divergence).
	bool getCloser(int target);

	// Java: @Override public String description() (:228-235)
	spd::String description() override;

	// Java: @Override public void storeInBundle(Bundle bundle) (:65-72)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:74-81)
	void restoreFromBundle(spd::Bundle& bundle) override;
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
