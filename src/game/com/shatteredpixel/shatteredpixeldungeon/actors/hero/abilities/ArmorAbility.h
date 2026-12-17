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
// PORTED IN FULL: use(ClassArmor, Hero) (:40-56), including the targeting
// branch through GameScene::selectCell; chargeUse(Hero) (:71-91),
// name/shortDesc/desc (:95-105), storeInBundle/restoreFromBundle (:113-120,
// both empty in Java).
//
// PARTIAL:
//   * targetedPos(Char, int) (:67-69) -- real, via mechanics::Ballistica.
//
// LOUD, DOCUMENTED STUB:
//   * icon() (:107-109) -- HeroIcon is ported, but the base body stays a loud
//     stub (every concrete ability overrides it; test_talent_fatal pins the
//     bare call).
//
// All concrete abilities in the Java tree have C++ ports under this directory
// (warrior/, mage/, rogue/, huntress/, duelist/, cleric/); each header lists
// its own remaining seams.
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

namespace scenes {
class CellSelector;
}  // namespace scenes

namespace actors {
namespace hero {

class Hero;

namespace abilities {

class ArmorAbility : public spd::Bundlable {
public:
	ArmorAbility() = default;
	~ArmorAbility() override = default;

	// Java: public void use(ClassArmor armor, Hero hero) (:40-56). The
	// no-targeting branch activates at the hero's cell; the targeting branch
	// installs a CellSelector.Listener through GameScene::selectCell.
	void use(items::armor::ClassArmor& armor, Hero& hero);

	// Java: public String targetingPrompt() (:59-61). Java returns null for
	// "no targeting"; C++ has no null String, so the EMPTY String is the
	// same state (useTargeting() reads it that way, and no subclass returns
	// "" for a real prompt).
	virtual spd::String targetingPrompt();

	// Java: public boolean useTargeting() (:63-65).
	bool useTargeting();

	// Java: public int targetedPos(Char user, int dst) (:67-69).
	int32_t targetedPos(Char& user, int32_t dst);

	// Java: public float chargeUse(Hero hero) (:71-91). Fully ported: the
	// HEROIC_ENERGY switch starts from baseChargeUse.
	virtual float chargeUse(Hero& hero);

	// Java: public String name()/shortDesc()/desc() (:95-105).
	virtual spd::String name();
	virtual spd::String shortDesc();
	virtual spd::String desc();

	// Java: public int icon() (:107-109) -- HeroIcon.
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

private:
	// Java's anonymous CellSelector.Listener in use() (:44-54). A nested
	// class so it can call the protected activate() on the enclosing ability,
	// exactly like Java's anonymous inner class. Defined in the .cpp, which
	// includes CellSelector.h.
	class UseListener;
};

}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
