// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.weapon.
// melee.MeleeWeapon (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/weapon/
//   melee/MeleeWeapon.java (587 lines)
// for the melee-weapon core:
//
//   * tier, min(int)/max(int), STRReq(int), the default actions and
//     actionName() (:76-101, :152-164, :247-267), the damage roll wrapper
//     (:293-304), statsInfo()/abilityInfo()/upgradeAbilityStat() (:372-382),
//     status() (:384-393) and value() (:395-414).
//
// PORTED IN THIS BATCH:
//   * defaultAction() (:76-83), actions()'s Duelist branch (:86-92) and
//     execute(AC_ABILITY) (:104-150): the ability checks, the targeting
//     listener and the duelistAbility() dispatch. Every weapon ability the
//     ported subclasses declare is reachable through it.
//   * status() (:384-393) and the nested Charger buff (:416-585), the
//     Duelist's weapon-charge resource. Charger is registered under its JVM
//     binary name (...MeleeWeapon$Charger) so a save carrying one restores;
//     its ActionIndicator.Action surface keeps the Java icon/visual bodies
//     on the ported HeroIcon/ItemSprite classes.
//   * activate() (:68-73): the Duelist branch attaches Charger.
//   * the ability bookkeeping hooks beforeAbilityUsed/afterAbilityUsed
//     (:170-237) and onAbilityKill (:232-237): the ability-weapon borrow, the
//     charger drain, Aggressive Barrier, the per-talent trackers, Combined
//     Energy, Counter Ability and Lethal Haste.
//
// LOUD STUBS: none for the melee core; per-weapon ability bodies keep their own
// documented refusals.
//
// The Hero checks use an exact-class-name test (Hero has no subclasses in the
// Java tree); the helper is file-local and documented in the .cpp.
#pragma once

#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ActionIndicator.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace weapon {
namespace melee {

class MeleeWeapon : public Weapon {
public:
	// Java (:416): public static class Charger extends Buff -- declared
	// first so the definition below can name it; defined after this class.
	class Charger;

	const char* javaClassName() const override;
public:
	// C++-only: Java's implicit default constructor is trivial, but the port
	// reads the kLink* anchors here so the concrete melee-weapon translation
	// units stay in the static-library link (see MeleeWeapon.cpp).
	MeleeWeapon();

	// Java (:65): public static String AC_ABILITY = "ABILITY";
	static constexpr const char* AC_ABILITY = "ABILITY";

	// Java (:68-73).
	void activate(actors::Char* ch) override;

	// Java (:76-83).
	spd::String defaultAction() override;

	// Java (:86-92).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:95-101).
	spd::String actionName(const spd::String& action,
	                       actors::hero::Hero* hero) override;

	// Java (:104-150). Ported; the targeting listener is the nested
	// AbilitySelector below.
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:152-164). Java returns null for "no targeting"; the port uses
	// the EMPTY string as its null (Buff::heroMessage convention).
	virtual spd::String targetingPrompt();
	virtual bool useTargeting();

	// Java (:162-164).
	int32_t targetingPos(actors::hero::Hero* user, int32_t dst) override;

	// Java (:170-189) / (:191-230). Java declares these protected; the
	// static ability helpers (Sickle::harvestAbility, Sai::comboStrikeAbility)
	// call them on a MeleeWeapon& from the same Java package, which C++ has no
	// equivalent for (protected access is checked against the object's type,
	// [class.protected], and that object is not a Sickle/Sai). Public here,
	// like onAbilityKill below.
	virtual void beforeAbilityUsed(actors::hero::Hero* hero,
	                               actors::Char* target);
	virtual void afterAbilityUsed(actors::hero::Hero* hero);

protected:
	// Java (:166-168). No-op by default.
	virtual void duelistAbility(actors::hero::Hero* hero, int32_t target);

	// Java's anonymous CellSelector.Listener in execute(AC_ABILITY)
	// (:133-146). Defined in the .cpp, where CellSelector's interface is a
	// complete type.
	class AbilitySelector;

	// Java (:239-242). Fully ported (1 by default).
	virtual int baseChargeUse(actors::hero::Hero* hero,
	                          actors::Char* target);

public:
	// Java (:232-237).
	static void onAbilityKill(actors::hero::Hero* hero, actors::Char* killed);

	// Java (:243-245): final in Java.
	float abilityChargeUse(actors::hero::Hero* hero, actors::Char* target);

	// Java (:247-259).
	int32_t tier = 0;

	// C++ hides base overloads by name where Java overloads across the
	// hierarchy; these using-declarations restore Java's min()/min(int),
	// max()/max(int), STRReq()/STRReq(int) call sets.
	using KindOfWeapon::min;
	using KindOfWeapon::max;
	using Weapon::STRReq;

	int min(int32_t lvl) override;
	int max(int32_t lvl) override;

	// Java (:261-267).
	int STRReq(int32_t lvl) override;

	// Java (:269-291). Twin Upgrades reads the other equipped melee weapon's
	// buffed level; the recursion guard lives in the .cpp.
	int buffedLvl() override;

	// Java (:293-304).
	int damageRoll(actors::Char* owner) override;

	// Java (:306-370).
	spd::String info() override;

	// Java (:372-382).
	virtual spd::String statsInfo();
	virtual spd::String abilityInfo();
	virtual spd::String upgradeAbilityStat(int32_t level);

	// Java (:384-393).
	spd::String status() override;

	// Java (:395-414).
	int value() override;

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

// Java (:416-585): public static class Charger extends Buff implements
// ActionIndicator.Action -- the Duelist's weapon-charge resource. It is a
// STATIC member class (unlike ClassArmor$Charger), so it holds no outer
// reference. Registered under its JVM binary name in the .cpp.
class MeleeWeapon::Charger : public actors::buffs::Buff,
                             public ui::ActionIndicator::Action {
public:
	Charger();

	// Java (:423-424): public int charges = 2; public float partialCharge;
	int charges = 2;
	float partialCharge = 0.0f;

	// Java (:426-467).
	bool act() override;

	// Java (:469-474).
	void fx(bool on) override;

	// Java (:476-480).
	void detach() override;

	// Java (:482-489).
	int chargeCap();

	// Java (:491-504).
	void gainCharge(float charge);

	// Java (:506): public static final String CHARGES = "charges";
	static constexpr const char* CHARGES = "charges";

	// Java (:509-521).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// ActionIndicator.Action (:523-584).
	std::string actionName() override;
	int actionIcon() override;
	spd::Ref<watabou::noosa::Visual> primaryVisual() override;
	spd::Ref<watabou::noosa::Visual> secondaryVisual() override;
	int indicatorColor() override;
	void doAction() override;

	// -fno-rtti / Messages seams (see Item.h).
	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;

private:
	// Java (:507): private static final String PARTIALCHARGE.
	static constexpr const char* PARTIALCHARGE = "partialCharge";

	// Java's `this` as the ActionIndicator's Action slot: an aliasing Ref
	// shares the Buff's ownership and points at the Action subobject.
	spd::Ref<ui::ActionIndicator::Action> actionRef();
};

}  // namespace melee
}  // namespace weapon
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
