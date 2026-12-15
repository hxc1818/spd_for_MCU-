// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/
//   Thief.java (230 lines)
//
// A humanoid thief: it steals a cheap item from the hero it hits, then runs,
// and drops the stolen item if it escapes. The stolen item is the class's one
// extra field and is saved under Java's "item" key.
//
// PORTED: the instance initializer (including Java's single Random.oneOf draw
// that picks the RING/ARTIFACT loot category), the item save key, speed()/
// damageRoll()/attackDelay()/lootChance()/attackSkill()/drRoll(), createLoot()'s
// THEIF_MISC counter, attackProc()'s steal dispatch, and the Wandering/Fleeing
// state overrides.
//
// GUARDED (unported dependencies; each site in Thief.cpp names its Java lines):
//   * rollToDropLoot()'s stolen-item drop -- Level::drop is a loud stub and
//     Honeypot.ShatteredPot is unported (:101-104).
//   * steal() -- Belongings::randomUnequipped has no C++ port, and the
//     quickslot/GLog/Honeypot tail needs more (:148-168).
//   * defenseProc()'s Gold drop while fleeing -- Level::drop (:139-141).
//   * description()'s "carries" tail -- Messages (:175-177).
//   * Fleeing::escaped()'s respawn/teleport tail -- randomRespawnCell,
//     sprite.place/visible, CellEmitter/Speck and GLog (:204-224); a null hero
//     is Java's NPE and refuses as NullPointerException.
//
// The class registers itself by hand in Thief.cpp, so the generated save
// registry drops its stub.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace actors {

namespace hero {
class Hero;
}  // namespace hero

namespace mobs {

class Thief : public Mob {
public:
	Thief();

	const char* javaClassName() const override;

	// Java: public Item item; (:41). Public in Java; the tests and the save
	// round-trip read it.
	spd::Ref<items::Item> item;

	// Java: @Override public void storeInBundle(Bundle bundle) (:63-67)
	void storeInBundle(spd::Bundle& bundle) const override;

	// Java: @Override public void restoreFromBundle(Bundle bundle) (:69-73)
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java: @Override public float speed() (:75-79)
	float speed() override;

	// Java: @Override public int damageRoll() (:81-84)
	int32_t damageRoll() override;

	// Java: @Override public float attackDelay() (:86-89)
	float attackDelay() override;

	// Java: @Override public float lootChance() (:91-96)
	float lootChance() override;

	// Java: @Override public void rollToDropLoot() (:98-107)
	void rollToDropLoot() override;

	// Java: @Override public Item createLoot() (:109-113)
	spd::Ref<items::Item> createLoot() override;

	// Java: @Override public int attackSkill(Char target) (:115-118)
	int32_t attackSkill(Char* target) override;

	// Java: @Override public int drRoll() (:120-123)
	int32_t drRoll() override;

	// Java: @Override public int attackProc(Char enemy, int damage)
	// (:125-135)
	int32_t attackProc(Char* enemy, int32_t damage) override;

	// Java: @Override public int defenseProc(Char enemy, int damage)
	// (:137-144)
	int32_t defenseProc(Char* enemy, int32_t damage) override;

	// Java: @Override public String description() (:171-180)
	spd::String description() override;

	// Java: private class Wandering extends Mob.Wandering (:182-195).
	// Public here like Mob's own nested states so tests and subclasses can
	// name them.
	class Wandering : public Mob::Wandering {
	public:
		// Defined in Thief.cpp: the Thief-to-Mob reference conversion is
		// written where Thief is a complete type.
		explicit Wandering(Thief& t);
		bool act(bool enemyInFOV, bool justAlerted) override;

	private:
		Thief& thief_;
	};

	// Java: private class Fleeing extends Mob.Fleeing (:197-229)
	class Fleeing : public Mob::Fleeing {
	public:
		explicit Fleeing(Thief& t);

	protected:
		void escaped() override;

	private:
		Thief& thief_;
	};

protected:
	// Java: protected boolean steal( Hero hero ) (:146-169)
	bool steal(actors::hero::Hero& hero);
};

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
