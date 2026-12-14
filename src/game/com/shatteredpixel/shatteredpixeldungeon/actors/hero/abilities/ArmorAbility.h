// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.ArmorAbility (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/actors/hero/
//   abilities/ArmorAbility.java (120 lines)
//
// WHAT THIS IS: the abstract armor-ability base -- baseChargeUse (35), the
// tab/descriptions (name/shortDesc/desc through Messages), the Heroic Energy
// charge reduction (chargeUse, fully ported), the abstract talents() the
// Talent placement reads, and the empty bundle methods.
//
// PORTED IN FULL: chargeUse(Hero) (:71-91), name/shortDesc/desc (:95-105),
// storeInBundle/restoreFromBundle (:113-120, both empty in Java).
//
// LOUD, DOCUMENTED STUBS:
//   * use(ClassArmor, Hero) (:40-56) -- ClassArmor is unported and the
//     targeting branch needs GameScene/CellSelector; the parameter type is
//     only forward-declared.
//   * targetedPos(Char, int) (:67-69) -- Ballistica is unported.
//   * icon() (:107-109) -- HeroIcon is unported (Java returns HeroIcon.NONE).
//
// NO CONCRETE ABILITY IS PORTED: every subclass in the Java tree needs
// unported content (sprites, targeting, Char/Level mutations, spells), so
// only the base is here. Hero.armorAbility therefore stays empty in this
// build, exactly as Hero.h documents.
#pragma once

#include <cstdint>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace items {
namespace armor {
class ClassArmor;
}  // namespace armor
}  // namespace items

namespace messages {
struct MessageClass;
}  // namespace messages

namespace actors {
namespace hero {

class Hero;

namespace abilities {

class ArmorAbility : public spd::Bundlable {
public:
	ArmorAbility() = default;
	~ArmorAbility() override = default;

	// Java: public void use(ClassArmor armor, Hero hero) (:40-56) -- LOUD
	// STUB, see the header note.
	void use(items::armor::ClassArmor& armor, Hero& hero);

	// Java: public String targetingPrompt() (:59-61). Java returns null for
	// "no targeting"; C++ has no null String, so the EMPTY String is the
	// same state (useTargeting() reads it that way, and no subclass returns
	// "" for a real prompt).
	virtual spd::String targetingPrompt();

	// Java: public boolean useTargeting() (:63-65).
	bool useTargeting();

	// Java: public int targetedPos(Char user, int dst) (:67-69) -- LOUD STUB
	// (Ballistica).
	int32_t targetedPos(Char& user, int32_t dst);

	// Java: public float chargeUse(Hero hero) (:71-91). Fully ported: the
	// HEROIC_ENERGY switch starts from baseChargeUse.
	virtual float chargeUse(Hero& hero);

	// Java: public String name()/shortDesc()/desc() (:95-105).
	virtual spd::String name();
	virtual spd::String shortDesc();
	virtual spd::String desc();

	// Java: public int icon() (:107-109) -- LOUD STUB (HeroIcon).
	virtual int32_t icon();

	// Java: public abstract Talent[] talents(); (:111). The C++ array is a
	// std::vector in Java order.
	virtual std::vector<Talent> talents() = 0;

	// Java: @Override public void storeInBundle/restoreFromBundle
	// (:113-120) -- both empty.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;

	// -fno-rtti message seam, same shape as HeroClass's.
	virtual const messages::MessageClass* messageClass() const;

protected:
	// Java: protected float baseChargeUse = 35; (:38).
	float baseChargeUse = 35.0f;

	// Java: protected abstract void activate(ClassArmor armor, Hero hero,
	// Integer target); (:93).
	virtual void activate(items::armor::ClassArmor& armor, Hero& hero,
	                     int32_t target) = 0;
};

}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
